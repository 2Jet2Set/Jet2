/* The full garage menu (CRoboyMenuFull), and resetHighScores */

#include <string.h>
#include "../Menu/RoboyMenuFull.hpp"
#include "../Event/CFadeManager.hpp"
#include "PadHost.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../SharedTables.hpp"
extern "C" int HostNetState(void);   // host/online.cpp

extern "C" void HostCycleResolution(int direction);
extern "C" void HostToggleFullscreen();

// Address: 0x00075DE0
// the settings menu shared by the pause screen, the title and the garage (Menu/PauseSettings.cpp)
void PauseSettingsShow();
BOOL PauseSettingsInput();
BOOL PauseSettingsOpen();
static BOOL s_saveSettings;   // settings opened from the Save page (1), which is hidden meanwhile

void CreateFullRoboyMenu(void * unused, DWORD inGarage) {
	if (inGarage == 0) {
		SetFadeEndColour(0xFF000000, 1/12.f);
	}
	if (g_lpActMan->GetAction(eACTID_ROBOYMENUFULL) == NULL) {
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYINGARAGE, inGarage);
		new CRoboyMenuFull(g_lpActMan->GetAction(eACTID_ACTSEQUENCE), eACTID_ROBOYMENUFULL, (eACTFLAG)(eACTFLAG_CAMERA | eACTFLAG_NODRAWLIST | eACTFLAG_DRAWLAST));
	}
}

static BOOL s_titleSettingsShortcut;
static BOOL s_titleSettingsSkipInput;

void OpenTitleSettingsShortcut() {
	if (g_lpActMan->GetAction(eACTID_ROBOYMENUFULL) != NULL) return;
	g_lpActMan->SetGlobal((eGLOBAL)0x1A9, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x1A3, 13);
	g_lpActMan->SetGlobal((eGLOBAL)0x1A4, 3);
	new CRoboyMenuFull(g_lpActMan->GetAction(eACTID_ACTSEQUENCE), eACTID_ROBOYMENUFULL, (eACTFLAG)0x10003);
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	if (menu == NULL) return;
	menu->SetState(3);
	DisarmButtons();
	s_titleSettingsSkipInput = TRUE;
	// The title screen can run in the same frame. Drop its confirm press, or it would save and close the page at
	// once.
	for (UINT i = 0; i < 4; i++) {
		g_inputs[i].pressedButtonMask = 0;
	}
	g_activeControllerInput.pressedButtonMask = 0;
	s_titleSettingsShortcut = TRUE;
}

BOOL IsTitleSettingsShortcutActive() {
	return s_titleSettingsShortcut;
}

BOOL ConsumeTitleSettingsOpenInput() {
	if (!s_titleSettingsSkipInput) return FALSE;
	s_titleSettingsSkipInput = FALSE;
	return TRUE;
}

