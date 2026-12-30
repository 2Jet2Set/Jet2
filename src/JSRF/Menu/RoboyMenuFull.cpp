/* CRoboyMenuFull: the full garage menu */

#include <string.h>
#include "RoboyMenuFull.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Files/Files.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp" // eSONG

// Custom music (host/music.cpp), listed after the game's songs or alone
extern "C" int HostCustomMusicMode(void);
extern "C" int HostCustomMusicCount(void);
extern "C" int HostNetState(void);   // host/online.cpp: 3 in the online world
static int s_gameSongs = 30;   // number of game songs (0x1E on) after Shuffle in the list, the rest are custom (0x100 on)

BOOL IsTitleSettingsShortcutActive();
BOOL ConsumeTitleSettingsOpenInput();

// Address: 0x00075A30
CRoboyMenuFull::CRoboyMenuFull(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CDrawBase(lpParent, ActID, ActFlag) {
	LightSettings light;
	int i;

	this->inputEnabled = TRUE;
	this->state = STATE_NEW;
	g_lpActMan->SetGlobal(eGLOBAL_ROBOYMENUCLOSED, 0);
	this->inGarage = g_lpActMan->GetGlobal(eGLOBAL_ROBOYINGARAGE);
	if (g_lpActMan->GetGlobal(eGLOBAL_ROBOYINGARAGE) == 0) {
		this->file = (RoboyMenuRecord *)FileGet(eFILETYPE_MAP, 0, eMAPDATA_TABLE, 6);
	} else {
		this->file = (RoboyMenuRecord *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_TABLE, 0);
	}
	this->pages = g_roboyMenuPages;
	memset(this->items, 0, sizeof(this->items));
	this->items[eROBOYPAGE_MAIN] = (RoboyMenuItem *)operator new(sizeof(g_roboyMenuRootItems));
	memcpy(this->items[eROBOYPAGE_MAIN], g_roboyMenuRootItems, sizeof(g_roboyMenuRootItems));
	// nothing is saved online, so disable Save. The settings open from the pause screen there.
	if (HostNetState() == 3) this->items[0][0].enabled = FALSE;
	this->items[eROBOYPAGE_TUTORIAL] = new RoboyMenuItem[13];
	this->FillTutorialItems();
	this->items[13] = (RoboyMenuItem *)operator new(6 * sizeof(RoboyMenuItem));
	this->FillOptionItems();
	// The music list has Shuffle, the game's 30 songs, then custom ones (Mixed), or only custom ones (Only). With Only and no
	// encoded songs it shows the game's, but picking any plays the radio, which is silent.
	int customMode = HostCustomMusicMode();
	s_gameSongs = customMode == 2 && HostCustomMusicCount() > 0 ? 0 : 30;
	this->songCount = 1 + s_gameSongs + (customMode != 0 ? HostCustomMusicCount() : 0);
	if (this->songCount > 400) this->songCount = 400;
	this->pages[eROBOYPAGE_MUSIC].count = this->songCount;
	this->items[eROBOYPAGE_MUSIC] = new RoboyMenuItem[this->songCount];
	this->FillMusicItems();
	this->items[eROBOYPAGE_TESTRUNS] = new RoboyMenuItem[4];
	this->items[eROBOYPAGE_JETGRAFFITI] = new RoboyMenuItem[13];
	this->items[eROBOYPAGE_JETTECH] = new RoboyMenuItem[13];
	this->items[eROBOYPAGE_JETDASH] = new RoboyMenuItem[6];
	this->items[eROBOYPAGE_JETFLAG] = new RoboyMenuItem[7];
	this->FillStageItems();
	this->page = g_lpActMan->GetGlobal(eGLOBAL_ROBOYPAGE);
	this->pages[this->page].selection = g_lpActMan->GetGlobal(eGLOBAL_ROBOYSELECTION);
	// don't start on Save when it is disabled
	if (this->page == 0) {
		for (i = 0; i < 6 && !this->items[0][this->pages[0].selection].enabled; i++) {
			this->pages[0].selection = (this->pages[0].selection + 1) % 6;
		}
	}
	for (i = 0; i < 10; i++) {
		this->timers[i].count = 0;
		this->timers[i].delay = 15;
	}
	this->timers[eREPEAT_STICKUP].count = -1;
	this->timers[eREPEAT_STICKDOWN].count = -1;
	for (i = 0; i < 11; i++) {
		this->children[i] = (eACTID)0;
	}
	this->SetPageChild(this->page, TRUE);
	g_lightStack.CopyDefaultPart(&light);
	light.lightDirection1.x = 0.0f;
	light.lightDirection1.y = 0.0f;
	light.lightDirection1.z = 1.0f;
	light.fogEnable = FALSE;
	light.lightColour = 0xFFFFFF;
	light.ambient = 0;
	g_lightStack.SetBasePart(&light);
	g_lightStack.SetPart(&light);
	g_lightStack.ApplyPartLights(FALSE);
	this->m_dwZSort = 0x14;
}

// Address: 0x00074D60
CRoboyMenuFull::~CRoboyMenuFull() {
	for (int i = 0; i < 17; i++) {
		if (this->items[i] != NULL) {
			delete[] this->items[i];
		}
	}
	g_lpActMan->SetGlobal(eGLOBAL_ROBOYMENUCLOSED, 1);
}

// Address: 0x00074DE0
void CRoboyMenuFull::Exec0Default() {
	if (this->state == 3 && IsTitleSettingsShortcutActive()) {
		if (!ConsumeTitleSettingsOpenInput()) this->PollController();
		return;
	}
	switch (this->state) {
	case STATE_NEW:
		if (IsFadeOver()) {
			g_lpActMan->setCoveredPauseNextFrame(TRUE);
			SetFadeEndColour(0, 1/12.f);
			StopAllSounds();
			this->state = STATE_RUNS;
		}
		break;
	case STATE_MESSAGE:
		if (IsFadeOver()) {
			g_lpActMan->setCoveredPauseNextFrame(TRUE);
			SetFadeEndColour(0, 1/12.f);
		}
		break;
	}
}

// Address: 0x00074E50
int CRoboyMenuFull::PageSelection(int page) {
	return this->pages[page].selection;
}

BOOL PauseSettingsOpen();       // Menu/PauseSettings.cpp
void PauseSettingsOverlay();
void PauseSettingsBackdrop();
inline void CRoboyMenuFull::DrawListCoveredPause(unsigned) {
	D3DRECT viewport = { 0, 0, 640, 480 };
	g_pMGameGLInterface->SetDepthBias(0);
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	g_lpActMan->DrawChildren();
	// the settings, opened from Save, Settings in the garage, hide the menu's page
	if (PauseSettingsOpen()) {
		PauseSettingsBackdrop();
		PauseSettingsOverlay();
	}
}

// Address: 0x00074E70
// The item's id, or -1 for a page without items
int CRoboyMenuFull::ItemId(int page, int item) {
	RoboyMenuItem * items = this->items[page];
	if (items != NULL) {
		return items[item].id;
	}
	return -1;
}

// Address: 0x00074EA0
// The item's value, or -1 for a page without items
int CRoboyMenuFull::ItemValue(int page, int item) {
	RoboyMenuItem * items = this->items[page];
	if (items != NULL) {
		return items[item].value;
	}
	return -1;
}

// Address: 0x00074ED0
// FALSE for a page without items
BOOL CRoboyMenuFull::IsItemEnabled(int page, int item) {
	RoboyMenuItem * items = this->items[page];
	if (items != NULL) {
		return items[item].enabled;
	}
	return FALSE;
}

// Address: 0x00074F00
void CRoboyMenuFull::SetState(DWORD state) {
	this->state = state;
}

// Address: 0x00074F10
// Creates or deletes the child object that draws a page
void CRoboyMenuFull::SetPageChild(int page, BOOL create) {
	CActBase * child;
	switch (page) {
	case eROBOYPAGE_MAIN:
		if (create) {
			if (this->children[CHILD_MAIN] == 0) {
				this->children[CHILD_MAIN] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MIN, eACTID_MENUCHILD_MAX);
				new CMainPage(this, this->children[CHILD_MAIN], eACTFLAG_SORTED2);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[CHILD_MAIN]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[CHILD_MAIN] = (eACTID)0;
		}
		break;
	case eROBOYPAGE_TESTRUNS:
		if (create) {
			if (this->children[CHILD_TESTRUNS] == 0) {
				this->children[CHILD_TESTRUNS] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MIN, eACTID_MENUCHILD_MAX);
				new CTestRunPage(this, this->children[CHILD_TESTRUNS], eACTFLAG_SORTED2);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[CHILD_TESTRUNS]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[CHILD_TESTRUNS] = (eACTID)0;
		}
		break;
	case eROBOYPAGE_SYSTEM:
		if (create) {
			if (this->children[CHILD_SYSTEM] == 0) {
				this->children[CHILD_SYSTEM] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MIN, eACTID_MENUCHILD_MAX);
				new CSystemPage(this, this->children[CHILD_SYSTEM], eACTFLAG_SORTED2);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[CHILD_SYSTEM]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[CHILD_SYSTEM] = (eACTID)0;
		}
		break;
	case eROBOYPAGE_TUTORIAL:
		if (create) {
			if (this->children[CHILD_TUTORIAL] == 0) {
				this->children[CHILD_TUTORIAL] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MIN, eACTID_MENUCHILD_MAX);
				new CTutorialPage(this, this->children[CHILD_TUTORIAL], eACTFLAG_SORTED2);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[CHILD_TUTORIAL]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[CHILD_TUTORIAL] = (eACTID)0;
		}
		break;
	case eROBOYPAGE_JETGRAFFITI:
	case eROBOYPAGE_JETTECH:
	case eROBOYPAGE_JETDASH:
	case eROBOYPAGE_JETFLAG:
		if (create) {
			if (this->children[CHILD_SCORES] == 0) {
				this->children[CHILD_SCORES] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MIN, eACTID_MENUCHILD_MAX);
				new CStageScores(this, this->children[CHILD_SCORES], eACTFLAG_SORTED2);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[CHILD_SCORES]);
			child->SetDeleteChild(child);
			this->children[CHILD_SCORES] = (eACTID)0;
		}
		break;
	case eROBOYPAGE_OPTIONS:
		if (create) {
			if (this->children[CHILD_OPTIONS] == 0) {
				this->children[CHILD_OPTIONS] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MIN, eACTID_MENUCHILD_MAX);
				new COptionsPage(this, this->children[CHILD_OPTIONS], eACTFLAG_SORTED2);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[CHILD_OPTIONS]);
			child->SetDeleteChild(child);
			this->children[CHILD_OPTIONS] = (eACTID)0;
		}
		break;
	case eROBOYPAGE_MUSIC:
		if (create) {
			if (this->children[CHILD_MUSIC] == 0) {
				this->children[CHILD_MUSIC] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MIN, eACTID_MENUCHILD_MAX);
				new CGarageMusicPage(this, this->children[CHILD_MUSIC], eACTFLAG_SORTED2);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[CHILD_MUSIC]);
			child->SetDeleteChild(child);
			this->children[CHILD_MUSIC] = (eACTID)0;
		}
		break;
	}
}

