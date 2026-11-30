/* JSRF Decompilation: JSRF/PauseScreen.cpp
Object 0x000776F0-0x00079B4F (provisional name): CPauseScreen, its
helpers and input handlers, its creator SpawnMenuFromFlags and two globals
(SetMenuFlag, CreateUncoveredPause).

Object edges. tools/objects.py proposed 0x00074E50-0x0007820D and
0x00078210-0x0007BC04 (U039/U040). The code says otherwise:
  - 0x000776F0 and 0x000789F0 are slots 1 and 7 of the vtable 0x001CCD18;
    0x000777A0-0x00078210 read and write CPauseScreen fields and are
    called by its constructor 0x00078520, and 0x00078CC0-0x00079740 are its
    input handlers (called from 0x000789F0 through 0x00079740). So the class
    starts at 0x000776F0, after CRoboyMenuFull's last function
    resetHighScores (0x00077400).
  - The EH blocks of ~CPauseScreen (0x000780F0, funcinfo 0x1E6670) and
    ~CUncoveredPauseMenu (0x00079B50, 0x1E6754) have equal content, so an
    edge lies between them; 0x00079B50 shares its block with the
    CUncoveredPauseMenu constructor 0x0007A8B0, so the edge is at 0x00079B50.
  - 0x00077730 (slot 9 of both 0x001CCD18 and CRoboyMenuFull's vtable) sits
    between this class's Exec0Default and its helpers: it is this class's
    DrawListCoveredPause, and CRoboyMenuFull's identical inline copy was
    folded into it.
*/

#include <string.h>
#include "PauseScreen.hpp"
#include "CFadeManager.hpp"
#include "PadHost.hpp"

// Address: 0x00078520
// Status: matching
// GetHeldSoulsInStage reads the mission's stage id without the NULL check
// made above (as in the original).
CPauseScreen::CPauseScreen(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode, DWORD missionId) : CDrawBase(lpParent, ActID, ActFlag) {
	LightSettings light;
	MissionStats out;
	PauseMissionView * mission;
	PauseManagerView * child1163;
	int i;
	UINT n;

	PauseThirdADXTrack(1);
	this->state = 0;
	this->closed = 0;
	this->choice = 0;
	g_lpActMan->SetGlobal((eGLOBAL)0x1A1, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x1AE, 0);
	g_lpActMan->SetGlobal(eGLOBAL_EXITMISSION_MAYBE, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x19C, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x19D, 0);
	this->mode = mode;
	this->missionId = missionId;
	this->page = 0;
	this->pages = NULL;
	for (i = 0; i < 7; i++) {
		this->items[i] = NULL;
	}
	this->toggle = 0;
	this->pauseOptions = NULL;
	this->player1Char = someCharIdMapping[g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1)];
	FillPauseSummary(&out);
	this->pauseOptions = out.pauseOptions;
	for (i = 0; i < 10; i++) {
		this->timers[i].count = 0;
		this->timers[i].delay = 15;
	}
	this->timers[4].count = -1;
	this->timers[5].count = -1;
	this->returnMissionId_MAYBE = missionId;
	mission = (PauseMissionView *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL) {
		this->stageId = mission->stageId;
		this->file = mission->stageIdWords[1];
		this->variant = mission->stageId & 0xFFFF;
	} else {
		this->stageId = 0;
		this->file = 0;
		this->variant = 0;
	}
	for (i = 0; i < 6; i++) {
		this->children[i] = (eACTID)0;
	}
	this->flags = 0;
	this->playerCount = 0;
	for (n = eACTID_PLAYER_MIN; n <= eACTID_PLAYER_MAX; n++) {
		PausePlayerView * player = (PausePlayerView *)g_lpActMan->GetAction((eACTID)n);
		if (player != NULL) {
			if (n == eACTID_PLAYER_MIN) {
				this->players[this->playerCount].charId = player->charId;
			} else {
				this->players[this->playerCount].charId = -1;
			}
			this->players[this->playerCount].position = player->position;
			this->players[this->playerCount].angle = player->angle;
			this->playerCount++;
		}
	}
	child1163 = (PauseManagerView *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	this->mapObjectCnt = child1163->mapObjectCnt;
	if (this->mapObjectCnt != 0) {
		this->mapObjects = (MapObject *)operator new(this->mapObjectCnt * 0x10);
		memcpy(this->mapObjects, child1163->mapObjectData, this->mapObjectCnt * 0x10);
	} else {
		this->mapObjects = NULL;
	}
	this->soulCount = g_SaveData.GetSoulCount();
	this->heldSouls = g_SaveData.GetHeldSoulsInStage(mission->stageId);
	this->finishedTags = out.finishedTags;
	this->totalTags = out.totalTags;
	if (out.totalTags > 0) {
		this->tagPercent = rint((float)out.finishedTags / (float)out.totalTags * 100.0f);
	} else {
		this->tagPercent = 0;
	}
	this->hasToggle = FALSE;
	for (n = 0; n < 23; n++) {
		if (n == 14 || (n > 15 && n <= 21) || !g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[n].presentFlag)) {
			this->specialEnabled[n] = FALSE;
		} else {
			this->specialEnabled[n] = TRUE;
			this->hasToggle = TRUE;
		}
	}
	this->pages = (RoboyMenuPage *)operator new(7 * sizeof(RoboyMenuPage));
	memcpy(this->pages, g_pauseMenuPages, 7 * sizeof(RoboyMenuPage));
	this->FillPage0Items();
	switch (this->mode) {
	case 1:
		this->FillCharacterItems();
	case 0:
		this->FillStageItems();
		break;
	}
	this->SetPageChildren(this->page, TRUE);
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
	g_lpActMan->SetFallbackBgColor(0x469696, TRUE);
	PauseAllSounds(1);
}