// Address: 0x00075E90
// A or start
void CRoboyMenuFull::SelectItem() {
	SXboxSaveInfoHeader headers[9];
	switch (this->page) {
	case eROBOYPAGE_MAIN:
		switch (this->pages[eROBOYPAGE_MAIN].selection) {
		case eROBOYITEM_GRAFFITI:
			g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, eROBOYPAGE_MAIN);
			g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, this->pages[this->page].selection);
			g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_MENU);
			g_lpActMan->SetGlobal(eGLOBAL_OPENGRAFFITIMENU, 1);
			this->state = STATE_CLOSES;
			SetFadeEndColour(0xFF000000, 1/12.f);
			break;
		case eROBOYITEM_MUSIC: {
			UINT i;
			DWORD music;
			this->SetPageChild(eROBOYPAGE_MAIN, FALSE);
			this->page = this->items[eROBOYPAGE_MAIN][this->pages[eROBOYPAGE_MAIN].selection].page;
			music = g_SaveData.GetGarageMusic();
			this->pages[this->page].selection = 0;   // Shuffle, when the song isn't in the list
			for (i = 0; i < this->songCount; i++) {
				if (music == (DWORD)this->items[this->page][i].value) {
					this->pages[this->page].selection = i;
					break;
				}
			}
			if (this->inGarage == 0) {
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, this->page);
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, this->pages[this->page].selection);
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_MENU);
				this->state = STATE_CLOSES;
			} else {
				this->SetPageChild(this->page, TRUE);
			}
			break;
		}
		case eROBOYITEM_CHARACTERS:
			this->SetPageChild(eROBOYPAGE_MAIN, FALSE);
			g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, eROBOYPAGE_MAIN);
			if (this->inGarage != 0) {
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, eROBOYITEM_CHARACTERS);
			} else {
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, 0);
			}
			g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_CHARACTERSELECT);
			this->state = STATE_CLOSES;
			break;
		case eROBOYITEM_TESTRUNS:
			this->SetPageChild(eROBOYPAGE_MAIN, FALSE);
			this->page = this->items[eROBOYPAGE_MAIN][this->pages[eROBOYPAGE_MAIN].selection].page;
			this->pages[this->page].selection = 0;
			while (!this->items[this->page][this->pages[this->page].selection].enabled) {
				this->pages[this->page].selection++;
				if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
					this->pages[this->page].selection = 0;
				}
			}
			if (this->inGarage == 0) {
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, this->page);
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, this->pages[this->page].selection);
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_MENU);
				this->state = STATE_CLOSES;
			} else {
				this->SetPageChild(this->page, TRUE);
			}
			break;
		case eROBOYITEM_TUTORIAL:
			this->SetPageChild(eROBOYPAGE_MAIN, FALSE);
			this->page = this->items[eROBOYPAGE_MAIN][this->pages[eROBOYPAGE_MAIN].selection].page;
			this->pages[this->page].selection = 0;
			while (!this->items[this->page][this->pages[this->page].selection].enabled) {
				this->pages[this->page].selection++;
				if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
					this->pages[this->page].selection = 0;
				}
			}
			this->SetPageChild(this->page, TRUE);
			break;
		default:
			this->SetPageChild(eROBOYPAGE_MAIN, FALSE);
			this->page = this->items[eROBOYPAGE_MAIN][this->pages[eROBOYPAGE_MAIN].selection].page;
			this->pages[this->page].selection = 0;
			this->SetPageChild(this->page, TRUE);
			break;
		}
		break;
	case eROBOYPAGE_TESTRUNS:
		this->SetPageChild(eROBOYPAGE_TESTRUNS, FALSE);
		this->page = this->items[eROBOYPAGE_TESTRUNS][this->pages[eROBOYPAGE_TESTRUNS].selection].page;
		this->pages[this->page].selection = 0;
		while (!this->items[this->page][this->pages[this->page].selection].enabled) {
			this->pages[this->page].selection++;
			if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
				this->pages[this->page].selection = 0;
			}
		}
		this->SetPageChild(this->page, TRUE);
		break;
	case eROBOYPAGE_SYSTEM:
		switch (this->pages[eROBOYPAGE_SYSTEM].selection) {
		case SYSTEM_SAVE:
			// nothing is saved in the online world (Input/PauseScreenInput.cpp)
			if (HostNetState() == 3) {
				playSound(eSFXFILE_SYS, 2, NULL);
				break;
			}
			if (g_XboxSaveManager.CanSave(headers)) {
				this->SetPageChild(this->page, FALSE);
				this->page = eROBOYPAGE_SAVE;
				CreateSaveMenu(eSAVEMODE_SAVE, headers);
			} else {
				this->state = STATE_MESSAGE;
				showInsufficientMemory(g_activeController);
			}
			this->pages[this->page].selection = 0;
			break;
		case SYSTEM_OPTIONS:
			// Open the shared settings menu over the Save page instead of leaving the garage for the Options page
			this->SetPageChild(1, FALSE);
			PauseSettingsShow();
			s_saveSettings = TRUE;
			break;
			this->FillOptionItems();
			this->SetPageChild(this->page, FALSE);
			this->page = eROBOYPAGE_OPTIONS;
			this->pages[eROBOYPAGE_OPTIONS].selection = OPTION_RUMBLE;
			if (this->inGarage == 0) {
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, this->page);
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, this->pages[this->page].selection);
				g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_MENU);
				this->state = STATE_CLOSES;
			} else {
				this->SetPageChild(this->page, TRUE);
			}
			break;
		}
		break;
	case eROBOYPAGE_OPTIONS:
		g_SaveData.SetRumbleEnabled(this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].value);
		g_SaveData.SetVolumeSettings(this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue, this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue);
		g_SaveData.SetMusicShuffle(this->items[13][3].value);
		if (s_titleSettingsShortcut) {
			this->SetPageChild(this->page, FALSE);
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			s_titleSettingsShortcut = FALSE;
			break;
		}
		this->SetPageChild(this->page, FALSE);
		this->page = this->pages[this->page].parent;
		this->SetPageChild(this->page, TRUE);
		break;
	case eROBOYPAGE_MUSIC: {
		CGarageMusicPage * music = (CGarageMusicPage *)g_lpActMan->GetAction(this->children[CHILD_MUSIC]);
		if (music != NULL) {
			g_SaveData.SetGarageMusic(this->items[eROBOYPAGE_MUSIC][this->pages[this->page].selection].value);
			music->StartSongChange();
		}
		break;
	}
	case 7:
		this->SetPageChild(7, FALSE);
		this->page = this->pages[this->page].parent;
		break;
	case eROBOYPAGE_JETGRAFFITI:
	case eROBOYPAGE_JETTECH:
	case eROBOYPAGE_JETDASH:
	case eROBOYPAGE_JETFLAG:
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, this->page);
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, this->pages[this->page].selection);
		g_lpActMan->SetGlobal(eGLOBAL_MENUSELECTEDCHAPTER, this->items[this->page][this->pages[this->page].selection].value);
		g_lpActMan->SetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34, this->items[this->page][this->pages[this->page].selection].page);
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_MENU);
		this->state = STATE_CLOSES;
		break;
	case eROBOYPAGE_TUTORIAL:
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, eROBOYPAGE_TUTORIAL);
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, this->pages[this->page].selection);
		g_lpActMan->SetGlobal(eGLOBAL_MENUSELECTEDCHAPTER, eCHAPTER_TUTORIAL);
		g_lpActMan->SetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34, this->pages[this->page].selection);
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_TUTORIAL);
		this->state = STATE_CLOSES;
		break;
	case eROBOYPAGE_CHARACTERS:
	case eROBOYPAGE_GRAFFITI:
	case eROBOYPAGE_SAVE:
		break;
	}
	playSound(eSFXFILE_SYS, eSYSSOUND_OK, NULL);
}