// Address: 0x00075490
// Fills page 3's 13 items: enabled by special flag 0x180 + n, value from flag 0x1A0 + n. Any enabled item enables
// page 0's item 2.
void CRoboyMenuFull::FillTutorialItems() {
	int i;
	if (this->items[eROBOYPAGE_TUTORIAL] != NULL) {
		for (i = 0; i < 13; i++) {
			this->items[eROBOYPAGE_TUTORIAL][i].id = i;
			this->items[eROBOYPAGE_TUTORIAL][i].page = 0;
			this->items[eROBOYPAGE_TUTORIAL][i].enabled = FALSE;
			this->items[eROBOYPAGE_TUTORIAL][i].value = -1;
		}
		for (i = 0; i < 13; i++) {
			if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, 0x1A0 + i - 0x20)) {
				this->items[eROBOYPAGE_MAIN][eROBOYITEM_TUTORIAL].enabled = TRUE;
				this->items[eROBOYPAGE_TUTORIAL][i].enabled = TRUE;
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, 0x1A0 + i)) {
					this->items[eROBOYPAGE_TUTORIAL][i].value = 1;
				} else {
					this->items[eROBOYPAGE_TUTORIAL][i].value = 0;
				}
			}
		}
	}
}

// Address: 0x00075560
// Fills page 13 (options) from the save data: rumble, volumes and music shuffle. Remembers the volumes to restore on
// cancel.
void CRoboyMenuFull::FillOptionItems() {
	float volMusic;
	float volSfx;
	this->pages[13].count = 6;
	if (this->items[eROBOYPAGE_OPTIONS] != NULL) {
		this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].id = 0;
		this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].page = 0;
		this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].enabled = TRUE;
		this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].value = 0;
		this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].id = 1;
		this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].page = 0;
		this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].enabled = TRUE;
		this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].value = 0;
		this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].id = 2;
		this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].page = 0;
		this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].enabled = TRUE;
		this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].value = 0;
		this->items[13][3].id = 3;
		this->items[13][3].page = 0;
		this->items[13][3].enabled = TRUE;
		this->items[13][3].value = g_SaveData.GetMusicShuffle();
		for (int i = 4; i < 6; i++) {
			this->items[13][i].id = i;
			this->items[13][i].page = 0;
			this->items[13][i].enabled = TRUE;
			this->items[13][i].value = 0;
		}
		this->items[eROBOYPAGE_OPTIONS][OPTION_RUMBLE].value = g_SaveData.GetRumbleEnabled();
		g_SaveData.GetVolumeSettings(&volMusic, &volSfx);
		this->items[eROBOYPAGE_OPTIONS][OPTION_MUSIC].fValue = volMusic;
		this->items[eROBOYPAGE_OPTIONS][OPTION_EFFECTS].fValue = volSfx;
		this->musicVolume = volMusic;
		this->effectVolume = volSfx;
	}
}