// Address: 0x000776F0
// Status: matching
// Fades in once (state 0 to 1).
void CPauseScreen::Exec0Default() {
	if (this->state == 0 && getSomeUnknownAllocated_0x6Field()) {
		g_lpActMan->setCoveredPauseNextFrame(TRUE);
		SetFadeEndColour(0, 1/12.f);
		this->state = 1;
	}
}

// Address: 0x00077730
// Status: matching
// Listed as CRoboyMenuFull::DrawListCoveredPause; CRoboyMenuFull's identical
// inline copy is folded into this body (both vtables point here).
void CPauseScreen::DrawListCoveredPause(unsigned) {
	D3DRECT viewport = { 0, 0, 640, 480 };
	g_pMGameGLInterface->SetDepthBias(0);
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	g_lpActMan->DrawChildren();
}

// Address: 0x000777A0
// Status: matching
// Items of page 0 by mode: four items (two of them disabled in mode 0), or
// two in mode 2 (the second disabled for kinds 2 and 8 of the pause options).
void CPauseScreen::FillPage0Items() {
	switch (this->mode) {
	case 0:
		this->pages[0].count = 4;
		this->items[0] = (PauseItem *)operator new(4 * sizeof(PauseItem));
		memcpy(this->items[0], g_pausePage0Items, 4 * sizeof(PauseItem));
		this->items[0][0].enabled = FALSE;
		this->items[0][1].enabled = FALSE;
		this->pages[this->page].selection = 3;
		break;
	case 1:
		this->pages[0].count = 4;
		this->items[0] = (PauseItem *)operator new(4 * sizeof(PauseItem));
		memcpy(this->items[0], g_pausePage0Items, 4 * sizeof(PauseItem));
		this->pages[this->page].selection = 3;
		break;
	case 2:
		this->pages[0].count = 2;
		this->items[0] = (PauseItem *)operator new(2 * sizeof(PauseItem));
		memcpy(this->items[0], g_pausePage0LastItems, 2 * sizeof(PauseItem));
		switch (this->pauseOptions->showPauseIntro) {
		case 2:
		case 8:
			this->items[0][1].enabled = FALSE;
			break;
		}
		this->pages[this->page].selection = 0;
		break;
	}
}