// Address: 0x00076660
// B or back: to the parent page, or out of the menu from page 0
void CRoboyMenuFull::GoBack() {
	int parent;
	switch (this->page) {
	case eROBOYPAGE_MAIN:
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYPAGE, eROBOYPAGE_MAIN);
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYSELECTION, 0);
		g_lpActMan->SetGlobal(eGLOBAL_ROBOYEXITTYPE, eROBOYEXIT_CLOSED);
		this->state = STATE_CLOSES;
		SetFadeEndColour(0xFF000000, 1/12.f);
		break;
	case 16:
		this->SetPageChild(16, FALSE);
		this->page = this->pages[this->page].parent;
		playSound(eSFXFILE_SYS, eSYSSOUND_BACK, NULL);
		return;
	case eROBOYPAGE_MUSIC: {
		CGarageMusicPage * music = (CGarageMusicPage *)g_lpActMan->GetAction(this->children[CHILD_MUSIC]);
		if (music == NULL || !music->IsMovable()) {
			break;
		}
		this->SetPageChild(this->page, FALSE);
		parent = this->pages[this->page].parent;
		this->page = parent;
		this->SetPageChild(parent, TRUE);
		break;
	}
	case 7:
		this->SetPageChild(7, FALSE);
		this->page = this->pages[this->page].parent;
		playSound(eSFXFILE_SYS, eSYSSOUND_BACK, NULL);
		return;
	case eROBOYPAGE_OPTIONS:
		g_SaveData.SetVolumeSettings(this->musicVolume, this->effectVolume);
		// backing out restores the saved shuffle, like the volumes
		this->items[13][3].value = g_SaveData.GetMusicShuffle();
		if (s_titleSettingsShortcut) {
			this->SetPageChild(this->page, FALSE);
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			s_titleSettingsShortcut = FALSE;
			playSound(eSFXFILE_SYS, 2, NULL);
			return;
		}
		this->SetPageChild(this->page, FALSE);
		parent = this->pages[this->page].parent;
		this->page = parent;
		this->SetPageChild(parent, TRUE);
		break;
	default:
		this->SetPageChild(this->page, FALSE);
		parent = this->pages[this->page].parent;
		this->page = parent;
		this->SetPageChild(parent, TRUE);
		break;
	}
	playSound(eSFXFILE_SYS, eSYSSOUND_BACK, NULL);
}

