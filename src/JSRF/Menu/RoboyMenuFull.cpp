/* CRoboyMenuFull: the full garage menu */

#include <string.h>
#include "RoboyMenuFull.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Files/Files.hpp"
#include "../Sound/TrtSoundXbox.hpp"

// Custom music (host/music.cpp), listed after the game's songs or alone
extern "C" int HostCustomMusicMode(void);
extern "C" int HostCustomMusicCount(void);
extern "C" int HostNetState(void);   // host/online.cpp: 3 in the online world
static int s_gameSongs = 30;   // number of game songs (0x1E on) at the start of the list, the rest are custom (0x100 on)

BOOL IsTitleSettingsShortcutActive();
BOOL ConsumeTitleSettingsOpenInput();

// Address: 0x00075A30
CRoboyMenuFull::CRoboyMenuFull(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CDrawBase(lpParent, ActID, ActFlag) {
	LightSettings light;
	int i;

	this->inputEnabled = TRUE;
	this->state = 0;
	g_lpActMan->SetGlobal((eGLOBAL)0x1A2, 0);
	this->inGarage = g_lpActMan->GetGlobal((eGLOBAL)0x1A9);
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1A9) == 0) {
		this->file = (RoboyMenuRecord *)FileGet(eFILETYPE_MAP, 0, 3, 6);
	} else {
		this->file = (RoboyMenuRecord *)FileGet(eFILETYPE_GARAGE, 0, 4, 0);
	}
	this->pages = g_roboyMenuPages;
	memset(this->items, 0, sizeof(this->items));
	this->items[0] = (RoboyMenuItem *)operator new(sizeof(g_roboyMenuRootItems));
	memcpy(this->items[0], g_roboyMenuRootItems, sizeof(g_roboyMenuRootItems));
	// nothing is saved online, so disable Save. The settings open from the pause screen there.
	if (HostNetState() == 3) this->items[0][0].enabled = FALSE;
	this->items[3] = (RoboyMenuItem *)operator new(13 * sizeof(RoboyMenuItem));
	this->FillFlagItems();
	this->items[13] = (RoboyMenuItem *)operator new(6 * sizeof(RoboyMenuItem));
	this->FillOptionItems();
	// The music list has the game's 30 songs, then custom ones (Mixed), or only custom ones (Only). With Only and no
	// encoded songs it shows the game's, but picking any plays the radio, which is silent.
	int customMode = HostCustomMusicMode();
	s_gameSongs = customMode == 2 && HostCustomMusicCount() > 0 ? 0 : 30;
	this->count = s_gameSongs + (customMode != 0 ? HostCustomMusicCount() : 0);
	if (this->count > 400) this->count = 400;
	this->pages[5].count = this->count;
	this->items[5] = (RoboyMenuItem *)operator new(this->count * sizeof(RoboyMenuItem));
	this->FillMusicItems();
	this->items[6] = (RoboyMenuItem *)operator new(4 * sizeof(RoboyMenuItem));
	this->items[8] = (RoboyMenuItem *)operator new(13 * sizeof(RoboyMenuItem));
	this->items[9] = (RoboyMenuItem *)operator new(13 * sizeof(RoboyMenuItem));
	this->items[10] = (RoboyMenuItem *)operator new(6 * sizeof(RoboyMenuItem));
	this->items[11] = (RoboyMenuItem *)operator new(7 * sizeof(RoboyMenuItem));
	this->FillStageItems();
	this->page = g_lpActMan->GetGlobal((eGLOBAL)0x1A3);
	this->pages[this->page].selection = g_lpActMan->GetGlobal((eGLOBAL)0x1A4);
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
	this->timers[4].count = -1;
	this->timers[5].count = -1;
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
			operator delete(this->items[i]);
		}
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1A2, 1);
}

