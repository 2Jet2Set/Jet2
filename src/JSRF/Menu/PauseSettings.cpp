/* The settings, opened with Y over the pause screen (drawn by CPauseScreen, read by PauseScreenInput). Changes take
effect at once and are kept in the save data, like the garage's Options page. */

#include <stdio.h>
#include "RoboyMenuFull.hpp"
#include "CChoiceBox.hpp"
#include "../Input/PadHost.hpp"
#include "../Files/SaveData.hpp"
#include "../Files/Language.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../Hud/CTextBox.hpp"
#include "../Event/CEventCamera.hpp"
#include "../Event/ActSequence.hpp"

extern char ** g_optionsPageNames[5];
extern "C" int HostDisplayWidth();
extern "C" int HostDisplayHeight();
extern "C" int HostIsFullscreen();
extern "C" void HostCycleResolution(int direction);
extern "C" void HostToggleFullscreen();
extern "C" void HostGraphicsChange(int item, int direction);   // host/window.cpp
extern "C" void HostGraphicsText(int item, char * text, int size);
extern "C" int HostGraphicsLocked(int item);   // drawn faint, can't be changed now
extern "C" int HostGraphicsHidden(int item);   // left out of the list
extern "C" void HostGraphicsShowing(int item);   // the selected item, called every frame (host/device.cpp)
extern "C" unsigned long HostFrameNumber(void);   // host/device.cpp
extern "C" int HostReporting(void);
void HostLog(const char * format, ...);   // host/log.cpp

// Settings by number: vibration, music volume, effect volume, music shuffle, resolution, fullscreen, then from
// GRAPHICS on the launcher's (s_graphicsNames, numbered as in host/window.cpp). Its 12, 18, 19 and 20 are not shown.
//
// ROWS of them are shown in s_order, in five groups: controls, sound (from AUDIO), display (from DISPLAY), graphics
// (from QUALITY) and Report a Problem. The display and graphics rows show the game behind them. The HDR rows are hidden while HDR
// is off (HostGraphicsHidden).
static const int ITEMS = 37, ROWS = 33, GRAPHICS = 6, AUDIO = 7, DISPLAY = 12, QUALITY = 25, HDR_WHITE = GRAPHICS + 10, MOUSE_SENS = GRAPHICS + 13, STICK_SENS = GRAPHICS + 21, STICK_DEAD = GRAPHICS + 22;
static const int HDR_PEAK = GRAPHICS + 16, HUD_WIDTH = GRAPHICS + 26, HUD_HEIGHT = GRAPHICS + 27, REPORT = GRAPHICS + 29;
static const int s_order[ROWS] = { GRAPHICS + 11, MOUSE_SENS, STICK_SENS, GRAPHICS + 23, STICK_DEAD, 0, GRAPHICS + 30,
                                    GRAPHICS + 14, 2, 1, 3, GRAPHICS + 15,
                                    5, 4, GRAPHICS + 7, GRAPHICS + 0, GRAPHICS + 25, GRAPHICS + 8, HUD_WIDTH, HUD_HEIGHT, GRAPHICS + 28, GRAPHICS + 9, HDR_WHITE, HDR_PEAK, GRAPHICS + 17,
                                    GRAPHICS + 6, GRAPHICS + 5, GRAPHICS + 1, GRAPHICS + 2, GRAPHICS + 4, GRAPHICS + 3, GRAPHICS + 24, REPORT };
static const char * s_graphicsNames[ITEMS - GRAPHICS] = {
	"Update Rate", "Draw Distance", "Object Draw Distance", "Snow", "Fog", "Anisotropic Filtering",
	"Anti-aliasing", "Render Scale", "VSync", "HDR", "HDR Brightness", "Freelook", "Camera Mode", "Mouse Sensitivity", "Sound Output", "Custom Music",
	"HDR Peak", "HDR HUD Brightness", "HDR Highlights", "HDR Colour", "Camera Recentering", "Stick Sensitivity", "Stick Dead Zone", "Invert Stick Y",
	"Boost Effect", "Frame Rate Limit", "HUD Width", "HUD Height", "Speed Number", "Report a Problem", "Button Icons"
};

static BOOL Hidden(int row) {
	int item = s_order[row];
	return item >= GRAPHICS && HostGraphicsHidden(item - GRAPHICS);
}
float TextStringWidth(float scale, char * text);
static BOOL s_open;
static int s_selected;   // a row of s_order
static int s_heldFor, s_repeatAt;      // ticks the direction has been held, and the tick it repeats next
static float s_stickY, s_stickX;       // last stick position, to detect new presses
static char * s_shuffleNames[3] = { "Normal", "Shuffle Chapter Music", "Shuffle All Music" };

BOOL PauseSettingsOpen() { return s_open; }