// Address: 0x00076850
// Previous item, wrapping. Skips disabled items on pages 8 to 11.
void CRoboyMenuFull::CursorUp() {
	switch (this->page) {
	case eROBOYPAGE_OPTIONS:
		this->pages[this->page].selection--;
		if (this->pages[this->page].selection < 0) {
			this->pages[this->page].selection = this->pages[this->page].count - 1;
		}
		break;
	case eROBOYPAGE_MUSIC: {
		CGarageMusicPage * music = (CGarageMusicPage *)g_lpActMan->GetAction(this->children[CHILD_MUSIC]);
		if (music != NULL && music->IsMovable()) {
			this->pages[this->page].selection--;
			if (this->pages[this->page].selection < 0) {
				this->pages[this->page].selection = this->pages[this->page].count - 1;
			}
		}
		break;
	}
	case eROBOYPAGE_JETGRAFFITI:
	case eROBOYPAGE_JETTECH:
	case eROBOYPAGE_JETDASH:
	case eROBOYPAGE_JETFLAG:
		this->pages[this->page].selection--;
		if (this->pages[this->page].selection < 0) {
			this->pages[this->page].selection = this->pages[this->page].count - 1;
		}
		while (!this->items[this->page][this->pages[this->page].selection].enabled) {
			this->pages[this->page].selection--;
			if (this->pages[this->page].selection < 0) {
				this->pages[this->page].selection = this->pages[this->page].count - 1;
			}
		}
		break;
	case eROBOYPAGE_TESTRUNS:
	case 7:
	case eROBOYPAGE_SAVE:
		break;
	}
}

// Address: 0x000769F0
// Next item, wrapping. Skips disabled items on pages 8 to 11.
void CRoboyMenuFull::CursorDown() {
	switch (this->page) {
	case eROBOYPAGE_OPTIONS:
		this->pages[this->page].selection++;
		if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
			this->pages[this->page].selection = 0;
		}
		break;
	case eROBOYPAGE_MUSIC: {
		CGarageMusicPage * music = (CGarageMusicPage *)g_lpActMan->GetAction(this->children[CHILD_MUSIC]);
		if (music != NULL && music->IsMovable()) {
			this->pages[this->page].selection++;
			if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
				this->pages[this->page].selection = 0;
			}
		}
		break;
	}
	case eROBOYPAGE_JETGRAFFITI:
	case eROBOYPAGE_JETTECH:
	case eROBOYPAGE_JETDASH:
	case eROBOYPAGE_JETFLAG:
		this->pages[this->page].selection++;
		if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
			this->pages[this->page].selection = 0;
		}
		while (!this->items[this->page][this->pages[this->page].selection].enabled) {
			this->pages[this->page].selection++;
			if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
				this->pages[this->page].selection = 0;
			}
		}
		break;
	case eROBOYPAGE_TESTRUNS:
	case 7:
	case eROBOYPAGE_SAVE:
		break;
	}
}