// Address: 0x000778D0
// Status: matching
// Items of page 3 (23), from the records at 0x0021C270: entries 11 and 14-22
// stay disabled; the others are enabled by their flag, and the value
// collects six more flags as bits 25-31. Disables item 2 of page 0 when none
// is enabled.
void CPauseScreen::FillStageItems() {
	BOOL any = FALSE;
	int i;
	this->items[3] = (PauseItem *)operator new(23 * sizeof(PauseItem));
	memset(this->items[3], 0, 23 * sizeof(PauseItem));
	for (i = 0; i < 23; i++) {
		this->items[3][i].id = i;
		if (i == 11 || (i > 13 && i <= 22)) {
			this->items[3][i].enabled = FALSE;
		} else if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].enableFlag)) {
			this->items[3][i].enabled = TRUE;
			any = TRUE;
			this->items[3][i].value = 0;
			if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].bit25Flag)) {
				this->items[3][i].value |= 0x2000000;
			}
			if (g_specialFlagRecords[i].bit31Flag != -1 && g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].bit31Flag)) {
				this->items[3][i].value |= 0x80000000;
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].bit30Flag)) {
					this->items[3][i].value |= 0x40000000;
				}
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].bit30Flag + 1)) {
					this->items[3][i].value |= 0x20000000;
				}
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].bit30Flag + 2)) {
					this->items[3][i].value |= 0x10000000;
				}
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].bit30Flag + 3)) {
					this->items[3][i].value |= 0x8000000;
				}
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, g_specialFlagRecords[i].bit30Flag + 4)) {
					this->items[3][i].value |= 0x4000000;
				}
			}
		}
	}
	if (!any) {
		this->items[0][2].enabled = FALSE;
	}
}

// Address: 0x00077AE0
// Status: matching
// Items of page 1 (the 24 characters): unlocked characters are enabled,
// except player 1's own character, which is marked in its value instead.
// Disables item 0 of page 0 when none is enabled.
void CPauseScreen::FillCharacterItems() {
	BOOL any = FALSE;
	int i;
	this->items[1] = (PauseItem *)operator new(sizeof(g_menuItemTemplate));
	memcpy(this->items[1], g_menuItemTemplate, sizeof(g_menuItemTemplate));
	for (i = 0; i < 24; i++) {
		if (g_SaveData.IsCharacterUnlocked(someCharIdArray[this->items[1][i].id])) {
			if (this->items[1][i].id != this->player1Char) {
				this->items[1][i].enabled = TRUE;
				any = TRUE;
			} else {
				this->items[1][i].value = TRUE;
			}
		}
	}
	if (!any) {
		this->items[0][0].enabled = any;
	}
}

// Address: 0x00077B70
// Status: matching
int CPauseScreen::GetPageSelection(int page) {
	return this->pages[page].selection;
}

// Address: 0x00077B90
// Status: matching
// kind 0: enabled flag of the page 0 item with the id key; kind 1: enabled
// flag of character item key.
BOOL CPauseScreen::IsItemEnabled(int kind, int key) {
	int i;
	switch (kind) {
	case 0:
		for (i = 0; i < this->pages[0].count; i++) {
			if (this->items[0][i].id == key) {
				return this->items[0][i].enabled;
			}
		}
		break;
	case 1:
		return this->items[1][key].enabled;
	}
	return FALSE;
}

// Address: 0x00077BF0
// Status: matching
int CPauseScreen::GetItemId(int page, int item) {
	return this->items[page][item].id;
}

// Address: 0x00077C10
// Status: matching
DWORD CPauseScreen::GetItemValue(int page, int item) {
	return this->items[page][item].value;
}

