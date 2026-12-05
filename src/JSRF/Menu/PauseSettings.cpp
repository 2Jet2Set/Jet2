/* Jet2PC: the settings on the pause screen. Y on the pause menu opens them over it (CPauseScreen draws them,
PauseScreenInput reads them); a change takes effect at once and is kept in the save data, as the garage's
Options page keeps it. */

#include <stdio.h>
#include "../Menu/RoboyMenuFull.hpp"
#include "../Input/PadHost.hpp"
#include "../Files/SaveData.hpp"
#include "../Files/Language.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../Hud/CTextBox.hpp"

extern char ** g_optionsPageNames[5];
extern "C" int HostDisplayWidth();
extern "C" int HostDisplayHeight();
extern "C" int HostIsFullscreen();
extern "C" void HostCycleResolution(int direction);
extern "C" void HostToggleFullscreen();

static const int ITEMS = 6;   // vibration, music volume, effect volume, music shuffle, resolution, fullscreen
static BOOL s_open;
static int s_selected;
static int s_heldFor, s_repeatAt;      // ticks the held direction has been held, and the tick it repeats next
static float s_stickY, s_stickX;       // the stick as last read, for its edges
static char * s_shuffleNames[3] = { "Normal", "Shuffle Chapter Music", "Shuffle All Music" };

BOOL PauseSettingsOpen() { return s_open; }

void PauseSettingsShow() {
	s_open = TRUE;
	s_selected = 0;
	s_heldFor = 0;
	s_stickX = s_stickY = 0.0f;
	playSound(eSFXFILE_SYS, 0, NULL);
}

static void Change(int direction) {
	float music, effects;
	g_SaveData.GetVolumeSettings(&music, &effects);
	switch (s_selected) {
	case 0:
		g_SaveData.SetRumbleEnabled(!g_SaveData.GetRumbleEnabled());
		if (g_SaveData.GetRumbleEnabled()) g_rumble.Start(g_activeController_MAYBE, 1, NULL);
		break;
	case 1:
	case 2: {
		float & volume = s_selected == 1 ? music : effects;
		volume += direction * 0.05f;
		if (volume < 0.0f) volume = 0.0f;
		if (volume > 1.0f) volume = 1.0f;
		g_SaveData.SetVolumeSettings(music, effects);
		break;
	}
	case 3: {
		int mode = (int)g_SaveData.GetMusicShuffle() + direction;
		g_SaveData.SetMusicShuffle(mode < 0 ? 2 : mode > 2 ? 0 : mode);
		break;
	}
	case 4:
		HostCycleResolution(direction);
		break;
	case 5:
		HostToggleFullscreen();
		break;
	}
	playSound(eSFXFILE_SYS, 1, NULL);
}

// Reads the pad while the settings are open; FALSE when they are not, and the pause menu reads it.
BOOL PauseSettingsInput() {
	if (!s_open) return FALSE;
	const Inputs & in = g_activeControllerInput_MAYBE;
	if (in.pressedButtonMask & (0x40 | 8 | 2 | 4 | 1)) {   // Y, B, back, A or start: closed
		s_open = FALSE;
		playSound(eSFXFILE_SYS, 2, NULL);
		return TRUE;
	}
	// a direction is taken when pressed, then again every 6 ticks after 20 held (volumes step by 5%)
	int vertical = 0, horizontal = 0;
	if (in.downButtonMask & 0x1000 || in.lStickY <= -0.5f) vertical = -1;
	if (in.downButtonMask & 0x2000 || in.lStickY >= 0.5f) vertical = 1;
	if (in.downButtonMask & 0x4000 || in.lStickX <= -0.5f) horizontal = -1;
	if (in.downButtonMask & 0x8000 || in.lStickX >= 0.5f) horizontal = 1;
	if (!vertical && !horizontal) {
		s_heldFor = 0;
		return TRUE;
	}
	BOOL take = s_heldFor == 0 || (s_heldFor >= 20 && (s_heldFor - 20) % 6 == 0);
	s_heldFor++;
	if (!take) return TRUE;
	if (vertical) {
		s_selected = (s_selected + vertical + ITEMS) % ITEMS;
		playSound(eSFXFILE_SYS, 1, NULL);
	} else if (horizontal && (s_heldFor == 1 || s_selected == 1 || s_selected == 2)) {
		Change(horizontal);   // only the volumes repeat
	}
	return TRUE;
}

static void Text(float x, float y, DWORD colour, float scale, char * text) {
	drawText(x, y, 1.05f, colour, scale, scale, text);
}

void PauseSettingsReset() { s_open = FALSE; }

// Drawn by the pause screen, on the 640x480 picture: the settings in place of its children while open, else the hint
// over them.
void PauseSettingsOverlay() {
	if (!s_open) {
		Text(40.0f, 444.0f, 0xFFFFFFFF, 0.6f, "Y  Settings");
		return;
	}
	float music, effects;
	g_SaveData.GetVolumeSettings(&music, &effects);
	char resolution[32], musicText[16], effectText[16];
	sprintf(resolution, "%d x %d", HostDisplayWidth(), HostDisplayHeight());
	sprintf(musicText, "%d%%", (int)(music * 100.0f + 0.5f));
	sprintf(effectText, "%d%%", (int)(effects * 100.0f + 0.5f));
	DWORD shuffle = g_SaveData.GetMusicShuffle();
	char * values[ITEMS] = {
		g_SaveData.GetRumbleEnabled() ? "On" : "Off", musicText, effectText,
		s_shuffleNames[shuffle <= 2 ? shuffle : 0], resolution, HostIsFullscreen() ? "On" : "Off"
	};
	Text(90.0f, 110.0f, 0xFFFFFFFF, 0.9f, "Settings");
	for (int i = 0; i < ITEMS; i++) {
		float y = 170.0f + i * 34.0f;
		DWORD colour = i == s_selected ? 0xFFFFA000 : 0xFFFFFFFF;
		if (i == s_selected) Text(68.0f, y, colour, 0.7f, ">");
		Text(90.0f, y, colour, 0.7f, g_optionsPageNames[g_Language.Get()][i]);
		Text(340.0f, y, colour, 0.7f, values[i]);
	}
	Text(90.0f, 390.0f, 0xFFFFFFFF, 0.5f, "UP/DOWN Select    LEFT/RIGHT Change    Y/B Close");
}