// Address: 0x00076BA0
// Previous item on pages 0, 1, 3 and 6. On page 13 turns the setting down (rumble wraps, volumes step by 0.05).
void CRoboyMenuFull::CursorLeft() {
	float volume;
	switch (this->page) {
	case eROBOYPAGE_SYSTEM:
		this->pages[eROBOYPAGE_SYSTEM].selection--;
		if (this->pages[this->page].selection < 0) {
			this->pages[this->page].selection = this->pages[this->page].count - 1;
		}
		break;
	case eROBOYPAGE_MAIN:
	case eROBOYPAGE_TUTORIAL:
	case eROBOYPAGE_TESTRUNS:
		this->pages[this->page].selection--;
		if (this->pages[this->page].selection < 0) {
			this->pages[this->page].selection = this->pages[this->page].count - 1;
		}
		while (!this->items[this->page][this->pages[this->page].selection].enabled) {
			this->pages[this->page].selection--;
			if (this->pages[this->page].selection < 0) {
				this->pages[this->page].selection = this->pages[this->page].count - 1;
			}
		}
		break;
	case eROBOYPAGE_OPTIONS:
		switch (this->pages[eROBOYPAGE_OPTIONS].selection) {
		case OPTION_RUMBLE:
			this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].value--;
			if (this->items[this->page][this->pages[this->page].selection].value < 0) {
				this->items[this->page][this->pages[this->page].selection].value = 1;
			}
			// a defect: the pad shakes only if rumble was on already; the new setting is saved in SelectItem
			if (this->items[this->page][this->pages[this->page].selection].value == 1) {
				g_rumble.Start(g_activeController, 1, NULL);
			}
			break;
		case OPTION_MUSIC:
			volume = this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue - 0.05f;
			if (volume < 0.0f) {
				volume = 0.0f;
			}
			this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue = volume;
			g_SaveData.SetVolumeSettings(this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue, this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue);
			break;
		case OPTION_EFFECTS:
			volume = this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue - 0.05f;
			if (volume < 0.0f) {
				volume = 0.0f;
			}
			this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue = volume;
			g_SaveData.SetVolumeSettings(this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue, this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue);
			break;
		case 3:
			this->items[13][3].value--;
			if (this->items[13][3].value < 0) this->items[13][3].value = 2;
			break;
		case 4:
			HostCycleResolution(-1);
			break;
		case 5:
			HostToggleFullscreen();
			break;
		}
		break;
	case eROBOYPAGE_CHARACTERS:
	case eROBOYPAGE_GRAFFITI:
	case eROBOYPAGE_MUSIC:
	case 7:
	case eROBOYPAGE_JETGRAFFITI:
	case eROBOYPAGE_JETTECH:
	case eROBOYPAGE_JETDASH:
	case eROBOYPAGE_JETFLAG:
	case eROBOYPAGE_SAVE:
		break;
	}
}

// Address: 0x00076DC0
// Next item on pages 0, 1, 3 and 6. On page 13 turns the setting up.
void CRoboyMenuFull::CursorRight() {
	float volume;
	switch (this->page) {
	case eROBOYPAGE_SYSTEM:
		this->pages[eROBOYPAGE_SYSTEM].selection++;
		if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
			this->pages[this->page].selection = 0;
		}
		break;
	case eROBOYPAGE_MAIN:
	case eROBOYPAGE_TUTORIAL:
	case eROBOYPAGE_TESTRUNS:
		this->pages[this->page].selection++;
		if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
			this->pages[this->page].selection = 0;
		}
		while (!this->items[this->page][this->pages[this->page].selection].enabled) {
			this->pages[this->page].selection++;
			if (this->pages[this->page].selection > this->pages[this->page].count - 1) {
				this->pages[this->page].selection = 0;
			}
		}
		break;
	case eROBOYPAGE_OPTIONS:
		switch (this->pages[eROBOYPAGE_OPTIONS].selection) {
		case OPTION_RUMBLE:
			this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].value++;
			if (this->items[this->page][this->pages[this->page].selection].value > 1) {
				this->items[this->page][this->pages[this->page].selection].value = 0;
			}
			if (this->items[this->page][this->pages[this->page].selection].value == 1) {
				g_rumble.Start(g_activeController, 1, NULL);
			}
			break;
		case OPTION_MUSIC:
			volume = this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue + 0.05f;
			if (volume > 1.0f) {
				volume = 1.0f;
			}
			this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue = volume;
			g_SaveData.SetVolumeSettings(this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue, this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue);
			break;
		case OPTION_EFFECTS:
			volume = this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue + 0.05f;
			if (volume > 1.0f) {
				volume = 1.0f;
			}
			this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue = volume;
			g_SaveData.SetVolumeSettings(this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue, this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue);
			break;
		case 3:
			this->items[13][3].value++;
			if (this->items[13][3].value > 2) this->items[13][3].value = 0;
			break;
		case 4:
			HostCycleResolution(1);
			break;
		case 5:
			HostToggleFullscreen();
			break;
		}
		break;
	case eROBOYPAGE_CHARACTERS:
	case eROBOYPAGE_GRAFFITI:
	case eROBOYPAGE_MUSIC:
	case 7:
	case eROBOYPAGE_JETGRAFFITI:
	case eROBOYPAGE_JETTECH:
	case eROBOYPAGE_JETDASH:
	case eROBOYPAGE_JETFLAG:
	case eROBOYPAGE_SAVE:
		break;
	}
}