// Address: 0x00075640
// Fills page 5 (garage music) with count songs, values from 0x1E on, and enables page 0's item 4
void CRoboyMenuFull::FillMusicItems() {
	UINT i;
	if (this->items[eROBOYPAGE_MUSIC] != NULL) {
		for (i = 0; i < this->songCount; i++) {
			this->items[5][i].id = i - 1;
			this->items[eROBOYPAGE_MUSIC][i].page = 0;
			this->items[5][i].value = i == 0 ? GARAGE_RADIO : i <= (UINT)s_gameSongs ? i - 1 + 0x1E : 0x100 + (i - 1 - s_gameSongs);
			this->items[eROBOYPAGE_MUSIC][i].enabled = TRUE;
			if (this->items[eROBOYPAGE_MUSIC][i].enabled) {
				this->items[eROBOYPAGE_MAIN][eROBOYITEM_MUSIC].enabled = TRUE;
			}
		}
	}
}

// Fills a page with the records of its test run, count of them from first on. A stage with all souls held enables its
// item, the one of the page on page 6 and the test runs on the main page.
// A macro is one form of several: the four loops written out, with the page, its item and the count in locals that go
// on from loop to loop, give the same code. With numbers in their place the last loop reads in another order.
#define FILL_STAGE_PAGE(PAGE, first, count) \
	do { \
		int page = PAGE; \
		for (i = 0; i < count; i++) { \
			this->items[page][i].id = this->file[first + i].stageIndex; \
			this->items[page][i].page = this->file[first + i].page; \
			this->items[page][i].enabled = FALSE; \
			this->items[page][i].value = this->file[first + i].value; \
			if (complete[this->file[first + i].stageIndex] == TRUE) { \
				this->items[page][i].enabled = TRUE; \
				this->items[eROBOYPAGE_MAIN][eROBOYITEM_TESTRUNS].enabled = TRUE; \
				this->items[eROBOYPAGE_TESTRUNS][page - eROBOYPAGE_JETGRAFFITI].enabled = TRUE; \
			} \
		} \
	} while (0)