// Draw the game behind the settings while a display or graphics setting is selected (Event/ActMan.cpp), to preview it
BOOL PauseSettingsSeeThrough() { return s_open && s_selected >= DISPLAY; }

extern "C" int HostNetSession(void);   // host/net.cpp

void PauseSettingsShow() {
	// not in a network session, where they would open on every machine and change its settings
	if (HostNetSession()) return;
	s_open = TRUE;
	s_selected = 0;
	s_heldFor = 0;
	s_stickX = s_stickY = 0.0f;
	playSound(eSFXFILE_SYS, 0, NULL);
}

static void Change(int direction) {
	float music, effects;
	g_SaveData.GetVolumeSettings(&music, &effects);
	int item = s_order[s_selected];
	switch (item) {
	case 0:
		g_SaveData.SetRumbleEnabled(!g_SaveData.GetRumbleEnabled());
		if (g_SaveData.GetRumbleEnabled()) g_rumble.Start(g_activeController, 1, NULL);
		break;
	case 1:
	case 2: {
		float & volume = item == 1 ? music : effects;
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
	default:
		HostGraphicsChange(item - GRAPHICS, direction);
		break;
	}
	playSound(eSFXFILE_SYS, 1, NULL);
	// log the setting and its new value
	char value[64];
	g_SaveData.GetVolumeSettings(&music, &effects);
	switch (item) {
	case 0: sprintf(value, "%s", g_SaveData.GetRumbleEnabled() ? "On" : "Off"); break;
	case 1: sprintf(value, "%d%%", (int)(music * 100.0f + 0.5f)); break;
	case 2: sprintf(value, "%d%%", (int)(effects * 100.0f + 0.5f)); break;
	case 3: sprintf(value, "%s", s_shuffleNames[g_SaveData.GetMusicShuffle() <= 2 ? g_SaveData.GetMusicShuffle() : 0]); break;
	case 4: sprintf(value, "%d x %d", HostDisplayWidth(), HostDisplayHeight()); break;
	case 5: sprintf(value, "%s", HostIsFullscreen() ? "On" : "Off"); break;
	default: HostGraphicsText(item - GRAPHICS, value, sizeof value); break;
	}
	HostLog("setting: %s = %s", item < GRAPHICS ? g_optionsPageNames[1][item]   /* English */ : s_graphicsNames[item - GRAPHICS], value);
}

// Reads the pad while the settings are open. Returns FALSE when they aren't, and the pause menu reads it.
BOOL PauseSettingsInput() {
	if (!s_open) return FALSE;
	HostScreen("settings row=%d item=%d", s_selected, s_order[s_selected]);   // for test scripts (host/script.cpp)
	if (HostReporting()) return TRUE;
	const Inputs & in = g_activeControllerInput;
	if (s_order[s_selected] == REPORT && in.pressedButtonMask & 4) {   // A
		Change(1);
		return TRUE;
	}
	if (in.pressedButtonMask & (0x40 | 8 | 2 | 4 | 1)) {   // close on Y, B, Back, A or Start
		s_open = FALSE;
		playSound(eSFXFILE_SYS, 2, NULL);
		return TRUE;
	}
	// a direction acts when pressed, then every 6 ticks after 20 held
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
		do s_selected = (s_selected + vertical + ROWS) % ROWS;
		while (Hidden(s_selected));
		playSound(eSFXFILE_SYS, 1, NULL);
	} else if (horizontal && (s_heldFor == 1 || s_order[s_selected] == 1 || s_order[s_selected] == 2 || s_order[s_selected] == HDR_WHITE || s_order[s_selected] == HDR_PEAK || s_order[s_selected] == MOUSE_SENS || s_order[s_selected] == STICK_SENS || s_order[s_selected] == STICK_DEAD || s_order[s_selected] == HUD_WIDTH || s_order[s_selected] == HUD_HEIGHT)) {
		Change(horizontal);   // only volumes, HDR brightness and peak, mouse and stick sensitivity, dead zone and the HUD's place repeat
	}
	return TRUE;
}

// Layout on the 640x480 picture: the title, the first row and the lowest place for the last row
static const float TITLE_Y = 22.0f, FIRST_Y = 50.0f, LAST_Y = 436.0f, MOST_STEP = 17.0f;

static void Text(float x, float y, DWORD colour, float scale, char * text) {
	drawText(x, y, 1.05f, colour, scale, scale, text);
}

void PauseSettingsReset() { s_open = FALSE; }