// Address: 0x00077000
// A held direction repeats after 15 frames, then faster, down to 10
void CRoboyMenuFull::PollController() {
	if (!this->inputEnabled) {
		return;
	}
	// The Options page (13) shows the shared settings menu instead (Menu/PauseSettings.cpp). Closing it confirms the
	// page, since backing out would restore the old volumes.
	if (s_saveSettings) {
		PauseSettingsInput();
		if (!PauseSettingsOpen()) {
			s_saveSettings = FALSE;
			this->SetPageChild(1, TRUE);
		}
		return;
	}
	static BOOL s_pageSettings;
	if (this->page == 13) {
		if (!s_pageSettings) {
			s_pageSettings = TRUE;
			this->SetPageChild(13, FALSE);
			PauseSettingsShow();
			return;
		}
		PauseSettingsInput();
		if (!PauseSettingsOpen()) {
			s_pageSettings = FALSE;
			float music, effects;
			g_SaveData.GetVolumeSettings(&music, &effects);
			this->items[13][0].value = g_SaveData.GetRumbleEnabled();
			this->items[13][1].fValue = music;
			this->items[13][2].fValue = effects;
			this->items[13][3].value = g_SaveData.GetMusicShuffle();
			this->SelectItem();
		}
		return;
	}
	// for test scripts (host/script.cpp)
	HostScreen("garage page=%d item=%d", this->page, this->pages[this->page].selection);
	if (g_activeControllerInput.pressedButtonMask & ePAD_A) {
		this->SelectItem();
		return;
	}
	if (g_activeControllerInput.pressedButtonMask & ePAD_START) {
		this->SelectItem();
		return;
	}
	if (g_activeControllerInput.pressedButtonMask & ePAD_B) {
		this->GoBack();
		return;
	}
	if (g_activeControllerInput.pressedButtonMask & ePAD_BACK) {
		this->GoBack();
		return;
	}

	if (g_activeControllerInput.pressedButtonMask & ePAD_UP) {
		this->CursorUp();
		return;
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_UP) {
		if (++this->timers[eREPEAT_UP].count > this->timers[eREPEAT_UP].delay) {
			this->CursorUp();
			this->timers[eREPEAT_UP].count = 0;
			if (--this->timers[eREPEAT_UP].delay < 10) {
				this->timers[eREPEAT_UP].delay = 10;
			}
			return;
		}
	} else {
		this->timers[eREPEAT_UP].count = 0;
		this->timers[eREPEAT_UP].delay = 15;
	}
	if (g_activeControllerInput.lStickY <= -0.5f) {
		if (this->timers[eREPEAT_STICKUP].count == -1) {
			this->timers[eREPEAT_STICKUP].count = 0;
			this->CursorUp();
			return;
		}
		if (++this->timers[eREPEAT_STICKUP].count > this->timers[eREPEAT_STICKUP].delay) {
			this->CursorUp();
			this->timers[eREPEAT_STICKUP].count = 0;
			if (--this->timers[eREPEAT_STICKUP].delay < 10) {
				this->timers[eREPEAT_STICKUP].delay = 10;
			}
			return;
		}
	} else {
		this->timers[eREPEAT_STICKUP].count = -1;
		this->timers[eREPEAT_STICKUP].delay = 15;
	}

	if (g_activeControllerInput.pressedButtonMask & ePAD_DOWN) {
		this->CursorDown();
		return;
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_DOWN) {
		if (++this->timers[eREPEAT_DOWN].count > this->timers[eREPEAT_DOWN].delay) {
			this->CursorDown();
			this->timers[eREPEAT_DOWN].count = 0;
			if (--this->timers[eREPEAT_DOWN].delay < 10) {
				this->timers[eREPEAT_DOWN].delay = 10;
			}
			return;
		}
	} else {
		this->timers[eREPEAT_DOWN].count = 0;
		this->timers[eREPEAT_DOWN].delay = 15;
	}
	if (g_activeControllerInput.lStickY >= 0.5f) {
		if (this->timers[eREPEAT_STICKDOWN].count == -1) {
			this->timers[eREPEAT_STICKDOWN].count = 0;
			this->CursorDown();
			return;
		}
		if (++this->timers[eREPEAT_STICKDOWN].count > this->timers[eREPEAT_STICKDOWN].delay) {
			this->CursorDown();
			this->timers[eREPEAT_STICKDOWN].count = 0;
			if (--this->timers[eREPEAT_STICKDOWN].delay < 10) {
				this->timers[eREPEAT_STICKDOWN].delay = 10;
			}
			return;
		}
	} else {
		this->timers[eREPEAT_STICKDOWN].count = -1;
		this->timers[eREPEAT_STICKDOWN].delay = 15;
	}

	if (g_activeControllerInput.pressedButtonMask & ePAD_LEFT) {
		this->CursorLeft();
		return;
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_LEFT) {
		if (++this->timers[eREPEAT_LEFT].count > this->timers[eREPEAT_LEFT].delay) {
			this->CursorLeft();
			this->timers[eREPEAT_LEFT].count = 0;
			if (--this->timers[eREPEAT_LEFT].delay < 10) {
				this->timers[eREPEAT_LEFT].delay = 10;
			}
			return;
		}
	} else {
		this->timers[eREPEAT_LEFT].count = 0;
		this->timers[eREPEAT_LEFT].delay = 15;
	}
	if (g_activeControllerInput.lStickX <= -0.5f) {
		if (this->timers[eREPEAT_STICKLEFT].count == -1) {
			this->timers[eREPEAT_STICKLEFT].count = 0;
			this->CursorLeft();
			return;
		}
		if (++this->timers[eREPEAT_STICKLEFT].count > this->timers[eREPEAT_STICKLEFT].delay) {
			this->CursorLeft();
			this->timers[eREPEAT_STICKLEFT].count = 0;
			if (--this->timers[eREPEAT_STICKLEFT].delay < 10) {
				this->timers[eREPEAT_STICKLEFT].delay = 10;
			}
			return;
		}
	} else {
		this->timers[eREPEAT_STICKLEFT].count = -1;
		this->timers[eREPEAT_STICKLEFT].delay = 15;
	}

	if (g_activeControllerInput.pressedButtonMask & ePAD_RIGHT) {
		this->CursorRight();
		return;
	}
	if (g_activeControllerInput.heldButtonMask & ePAD_RIGHT) {
		if (++this->timers[eREPEAT_RIGHT].count > this->timers[eREPEAT_RIGHT].delay) {
			this->CursorRight();
			this->timers[eREPEAT_RIGHT].count = 0;
			if (--this->timers[eREPEAT_RIGHT].delay < 10) {
				this->timers[eREPEAT_RIGHT].delay = 10;
			}
			return;
		}
	} else {
		this->timers[eREPEAT_RIGHT].count = 0;
		this->timers[eREPEAT_RIGHT].delay = 15;
	}
	if (g_activeControllerInput.lStickX >= 0.5f) {
		if (this->timers[eREPEAT_STICKRIGHT].count == -1) {
			this->timers[eREPEAT_STICKRIGHT].count = 0;
			this->CursorRight();
			return;
		}
		if (++this->timers[eREPEAT_STICKRIGHT].count > this->timers[eREPEAT_STICKRIGHT].delay) {
			this->CursorRight();
			this->timers[eREPEAT_STICKRIGHT].count = 0;
			if (--this->timers[eREPEAT_STICKRIGHT].delay < 10) {
				this->timers[eREPEAT_STICKRIGHT].delay = 10;
			}
		}
	} else {
		this->timers[eREPEAT_STICKRIGHT].count = -1;
		this->timers[eREPEAT_STICKRIGHT].delay = 15;
	}
}