// Address: 0x000756E0
// Fills pages 6 and 8 to 11, only in chapter 9: a flag per stage for "all souls held", then a page for each of the
// file's four runs of records. Items of complete stages are enabled, with page 0's item 5 and their item on page 6.
void CRoboyMenuFull::FillStageItems() {
	BOOL complete[14];
	int i;
	if (this->items[eROBOYPAGE_TESTRUNS] != NULL && g_SaveData.GetReturnChapterNo() == eCHAPTER_AFTERENDING) {
		for (i = 0; i < 14; i++) {
			DWORD total = g_SaveData.GetTotalSoulsInStage(g_iStageIndexToId[i]);
			complete[i] = total == g_SaveData.GetHeldSoulsInStage(g_iStageIndexToId[i]);
		}
		this->items[eROBOYPAGE_TESTRUNS][0].id = 0;
		this->items[eROBOYPAGE_TESTRUNS][0].page = eROBOYPAGE_JETGRAFFITI;
		this->items[eROBOYPAGE_TESTRUNS][0].enabled = FALSE;
		this->items[eROBOYPAGE_TESTRUNS][0].value = -1;
		this->items[eROBOYPAGE_TESTRUNS][1].id = 1;
		this->items[eROBOYPAGE_TESTRUNS][1].page = eROBOYPAGE_JETTECH;
		this->items[eROBOYPAGE_TESTRUNS][1].enabled = FALSE;
		this->items[eROBOYPAGE_TESTRUNS][1].value = -1;
		this->items[eROBOYPAGE_TESTRUNS][2].id = 2;
		this->items[eROBOYPAGE_TESTRUNS][2].page = eROBOYPAGE_JETDASH;
		this->items[eROBOYPAGE_TESTRUNS][2].enabled = FALSE;
		this->items[eROBOYPAGE_TESTRUNS][2].value = -1;
		this->items[eROBOYPAGE_TESTRUNS][3].id = 3;
		this->items[eROBOYPAGE_TESTRUNS][3].page = eROBOYPAGE_JETFLAG;
		this->items[eROBOYPAGE_TESTRUNS][3].enabled = FALSE;
		this->items[eROBOYPAGE_TESTRUNS][3].value = -1;
		FILL_STAGE_PAGE(eROBOYPAGE_JETGRAFFITI, 0, 13);
		FILL_STAGE_PAGE(eROBOYPAGE_JETTECH, 13, 13);
		FILL_STAGE_PAGE(eROBOYPAGE_JETDASH, 26, 6);
		FILL_STAGE_PAGE(eROBOYPAGE_JETFLAG, 32, 7);
	}
}

inline void CRoboyMenuFull::Exec0UncoveredPause() {
	this->Exec0Default();
}

inline void CRoboyMenuFull::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