// Fills the window with the pause screen's teal behind the settings when nothing else is there, as in the garage's
// menu. Skipped while the game is shown behind them.
void PauseSettingsBackdrop() {
	if (!s_open || PauseSettingsSeeThrough()) return;
	static unsigned long drawn = (unsigned long)-1;
	unsigned long frame = HostFrameNumber();
	if (frame == drawn) return;
	drawn = frame;
	ScreenVertex box[2] = {
		{ 0.0f, 0.0f, 0xFF469696, 0.0f, 0.0f, 0.0f },
		{ 640.0f, 480.0f, 0xFF469696, 0.0f, 1.0f, 1.0f },
	};
	if (g_texIndexPerStage[0] != -1) {
		g_texIndexPerStage[0] = -1;
		g_pMGameGLInterface->setTextureByIndex(0, -1);
	}
	if (g_texIndexPerStage[1] != -1) {
		g_texIndexPerStage[1] = -1;
		g_pMGameGLInterface->setTextureByIndex(1, -1);
	}
	g_quadBatch->SetDepth(1.51f, 0);
	g_quadBatch->DrawQuad(box, 1);
	g_quadBatch->SetDepth(5.0f, 0);
}

// host/input.cpp: a control's key (3 Y, 1 B, 16 to 19 left stick up, down, left, right), or NULL on a pad.
// HostButtonHint falls back to the pad's name for it.
extern "C" const char * HostKeyHint(int control);
extern "C" const char * HostButtonHint(int control);

// "Y  Settings" in the bottom left corner of the pause screen and title menu, with the player's key on a keyboard
void DrawSettingsHint() {
	char text[48];
	sprintf(text, "%s  Settings", HostButtonHint(3));
	Text(40.0f, 444.0f, 0xFFFFFFFF, 0.6f, text);
}

// Return to Title, on X in the pause screen. Only in story missions, where the sequence goes to the step the mission
// names (CActSequence::ReturnFromStoryOrVsMission). Tutorials and test runs always end in the garage.
BOOL PauseTitleOffered() {
	CActSequence * sequence = (CActSequence *)g_lpActMan->GetAction((eACTID)0);
	return sequence != NULL && sequence->m_NextMethod == eSEQUENCE_WaitEndStoryOrVsMission;
}

// "X  Title Screen" above the settings hint
void DrawTitleHint() {
	char text[48];
	sprintf(text, "%s  Title Screen", HostButtonHint(2));
	Text(40.0f, 426.0f, 0xFFFFFFFF, 0.6f, text);
}

// Quit to Desktop, on Back in the pause screen and title menu. Not in a network session, whose machines share their
// pads.
BOOL QuitOffered() {
#ifdef __ANDROID__
	return FALSE;   // phones have their own way to leave an app
#else
	return !HostNetSession();
#endif
}

void AskQuit(CActBase * parent, int * done, int * choice) {
	char prompt[32];
	sprintf(prompt, "Quit to Desktop%s", g_Language.Get() == 0 ? "\201H" : "?");   // the Japanese font's question mark
	playSound(eSFXFILE_SYS, 0, NULL);
	new CChoiceBox(parent, eACTID_NOTINDEXED, (eACTFLAG)0x100, done, choice, 0, prompt, 0);
}

// The quit prompt for the title, which hasn't loaded CChoiceBox's pictures: the panel and the two answers. CChoiceBox
// still draws the words.
void DrawQuitBox(int choice) {
	static const struct { float left, top, right, bottom; DWORD colour; } parts[] = {
		{ 194.0f, 205.0f, 446.0f, 275.0f, 0xFFFFFFFF }, { 196.0f, 207.0f, 444.0f, 273.0f, 0xFF000000 }, { 198.0f, 211.0f, 442.0f, 236.0f, 0xFF008080 } };
	for (int stage = 0; stage < 2; stage++) {
		if (g_texIndexPerStage[stage] == -1) continue;
		g_texIndexPerStage[stage] = -1;
		g_pMGameGLInterface->setTextureByIndex(stage, -1);
	}
	g_quadBatch->SetDepth(1.51f, 0);
	for (UINT i = 0; i < sizeof parts / sizeof *parts; i++) {
		ScreenVertex box[2] = {
			{ parts[i].left, parts[i].top, parts[i].colour, 0.0f, 0.0f, 0.0f },
			{ parts[i].right, parts[i].bottom, parts[i].colour, 0.0f, 1.0f, 1.0f },
		};
		g_quadBatch->DrawQuad(box, 1);
	}
	g_quadBatch->SetDepth(5.0f, 0);
	Text(270.0f - TextStringWidth(1.0f, "YES") * 0.5f, 243.0f, choice == 0 ? 0xFFFF2020 : 0xFFFFFFFF, 1.0f, "YES");
	Text(370.0f - TextStringWidth(1.0f, "NO") * 0.5f, 243.0f, choice == 1 ? 0xFFFF2020 : 0xFFFFFFFF, 1.0f, "NO");
}