// Address: 0x00077400
// Fills the test run high scores with the defaults. m_dwMinute stays uninitialized, as in the original.
void resetHighScores() {
	ePLAYERCHARID characters[5] = {
		ePLAYERCHARID_BEAT, ePLAYERCHARID_CORN, ePLAYERCHARID_GUM, ePLAYERCHARID_COMBO, ePLAYERCHARID_YOYO
	};
	STestRunScoreUnpacked score; // a defect: m_dwMinute is not set; nothing reads the date and the time
	DWORD stageId;
	int i;
	int rank;

	for (i = 0; i < 13; i++) {
		stageId = g_iStageIndexToId[g_iJetGraffitiStageIds[i]];
		for (rank = 0; rank < 5; rank++) {
			score.m_Character = characters[rank];
			if (rank < 4) {
				score.m_dwScore = g_dwJetGraffitiScoresPerStage[3 - rank][i];
			} else {
				score.m_dwScore = 180000;
			}
			score.m_dwScoreRank = 0;
			score.m_dwTimeRank = 4 - rank;
			score.m_dwYear = 2002;
			score.m_dwMonth = i + 2;
			score.m_dwDay = rank + 1;
			score.m_dwHour = 0;
			score.m_dwSecond = 0;
			g_SaveData.AddHighScore(stageId, eTESTRUN_GRAFFITI, &score);
		}
	}
	for (i = 0; i < 13; i++) {
		stageId = g_iStageIndexToId[g_iJetTechStageIds[i]];
		for (rank = 0; rank < 5; rank++) {
			score.m_Character = characters[rank];
			if (rank < 4) {
				score.m_dwScore = g_dwJetTechScoresPerStage[4 - rank][i];
			} else {
				score.m_dwScore = 100;
			}
			score.m_dwScoreRank = 4 - rank;
			score.m_dwTimeRank = 0;
			score.m_dwYear = 2002;
			score.m_dwMonth = i + 2;
			score.m_dwDay = rank + 1;
			score.m_dwHour = 0;
			score.m_dwSecond = 0;
			g_SaveData.AddHighScore(stageId, eTESTRUN_TECH, &score);
		}
	}
	for (i = 0; i < 6; i++) {
		stageId = g_iStageIndexToId[g_iJetDashStageIds[i]];
		for (rank = 0; rank < 5; rank++) {
			score.m_Character = characters[rank];
			if (rank < 4) {
				score.m_dwScore = g_dwJetDashScoresPerStage[3 - rank][i];
			} else {
				score.m_dwScore = 54000;
			}
			score.m_dwScoreRank = 0;
			score.m_dwTimeRank = 4 - rank;
			score.m_dwYear = 2002;
			score.m_dwMonth = i + 2;
			score.m_dwDay = rank + 1;
			score.m_dwHour = 0;
			score.m_dwSecond = 0;
			g_SaveData.AddHighScore(stageId, eTESTRUN_DASH, &score);
		}
	}
	for (i = 0; i < 7; i++) {
		stageId = g_iStageIndexToId[g_iJetFlagStageIds[i]];
		for (rank = 0; rank < 5; rank++) {
			score.m_Character = characters[rank];
			if (rank < 4) {
				score.m_dwScore = g_dwJetFlagScoresPerStage[3 - rank][i];
			} else {
				score.m_dwScore = 108000;
			}
			score.m_dwScoreRank = 0;
			score.m_dwTimeRank = 4 - rank;
			score.m_dwYear = 2002;
			score.m_dwMonth = i + 2;
			score.m_dwDay = rank + 1;
			score.m_dwHour = 0;
			score.m_dwSecond = 0;
			g_SaveData.AddHighScore(stageId, eTESTRUN_FLAG, &score);
		}
	}
}