// Address: 0x00077C30
// Status: matching
// Creates (create TRUE) or deletes child 1 (kind 0) or child 2 (kind 1),
// children of the mission object.
void CPauseScreen::SetToggleChild(int kind, BOOL create) {
	CActBase * child;
	if (create) {
		switch (kind) {
		case 0:
			if (this->children[1] == 0) {
				this->children[1] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				new CPauseMap(g_lpActMan->GetAction(eACTID_MISSION), this->children[1], (eACTFLAG)0x10003);
			}
			break;
		case 1:
			if (this->children[2] == 0) {
				this->children[2] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				new CPinPanel(g_lpActMan->GetAction(eACTID_MISSION), this->children[2], (eACTFLAG)0x10003);
			}
			break;
		}
	} else {
		switch (kind) {
		case 0:
			if (this->children[1] != 0) {
				if (g_lpActMan->GetAction(this->children[1]) != NULL) {
					child = g_lpActMan->GetAction(this->children[1]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[1] = (eACTID)0;
			}
			break;
		case 1:
			if (this->children[2] != 0) {
				if (g_lpActMan->GetAction(this->children[2]) != NULL) {
					child = g_lpActMan->GetAction(this->children[2]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[2] = (eACTID)0;
			}
			break;
		}
	}
}

// Address: 0x00077E40
// Status: matching
// Replaces (create TRUE) or deletes child 4.
void CPauseScreen::SetStageChild(int page, DWORD stageFlags, BOOL create) {
	CActBase * child;
	if (create) {
		if (this->children[4] != 0) {
			if (g_lpActMan->GetAction(this->children[4]) != NULL) {
				child = g_lpActMan->GetAction(this->children[4]);
				if (child != NULL) {
					child->SetDelete(child);
					child->SetDeleteChild(child->m_lpChild);
				}
			}
		}
		this->children[4] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
		new CPausePage(this, this->children[4], (eACTFLAG)0x10003, page, stageFlags);
	} else {
		if (g_lpActMan->GetAction(this->children[4]) != NULL) {
			child = g_lpActMan->GetAction(this->children[4]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
		}
		this->children[4] = (eACTID)0;
	}
}

// Address: 0x00077F70
// Status: matching
// Sets or clears one bit of global 0x1B3: kind 0 bit 31, 1 bit 0, 2 bit 30,
// 3 bit 29.
void SetMenuFlag(int kind, BOOL set) {
	DWORD flags = g_lpActMan->GetGlobal((eGLOBAL)0x1B3);
	switch (kind) {
	case 0:
		if (set) {
			flags |= 0x80000000;
		} else {
			flags &= ~0x80000000;
		}
		break;
	case 1:
		if (set) {
			flags |= 1;
		} else {
			flags &= ~1;
		}
		break;
	case 2:
		if (set) {
			flags |= 0x40000000;
		} else {
			flags &= ~0x40000000;
		}
		break;
	case 3:
		if (set) {
			flags |= 0x20000000;
		} else {
			flags &= ~0x20000000;
		}
		break;
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1B3, flags);
}

// Address: 0x00078080
// Status: matching
void CreateUncoveredPause(CActBase * lpParent) {
	new CUncoveredPauseMenu(lpParent, (eACTID)0x1167, (eACTFLAG)0x10003, 1);
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
}

// Address: 0x000780F0
// Status: matching
CPauseScreen::~CPauseScreen() {
	int i;
	if (this->mode == 1) {
		g_lpActMan->SetGlobal((eGLOBAL)0x1B3, g_lpActMan->GetGlobal((eGLOBAL)0x1B3) & ~1);
	}
	g_lpActMan->setCoveredPauseNextFrame(FALSE);
	g_lpActMan->SetGlobal((eGLOBAL)0x1A1, 1);
	g_lpActMan->SetFallbackBgColor(0x72B1, FALSE);
	PauseAllSounds(0);
	PauseThirdADXTrack(0);
	if (this->mapObjects != NULL) {
		operator delete(this->mapObjects);
		this->mapObjects = NULL;
	}
	if (this->pages != NULL) {
		operator delete(this->pages);
		this->pages = NULL;
	}
	for (i = 0; i < 7; i++) {
		if (this->items[i] != NULL) {
			operator delete(this->items[i]);
			this->items[i] = NULL;
		}
	}
}

// Address: 0x000789F0
// Status: matching
void CPauseScreen::Exec0CoveredPause() {
	switch (this->state) {
	case 0:
		this->state = 1;
	case 1:
		this->state = 3;
	case 3:
		switch (this->page) {
		case 2:
			if (g_lpActMan->GetAction(eACTID_SAVEMENU) == NULL) {
				this->page = 0;
				this->SetPageChildren(0, TRUE);
			}
			break;
		default:
			if (!g_inputs[g_activeController_MAYBE].connected) {
				showReconnectNAndStartMessage1(g_activeController_MAYBE);
				this->state = 5;
				return;
			}
			this->ReadInput();
			return;
		}
		break;
	case 5:
		if (IsMessageBoxAbsent()) {
			this->state = 3;
		}
		break;
	case 6:
		if (this->closed) {
			if (!this->choice) {
				g_lpActMan->SetGlobal(eGLOBAL_EXITMISSION_MAYBE, 1);
				this->state = 7;
			} else {
				this->page = 0;
				this->state = 3;
			}
		}
		break;
	case 7:
		if (getSomeUnknownAllocated_0x6Field()) {
			SetFadeEndColour(0, 1/12.f);
			this->flags |= 0x40000000;
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	}
}

// Address: 0x00078210
// Status: matching
// Creates or deletes the children of a page: kind 0 the toggle child
// (SetToggleChild), child 0 (by mode) and child 3; kind 1 child 5.
void CPauseScreen::SetPageChildren(int kind, BOOL create) {
	CActBase * child;
	switch (kind) {
	case 0:
		if (create) {
			this->SetToggleChild(this->toggle, TRUE);
			if (this->children[0] == 0) {
				this->children[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				if (this->mode != 2) {
					new CSoulCounters(this, this->children[0], (eACTFLAG)0x100);
				} else {
					new CStageCounters(this, this->children[0], (eACTFLAG)0x100);
				}
			}
			if (this->children[3] == 0 && this->pauseOptions != NULL && this->pauseOptions->pauseMarquee != NULL) {
				this->children[3] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				new CScrollingText(this, this->children[3], (eACTFLAG)0x100, 5.0f, 50.0f, 2.0f, this->pauseOptions->pauseMarquee);
			}
		} else {
			this->SetToggleChild(this->toggle, FALSE);
			if (this->children[0] != 0) {
				if (g_lpActMan->GetAction(this->children[0]) != NULL) {
					child = g_lpActMan->GetAction(this->children[0]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[0] = (eACTID)0;
			}
			if (this->children[3] != 0) {
				if (g_lpActMan->GetAction(this->children[3]) != NULL) {
					child = g_lpActMan->GetAction(this->children[3]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[3] = (eACTID)0;
			}
		}
		break;
	case 1:
		if (create) {
			if (this->children[5] == 0) {
				this->children[5] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
				new CCharacterPortraits(this, this->children[5], (eACTFLAG)0x100);
			}
		} else {
			if (this->children[5] != 0) {
				if (g_lpActMan->GetAction(this->children[5]) != NULL) {
					child = g_lpActMan->GetAction(this->children[5]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[5] = (eACTID)0;
			}
		}
		break;
	}
}

// Address: 0x000789D0
// Status: matching
// CPauseScreen::`scalar_deleting_destructor', generated here with the
// vtable by the constructor.

// Address: 0x0020D140
RoboyMenuPage g_pauseMenuPages[6] = {
	{ 0, 4, 0, -1 },
	{ 1, 0x18, 0, -1 },
	{ 2, 0, 0, -1 },
	{ 3, 0x17, 0, -1 },
	{ 4, 0, 0, -1 },
	{ 5, 0, 0, -1 }
};

// Address: 0x0020D1A0
PauseItem g_pausePage0Items[5] = {
	{ 0, 1, 1, 0, { 0, 0, 0, 0 } },
	{ 1, 2, 1, 0, { 0, 0, 0, 0 } },
	{ 2, 3, 1, 0, { 0, 0, 0, 0 } },
	{ 3, 4, 1, 0, { 0, 0, 0, 0 } },
	{ 4, 5, 1, 0, { 0, 0, 0, 0 } }
};

extern ePLAYERCHARID someCharIdArray[24];

extern PauseItem g_menuItemTemplate[24];