// "Back  Quit to Desktop", above the other hints
void DrawQuitHint(BOOL overTitle) {
	char text[48];
	sprintf(text, "%s  Quit to Desktop", HostButtonHint(8));
	Text(40.0f, overTitle ? 408.0f : 426.0f, 0xFFFFFFFF, 0.6f, text);
}

// Draws the open settings, or their hint, for the pause screen, the title and the garage's menu. Only once per frame:
// the garage's menu is drawn twice, and drawing the text twice overflows the text renderer's buffers.
void PauseSettingsOverlay() {
	static unsigned long drawn = (unsigned long)-1;
	unsigned long frame = HostFrameNumber();
	if (frame == drawn) return;
	drawn = frame;
	if (HostReporting()) return;   // not in the report's picture
	if (!s_open) {
		DrawSettingsHint();
		return;
	}
	float music, effects;
	g_SaveData.GetVolumeSettings(&music, &effects);
	char resolution[32], musicText[16], effectText[16];
	sprintf(resolution, "%d x %d", HostDisplayWidth(), HostDisplayHeight());
	sprintf(musicText, "%d%%", (int)(music * 100.0f + 0.5f));
	sprintf(effectText, "%d%%", (int)(effects * 100.0f + 0.5f));
	DWORD shuffle = g_SaveData.GetMusicShuffle();
	char * values[GRAPHICS] = {
		g_SaveData.GetRumbleEnabled() ? (char *)"On" : (char *)"Off", musicText, effectText,
		s_shuffleNames[shuffle <= 2 ? shuffle : 0], resolution, HostIsFullscreen() ? (char *)"On" : (char *)"Off"
	};
	char graphics[ITEMS - GRAPHICS][48];
	Text(90.0f, TITLE_Y, 0xFFFFFFFF, 0.9f, "Settings");
	// HDR Peak is set against a test pattern drawn while its row is selected (host/device.cpp)
	HostGraphicsShowing(s_order[s_selected] >= GRAPHICS ? s_order[s_selected] - GRAPHICS : -1);
	// spread the visible rows from FIRST_Y to LAST_Y, at most MOST_STEP apart, with a gap between groups
	int shown = 0;
	for (int row = 0; row < ROWS; row++) if (!Hidden(row)) shown++;
	float gap = 10.0f;
	float step = shown > 1 ? (LAST_Y - FIRST_Y - 4 * gap) / (shown - 1) : MOST_STEP;
	if (step > MOST_STEP) step = MOST_STEP;
	int line = 0;
	for (int row = 0; row < ROWS; row++) {
		if (Hidden(row)) continue;
		int i = s_order[row];
		float y = FIRST_Y + line * step + (row >= AUDIO ? gap : 0.0f) + (row >= DISPLAY ? gap : 0.0f) + (row >= QUALITY ? gap : 0.0f) + (row == ROWS - 1 ? gap : 0.0f);
		line++;
		DWORD colour = row == s_selected ? 0xFFFFA000 : 0xFFFFFFFF;
		if (i >= GRAPHICS && HostGraphicsLocked(i - GRAPHICS)) colour = (colour & 0x00FFFFFF) | 0x60000000;
		const char * name = i < GRAPHICS ? g_optionsPageNames[g_Language.Get()][i] : s_graphicsNames[i - GRAPHICS];
		char * value = i < GRAPHICS ? values[i] : nullptr;
		if (i >= GRAPHICS) {
			HostGraphicsText(i - GRAPHICS, graphics[i - GRAPHICS], sizeof graphics[0]);
			value = graphics[i - GRAPHICS];
		}
		if (row == s_selected) Text(68.0f, y, colour, 0.52f, ">");
		Text(90.0f, y, colour, 0.52f, (char *)name);
		Text(340.0f, y, colour, 0.52f, value);
	}
	const char * up = HostKeyHint(16), * down = HostKeyHint(17), * left = HostKeyHint(18), * right = HostKeyHint(19);
	const char * y = HostKeyHint(3), * b = HostKeyHint(1);
	char keys[160];
	if (s_order[s_selected] == REPORT) {
		sprintf(keys, "%s Report    %s/%s Close", HostButtonHint(0), HostButtonHint(3), HostButtonHint(1));
		Text(90.0f, 456.0f, 0xFFFFFFFF, 0.5f, keys);
	} else if (up && down && left && right && y && b) {
		sprintf(keys, "%s/%s Select    %s/%s Change    %s/%s Close", up, down, left, right, y, b);
		Text(90.0f, 456.0f, 0xFFFFFFFF, 0.5f, keys);
	} else {
		sprintf(keys, "UP/DOWN Select    LEFT/RIGHT Change    %s/%s Close", HostButtonHint(3), HostButtonHint(1));
		Text(90.0f, 456.0f, 0xFFFFFFFF, 0.5f, keys);
	}
}