// 0 the main page, 1 system, 3 tutorial, 5 music, 6 the test runs, 8 to 11 the stages of each of them, 12
// saving, 13 options. 2 and 4 have no page: the characters and the graffiti are menus of their own.
// Address: 0x0020CFC0
RoboyMenuPage g_roboyMenuPages[17] = {
	{ 0, 6, 0, -1 },
	{ 1, 2, 0, 0 },
	{ 2, 0, 0, 0 },
	{ 3, 0xd, 0, 0 },
	{ 4, 0, 0, 0 },
	{ 5, 0, 0, 0 },
	{ 6, 4, 0, 0 },
	{ 7, 0, 0, 1 },
	{ 8, 0xd, 0, 6 },
	{ 9, 0xd, 0, 6 },
	{ 0xa, 6, 0, 6 },
	{ 0xb, 7, 0, 6 },
	{ 0xc, 2, 0, 1 },
	{ 0xd, 6, 0, 1 },
	{ 0xe, 3, 0, 0xc },
	{ 0xf, 3, 0, 0xc },
	{ 0x10, 2, 0, 0 }
};


// Address: 0x0020D0D0
RoboyMenuItem g_roboyMenuRootItems[6] = {
	{ 0, 1, 1, { 0 } },
	{ 1, 2, 1, { 0 } },
	{ 2, 3, 0, { 0 } },
	{ 3, 4, 1, { 0 } },
	{ 4, 5, 0, { 0 } },
	{ 5, 6, 0, { 0 } }
};

// Address: 0x0020D130
DWORD g_roboyCounts[4] = {
	5, 5, 5, 5
};