// Address: 0x00074DE0
void CRoboyMenuFull::Exec0Default() {
	if (this->state == 3 && IsTitleSettingsShortcutActive()) {
		if (!ConsumeTitleSettingsOpenInput()) this->PollController();
		return;
	}
	switch (this->state) {
	case 0:
		if (getSomeUnknownAllocated_0x6Field()) {
			g_lpActMan->setCoveredPauseNextFrame(TRUE);
			SetFadeEndColour(0, 1/12.f);
			StopAllSounds();
			this->state = 3;
		}
		break;
	case 5:
		if (getSomeUnknownAllocated_0x6Field()) {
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
	case 0:
		if (create) {
			if (this->children[0] == 0) {
				this->children[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
				new CMainPage(this, this->children[0], (eACTFLAG)0x100);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[0]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[0] = (eACTID)0;
		}
		break;
	case 6:
		if (create) {
			if (this->children[1] == 0) {
				this->children[1] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
				new CStageListPage(this, this->children[1], (eACTFLAG)0x100);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[1]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[1] = (eACTID)0;
		}
		break;
	case 1:
		if (create) {
			if (this->children[3] == 0) {
				this->children[3] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
				new CSaveSettingsPage_MAYBE(this, this->children[3], (eACTFLAG)0x100);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[3]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[3] = (eACTID)0;
		}
		break;
	case 3:
		if (create) {
			if (this->children[4] == 0) {
				this->children[4] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
				new CTutorialPage(this, this->children[4], (eACTFLAG)0x100);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[4]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
			this->children[4] = (eACTID)0;
		}
		break;
	case 8:
	case 9:
	case 10:
	case 11:
		if (create) {
			if (this->children[2] == 0) {
				this->children[2] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
				new CStageScores(this, this->children[2], (eACTFLAG)0x100);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[2]);
			child->SetDeleteChild(child);
			this->children[2] = (eACTID)0;
		}
		break;
	case 13:
		if (create) {
			if (this->children[8] == 0) {
				this->children[8] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
				new COptionsPage(this, this->children[8], (eACTFLAG)0x100);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[8]);
			child->SetDeleteChild(child);
			this->children[8] = (eACTID)0;
		}
		break;
	case 5:
		if (create) {
			if (this->children[9] == 0) {
				this->children[9] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MENUCHILD_MAYBE_MIN, eACTID_MENUCHILD_MAYBE_MAX);
				new CGarageMusicPage(this, this->children[9], (eACTFLAG)0x100);
			}
		} else {
			child = g_lpActMan->GetAction(this->children[9]);
			child->SetDeleteChild(child);
			this->children[9] = (eACTID)0;
		}
		break;
	}
}

// Address: 0x00075490
// Fills page 3's 13 items: enabled by special flag 0x180 + n, value from flag 0x1A0 + n. Any enabled item enables
// page 0's item 2.
void CRoboyMenuFull::FillFlagItems() {
	int i;
	if (this->items[3] != NULL) {
		for (i = 0; i < 13; i++) {
			this->items[3][i].id = i;
			this->items[3][i].page = 0;
			this->items[3][i].enabled = FALSE;
			this->items[3][i].value = -1;
		}
		for (i = 0; i < 13; i++) {
			if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, 0x1A0 + i - 0x20)) {
				this->items[0][2].enabled = TRUE;
				this->items[3][i].enabled = TRUE;
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, 0x1A0 + i)) {
					this->items[3][i].value = 1;
				} else {
					this->items[3][i].value = 0;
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
	if (this->items[13] != NULL) {
		this->items[13][0].id = 0;
		this->items[13][0].page = 0;
		this->items[13][0].enabled = TRUE;
		this->items[13][0].value = 0;
		this->items[13][1].id = 1;
		this->items[13][1].page = 0;
		this->items[13][1].enabled = TRUE;
		this->items[13][1].value = 0;
		this->items[13][2].id = 2;
		this->items[13][2].page = 0;
		this->items[13][2].enabled = TRUE;
		this->items[13][2].value = 0;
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
		this->items[13][0].value = g_SaveData.GetRumbleEnabled();
		g_SaveData.GetVolumeSettings(&volMusic, &volSfx);
		this->items[13][1].fValue = volMusic;
		this->items[13][2].fValue = volSfx;
		this->musicVolume = volMusic;
		this->effectVolume = volSfx;
	}
}

// Address: 0x00075640
// Fills page 5 (garage music) with count songs, values from 0x1E on, and enables page 0's item 4
void CRoboyMenuFull::FillMusicItems() {
	UINT i;
	if (this->items[5] != NULL) {
		for (i = 0; i < this->count; i++) {
			this->items[5][i].id = i;
			this->items[5][i].page = 0;
			this->items[5][i].enabled = TRUE;
			this->items[5][i].value = 0;
			this->items[5][i].value = i < (UINT)s_gameSongs ? i + 0x1E : 0x100 + (i - s_gameSongs);
			this->items[5][i].enabled = TRUE;
			if (this->items[5][i].enabled) {
				this->items[0][4].enabled = TRUE;
			}
		}
	}
}

// Address: 0x000756E0
// Fills pages 6 and 8 to 11, only in chapter 9: a flag per stage for "all souls held", then a page for each of the
// file's four runs of records. Items of complete stages are enabled, with page 0's item 5 and their item on page 6.
void CRoboyMenuFull::FillStageItems() {
	BOOL complete[14];
	int i;
	CRoboyMenuFull * self = this;
	if (self->items[6] != NULL && g_SaveData.GetReturnChapterNo() == 9) {
		for (i = 0; i < 14; i++) {
			DWORD total = g_SaveData.GetTotalSoulsInStage(g_iStageIndexToId[i]);
			complete[i] = total == g_SaveData.GetHeldSoulsInStage(g_iStageIndexToId[i]);
		}
		self->items[6][0].id = 0;
		self->items[6][0].page = 8;
		self->items[6][0].enabled = FALSE;
		self->items[6][0].value = -1;
		self->items[6][1].id = 1;
		self->items[6][1].page = 9;
		self->items[6][1].enabled = FALSE;
		self->items[6][1].value = -1;
		self->items[6][2].id = 2;
		self->items[6][2].page = 10;
		self->items[6][2].enabled = FALSE;
		self->items[6][2].value = -1;
		self->items[6][3].id = 3;
		self->items[6][3].page = 11;
		self->items[6][3].enabled = FALSE;
		self->items[6][3].value = -1;
		for (i = 0; i < 13; i++) {
			self->items[8][i].id = this->file[i].stageIndex;
			self->items[8][i].page = this->file[i].page;
			self->items[8][i].enabled = FALSE;
			self->items[8][i].value = this->file[i].value;
			if (complete[this->file[i].stageIndex] == TRUE) {
				self->items[8][i].enabled = TRUE;
				self->items[0][5].enabled = TRUE;
				self->items[6][0].enabled = TRUE;
			}
		}
		for (i = 0; i < 13; i++) {
			self->items[9][i].id = this->file[i + 13].stageIndex;
			self->items[9][i].page = this->file[i + 13].page;
			self->items[9][i].enabled = FALSE;
			self->items[9][i].value = this->file[i + 13].value;
			if (complete[this->file[i + 13].stageIndex] == TRUE) {
				self->items[9][i].enabled = TRUE;
				self->items[0][5].enabled = TRUE;
				self->items[6][1].enabled = TRUE;
			}
		}
		for (i = 0; i < 6; i++) {
			self->items[10][i].id = this->file[26 + i].stageIndex;
			self->items[10][i].page = this->file[26 + i].page;
			self->items[10][i].enabled = FALSE;
			self->items[10][i].value = this->file[26 + i].value;
			if (complete[this->file[26 + i].stageIndex] == TRUE) {
				self->items[10][i].enabled = TRUE;
				self->items[0][5].enabled = TRUE;
				self->items[6][2].enabled = TRUE;
			}
		}
		for (i = 0; i < 7; i++) {
			self->items[11][i].id = this->file[i + 32].stageIndex;
			self->items[11][i].page = this->file[i + 32].page;
			self->items[11][i].enabled = FALSE;
			self->items[11][i].value = this->file[i + 32].value;
			if (complete[this->file[i + 32].stageIndex] == TRUE) {
				self->items[11][i].enabled = TRUE;
				self->items[0][5].enabled = TRUE;
				self->items[6][3].enabled = TRUE;
			}
		}
	}
}

inline void CRoboyMenuFull::Exec0UncoveredPause() {
	this->Exec0Default();
}

inline void CRoboyMenuFull::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

