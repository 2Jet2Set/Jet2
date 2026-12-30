/* CPauseScreen: the pause screen, its input handlers and the functions that create it */

#include <string.h>
#include "PauseScreen.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Input/PadHost.hpp"
#include "../Player/CPlayer.hpp"
#include "../Mission/CMission.hpp"
#include "../Mission/CMissionOverlay.hpp"
#include "../SharedTables.hpp"

// The settings, drawn over the pause screen (PauseSettings.cpp)
void PauseSettingsReset();
BOOL PauseSettingsOpen();
BOOL NetGhostIs(const CPlayer * player);   // Player/NetGhost.cpp: whether it is another online player
void PauseSettingsOverlay();
// Return to Title, on X (PauseSettings.cpp, Input/PauseScreenInput.cpp)
BOOL PauseTitleOffered();
void DrawTitleHint();
// Quit to Desktop, on Back
BOOL QuitOffered();
void DrawQuitHint(BOOL overTitle);
extern "C" void HostQuit(void);   // host/sdlwindow.cpp

// Address: 0x00078520
// GetHeldSoulsInStage doesn't check the mission for NULL, unlike the code above (as in the original)
CPauseScreen::CPauseScreen(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int mode, DWORD missionId) : CDrawBase(lpParent, ActID, ActFlag) {
	LightSettings light;
	MissionStats out;
	CMission * mission;
	CMissionOverlay * child1163;
	int i;
	UINT n;

	PauseVoiceLine(1);
	PauseSettingsReset();
	this->state = STATE_NEW;
	this->closed = 0;
	this->choice = CChoiceBox::CHOICE_YES;
	g_lpActMan->SetGlobal(eGLOBAL_PAUSEMENUCLOSED, 0);
	g_lpActMan->SetGlobal(eGLOBAL_CHANGECHARACTER, 0);
	g_lpActMan->SetGlobal(eGLOBAL_RESTARTMISSION, 0);
	g_lpActMan->SetGlobal(eGLOBAL_RETURNTOVERSUSMENU, 0);
	g_lpActMan->SetGlobal(eGLOBAL_RETURNTOTITLE, 0);
	this->mode = mode;
	this->missionId = missionId;
	this->page = ePAUSEPAGE_MAIN;
	this->pages = NULL;
	for (i = 0; i < 7; i++) {
		this->items[i] = NULL;
	}
	this->shownMap = MAP_STAGE;
	this->pauseOptions = NULL;
	// -1 is no character, as after loading a save. The Xbox then read the word before the array, on x64 the DWORD
	// index would be 4 GB past it.
	UINT charId = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
	this->player1Portrait = charId < 24 ? g_charPortraitIds[charId] : (ePLAYERCHARID)0x29;
	FillPauseSummary(&out);
	this->pauseOptions = out.pauseOptions;
	for (i = 0; i < 10; i++) {
		this->timers[i].count = 0;
		this->timers[i].delay = 15;
	}
	this->timers[eREPEAT_STICKUP].count = -1;
	this->timers[eREPEAT_STICKDOWN].count = -1;
	this->missionIdCopy = missionId;
	mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL) {
		this->stageId = mission->stageId;
		this->file = (mission->stageId >> 16);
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
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction((eACTID)n);
		// skip other online players, the map shows their live positions (PauseMapItems.cpp)
		if (player != NULL && !NetGhostIs(player)) {
			if (n == eACTID_PLAYER_MIN) {
				this->players[this->playerCount].charId = player->charID;
			} else {
				this->players[this->playerCount].charId = -1;
			}
			this->players[this->playerCount].position = player->position;
			this->players[this->playerCount].angle = player->angles[1];
			this->playerCount++;
		}
	}
	child1163 = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONOVERLAY);
	this->mapObjectCnt = child1163->mapObjectCnt;
	if (this->mapObjectCnt != 0) {
		this->mapObjects = new MapObject[this->mapObjectCnt];
		memcpy(this->mapObjects, child1163->mapObjects, this->mapObjectCnt * sizeof(MapObject));
	} else {
		this->mapObjects = NULL;
	}
	this->soulCount = g_SaveData.GetHeldSoulCount();
	// a defect: mission is not tested here, as it is above
	this->heldSouls = g_SaveData.GetHeldSoulsInStage(mission->stageId);
	this->finishedTags = out.finishedTags;
	this->totalTags = out.totalTags;
	if (out.totalTags > 0) {
		this->tagPercent = rint((float)out.finishedTags / (float)out.totalTags * 100.0f);
	} else {
		this->tagPercent = 0;
	}
	this->hasCityMap = FALSE;
	for (n = 0; n < 23; n++) {
		switch (n) {
		case eSTAGE_LASTSTAGE:
		case eSTAGE_TOWER:
		case eSTAGE_SHOWAPARK:
		case eSTAGE_RADENPARK:
		case eSTAGE_TSUZURAPARK:
		case eSTAGE_REGULATORYDISTRICT:
		case eSTAGE_SECONDSTADIUM:
			this->stageOpen[n] = FALSE;
			break;
		default:
			if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[n].presentFlag)) {
				this->stageOpen[n] = TRUE;
				this->hasCityMap = TRUE;
			} else {
				this->stageOpen[n] = FALSE;
			}
			break;
		}
	}
	this->pages = new RoboyMenuPage[7];
	memcpy(this->pages, g_pauseMenuPages, 7 * sizeof(RoboyMenuPage));
	this->FillMainItems();
	switch (this->mode) {
	case MODE_CITY_FULL:
		this->FillCharacterItems();
	case MODE_CITY:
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
void CPauseScreen::Exec0Default() {
	if (this->state == STATE_NEW && IsFadeOver()) {
		g_lpActMan->setCoveredPauseNextFrame(TRUE);
		SetFadeEndColour(0, 1/12.f);
		this->state = STATE_OPENS;
	}
}

// Address: 0x00077730
void CPauseScreen::DrawListCoveredPause(unsigned) {
	D3DRECT viewport = { 0, 0, 640, 480 };
	g_pMGameGLInterface->SetDepthBias(0);
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	// the open settings replace the menu, keeping the pause screen's background
	BOOL pause = g_lpActMan->GetAction(eACTID_PAUSESCREEN) == this;
	if (!pause || !PauseSettingsOpen()) g_lpActMan->DrawChildren();
	if (pause) PauseSettingsOverlay();
	if (pause && !PauseSettingsOpen() && this->page == 0 && this->state == 3) {
		if (PauseTitleOffered()) DrawTitleHint();
		if (QuitOffered()) DrawQuitHint(PauseTitleOffered());
	}
}

// Address: 0x000777A0
// Page 0's items by mode: four (two disabled in mode 0), or two in mode 2 (the second disabled for pause option kinds
// 2 and 8)
extern "C" int HostNetState(void);          // host/online.cpp: 3 in the online world

void CPauseScreen::FillMainItems() {
	switch (this->mode) {
	case MODE_CITY:
		this->pages[ePAUSEPAGE_MAIN].count = 4;
		this->items[ePAUSEPAGE_MAIN] = new PauseItem[4];
		memcpy(this->items[ePAUSEPAGE_MAIN], g_pauseMainItems, 4 * sizeof(PauseItem));
		this->items[ePAUSEPAGE_MAIN][ePAUSEITEM_CHARACTERS].enabled = FALSE;
		this->items[ePAUSEPAGE_MAIN][ePAUSEITEM_SAVE].enabled = FALSE;
		this->pages[this->page].selection = ePAUSEITEM_RETURN;
		break;
	case MODE_CITY_FULL:
		this->pages[ePAUSEPAGE_MAIN].count = 4;
		this->items[ePAUSEPAGE_MAIN] = new PauseItem[4];
		memcpy(this->items[ePAUSEPAGE_MAIN], g_pauseMainItems, 4 * sizeof(PauseItem));
		// nothing is saved online (Input/PauseScreenInput.cpp), so disable Save
		if (HostNetState() == 3) this->items[0][1].enabled = FALSE;
		this->pages[this->page].selection = ePAUSEITEM_RETURN;
		break;
	case MODE_MISSION:
		this->pages[ePAUSEPAGE_MAIN].count = 2;
		this->items[ePAUSEPAGE_MAIN] = new PauseItem[2];
		memcpy(this->items[ePAUSEPAGE_MAIN], g_pauseMainLastItems, 2 * sizeof(PauseItem));
		switch (this->pauseOptions->missionKind) {
		case eMISSIONTYPE_SHOWDOWN:
		case eMISSIONTYPE_URBANBATTLE:
			this->items[ePAUSEPAGE_MAIN][1].enabled = FALSE;
			break;
		}
		this->pages[this->page].selection = 0;
		break;
	}
}

// Address: 0x000778D0
// Fills page 3's 23 items from the records at 0x0021C270. Entries 11 and 14 to 22 stay disabled. Bits 25 to 31 of the
// value hold more flags. Disables page 0's item 2 when none is enabled.
void CPauseScreen::FillStageItems() {
	BOOL any = FALSE;
	int i;
	this->items[ePAUSEPAGE_NOTEBOOK] = new PauseItem[23];
	memset(this->items[ePAUSEPAGE_NOTEBOOK], 0, 23 * sizeof(PauseItem));
	for (i = 0; i < 23; i++) {
		this->items[ePAUSEPAGE_NOTEBOOK][i].id = i;
		switch (i) {
		case eSTAGE_EXPOSTADIUM:
		case eSTAGE_LASTSTAGE:
		case eSTAGE_TOKYOLINE:
		case eSTAGE_TOWER:
		case eSTAGE_SHOWAPARK:
		case eSTAGE_RADENPARK:
		case eSTAGE_TSUZURAPARK:
		case eSTAGE_REGULATORYDISTRICT:
		case eSTAGE_SECONDSTADIUM:
		case eSTAGE_GARAGE:
			this->items[ePAUSEPAGE_NOTEBOOK][i].enabled = FALSE;
			break;
		default:
			if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].enableFlag)) {
				this->items[ePAUSEPAGE_NOTEBOOK][i].enabled = TRUE;
				any = TRUE;
				this->items[ePAUSEPAGE_NOTEBOOK][i].value = 0;
				if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].bit25Flag)) {
					this->items[ePAUSEPAGE_NOTEBOOK][i].value |= eGOALFLAG_MAINDONE;
				}
				if (g_stageFlagRecords[i].tapeFlag != -1 && g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].tapeFlag)) {
					this->items[ePAUSEPAGE_NOTEBOOK][i].value |= eGOALFLAG_SHOWFIVE;
					if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].bit30Flag)) {
						this->items[ePAUSEPAGE_NOTEBOOK][i].value |= eGOALFLAG_FIRSTDONE;
					}
					if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].bit30Flag + 1)) {
						this->items[ePAUSEPAGE_NOTEBOOK][i].value |= eGOALFLAG_SECONDDONE;
					}
					if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].bit30Flag + 2)) {
						this->items[ePAUSEPAGE_NOTEBOOK][i].value |= eGOALFLAG_THIRDDONE;
					}
					if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].bit30Flag + 3)) {
						this->items[ePAUSEPAGE_NOTEBOOK][i].value |= eGOALFLAG_FOURTHDONE;
					}
					if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, g_stageFlagRecords[i].bit30Flag + 4)) {
						this->items[ePAUSEPAGE_NOTEBOOK][i].value |= eGOALFLAG_FIFTHDONE;
					}
				}
			}
			break;
		}
	}
	if (!any) {
		this->items[ePAUSEPAGE_MAIN][ePAUSEITEM_NOTEBOOK].enabled = FALSE;
	}
}

// Address: 0x00077AE0
// Fills page 1's 24 characters. Unlocked ones are enabled, except player 1's own, which is marked in its value.
// Disables page 0's item 0 when none is enabled.
void CPauseScreen::FillCharacterItems() {
	BOOL any = FALSE;
	int i;
	this->items[ePAUSEPAGE_CHARACTERS] = (PauseItem *)operator new(sizeof(g_menuItemTemplate));
	memcpy(this->items[ePAUSEPAGE_CHARACTERS], g_menuItemTemplate, sizeof(g_menuItemTemplate));
	for (i = 0; i < 24; i++) {
		if (g_SaveData.IsCharacterUnlocked(g_portraitCharIds[this->items[ePAUSEPAGE_CHARACTERS][i].id])) {
			if (this->items[ePAUSEPAGE_CHARACTERS][i].id != this->player1Portrait) {
				this->items[ePAUSEPAGE_CHARACTERS][i].enabled = TRUE;
				any = TRUE;
			} else {
				this->items[ePAUSEPAGE_CHARACTERS][i].value = TRUE;
			}
		}
	}
	if (!any) {
		this->items[ePAUSEPAGE_MAIN][ePAUSEITEM_CHARACTERS].enabled = any;
	}
}

// Address: 0x00077B70
int CPauseScreen::GetPageSelection(int page) {
	return this->pages[page].selection;
}

// Address: 0x00077B90
// kind 0: enabled flag of the page 0 item with id key. kind 1: enabled flag of character item key.
BOOL CPauseScreen::IsItemEnabled(int kind, int key) {
	int i;
	switch (kind) {
	case ePAUSEPAGE_MAIN:
		for (i = 0; i < this->pages[ePAUSEPAGE_MAIN].count; i++) {
			if (this->items[ePAUSEPAGE_MAIN][i].id == key) {
				return this->items[ePAUSEPAGE_MAIN][i].enabled;
			}
		}
		break;
	case ePAUSEPAGE_CHARACTERS:
		return this->items[ePAUSEPAGE_CHARACTERS][key].enabled;
	}
	return FALSE;
}

// Address: 0x00077BF0
int CPauseScreen::GetItemId(int page, int item) {
	return this->items[page][item].id;
}

// Address: 0x00077C10
DWORD CPauseScreen::GetItemValue(int page, int item) {
	return this->items[page][item].value;
}

// Address: 0x00077C30
// Creates or deletes the mission object's child 1 (kind 0) or child 2 (kind 1)
void CPauseScreen::ShowMap(int kind, BOOL create) {
	CActBase * child;
	if (create) {
		switch (kind) {
		case MAP_STAGE:
			if (this->children[CHILD_STAGE_MAP] == 0) {
				this->children[CHILD_STAGE_MAP] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
				new CPauseMap(g_lpActMan->GetAction(eACTID_MISSION), this->children[CHILD_STAGE_MAP], (eACTFLAG)(eACTFLAG_CAMERA | eACTFLAG_NODRAWLIST | eACTFLAG_DRAWLAST));
			}
			break;
		case MAP_CITY:
			if (this->children[CHILD_CITY_MAP] == 0) {
				this->children[CHILD_CITY_MAP] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
				new CCityMap(g_lpActMan->GetAction(eACTID_MISSION), this->children[CHILD_CITY_MAP], (eACTFLAG)(eACTFLAG_CAMERA | eACTFLAG_NODRAWLIST | eACTFLAG_DRAWLAST));
			}
			break;
		}
	} else {
		switch (kind) {
		case MAP_STAGE:
			if (this->children[CHILD_STAGE_MAP] != 0) {
				if (g_lpActMan->GetAction(this->children[CHILD_STAGE_MAP]) != NULL) {
					child = g_lpActMan->GetAction(this->children[CHILD_STAGE_MAP]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[CHILD_STAGE_MAP] = (eACTID)0;
			}
			break;
		case MAP_CITY:
			if (this->children[CHILD_CITY_MAP] != 0) {
				if (g_lpActMan->GetAction(this->children[CHILD_CITY_MAP]) != NULL) {
					child = g_lpActMan->GetAction(this->children[CHILD_CITY_MAP]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[CHILD_CITY_MAP] = (eACTID)0;
			}
			break;
		}
	}
}

// Address: 0x00077E40
// Replaces (create TRUE) or deletes child 4
void CPauseScreen::ShowStageGoals(int stage, DWORD stageFlags, BOOL create) {
	CActBase * child;
	if (create) {
		if (this->children[CHILD_GOALS] != 0) {
			if (g_lpActMan->GetAction(this->children[CHILD_GOALS]) != NULL) {
				child = g_lpActMan->GetAction(this->children[CHILD_GOALS]);
				if (child != NULL) {
					child->SetDelete(child);
					child->SetDeleteChild(child->m_lpChild);
				}
			}
		}
		this->children[CHILD_GOALS] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
		new CStageGoalsPage(this, this->children[CHILD_GOALS], (eACTFLAG)(eACTFLAG_CAMERA | eACTFLAG_NODRAWLIST | eACTFLAG_DRAWLAST), stage, stageFlags);
	} else {
		if (g_lpActMan->GetAction(this->children[CHILD_GOALS]) != NULL) {
			child = g_lpActMan->GetAction(this->children[CHILD_GOALS]);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
		}
		this->children[CHILD_GOALS] = (eACTID)0;
	}
}

// Address: 0x00077F70
// Sets or clears a bit of global 0x1B3: kind 0 is bit 31, 1 bit 0, 2 bit 30, 3 bit 29
void SetPauseMenuFlag(int kind, BOOL set) {
	DWORD flags = g_lpActMan->GetGlobal(eGLOBAL_PAUSEMENUFLAGS);
	switch (kind) {
	case ePAUSEMENU_CITY:
		if (set) {
			flags |= ePAUSEMENUFLAG_CITY;
		} else {
			flags &= ~ePAUSEMENUFLAG_CITY;
		}
		break;
	case ePAUSEMENU_CITYFULL:
		if (set) {
			flags |= ePAUSEMENUFLAG_CITYFULL;
		} else {
			flags &= ~ePAUSEMENUFLAG_CITYFULL;
		}
		break;
	case ePAUSEMENU_MISSION:
		if (set) {
			flags |= ePAUSEMENUFLAG_MISSION;
		} else {
			flags &= ~ePAUSEMENUFLAG_MISSION;
		}
		break;
	case ePAUSEMENU_UNCOVERED:
		if (set) {
			flags |= ePAUSEMENUFLAG_UNCOVERED;
		} else {
			flags &= ~ePAUSEMENUFLAG_UNCOVERED;
		}
		break;
	}
	g_lpActMan->SetGlobal(eGLOBAL_PAUSEMENUFLAGS, flags);
}

// Address: 0x00078080
void CreateUncoveredPause(CActBase * lpParent) {
	new CUncoveredPauseMenu(lpParent, eACTID_PAUSESCREEN, (eACTFLAG)(eACTFLAG_CAMERA | eACTFLAG_NODRAWLIST | eACTFLAG_DRAWLAST), 1);
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
}

// Address: 0x000780F0
CPauseScreen::~CPauseScreen() {
	int i;
	if (this->mode == MODE_CITY_FULL) {
		g_lpActMan->SetGlobal(eGLOBAL_PAUSEMENUFLAGS, g_lpActMan->GetGlobal(eGLOBAL_PAUSEMENUFLAGS) & ~ePAUSEMENUFLAG_CITYFULL);
	}
	g_lpActMan->setCoveredPauseNextFrame(FALSE);
	g_lpActMan->SetGlobal(eGLOBAL_PAUSEMENUCLOSED, 1);
	g_lpActMan->SetFallbackBgColor(0x72B1, FALSE);
	PauseAllSounds(0);
	PauseVoiceLine(0);
	SAFE_DELETE_ARRAY(this->mapObjects);
	SAFE_DELETE_ARRAY(this->pages);
	for (i = 0; i < 7; i++) {
		SAFE_DELETE_ARRAY(this->items[i]);
	}
}

// Address: 0x000789F0
void CPauseScreen::Exec0CoveredPause() {
	switch (this->state) {
	case STATE_NEW:
		this->state = STATE_OPENS;
	case STATE_OPENS:
		this->state = STATE_RUNS;
	case STATE_RUNS:
		switch (this->page) {
		case ePAUSEPAGE_SAVE:
			if (g_lpActMan->GetAction(eACTID_SAVEMENU) == NULL) {
				this->page = ePAUSEPAGE_MAIN;
				this->SetPageChildren(ePAUSEPAGE_MAIN, TRUE);
			}
			break;
		default:
			if (!g_inputs[g_activeController].connected) {
				showReconnectNAndStartMessage(g_activeController);
				this->state = STATE_MESSAGE;
				return;
			}
			this->ReadInput();
			return;
		}
		break;
	case STATE_MESSAGE:
		if (IsMessageBoxAbsent()) {
			this->state = STATE_RUNS;
		}
		break;
	case STATE_ASKS:
		if (this->closed) {
			if (this->choice == CChoiceBox::CHOICE_YES) {
				g_lpActMan->SetGlobal(eGLOBAL_RESTARTMISSION, 1);
				this->state = STATE_CLOSES;
			} else {
				this->page = ePAUSEPAGE_MAIN;
				this->state = STATE_RUNS;
			}
		}
		break;
	case 8:   // "Return to Title?" was asked. Yes sets the global that makes CMission::WaitPauseMenu leave.
		if (this->closed) {
			if (!this->choice) {
				g_lpActMan->SetGlobal((eGLOBAL)0x19D, 1);
				this->state = 7;
			} else {
				this->state = 3;
			}
		}
		break;
	case 9:   // "Quit to Desktop?" was asked
		if (this->closed) {
			if (!this->choice) HostQuit();
			this->state = 3;
		}
		break;
	case STATE_CLOSES:
		if (IsFadeOver()) {
			SetFadeEndColour(0, 1/12.f);
			this->flags |= FLAG_CLOSES;
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	}
}

// Address: 0x00078210
// Creates or deletes a page's children. Kind 0: the toggle child, child 0 (by mode) and child 3. Kind 1: child 5.
void CPauseScreen::SetPageChildren(int kind, BOOL create) {
	CActBase * child;
	switch (kind) {
	case ePAUSEPAGE_MAIN:
		if (create) {
			this->ShowMap(this->shownMap, TRUE);
			if (this->children[CHILD_PANEL] == 0) {
				this->children[CHILD_PANEL] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
				if (this->mode != MODE_MISSION) {
					new CCityPausePanel(this, this->children[CHILD_PANEL], eACTFLAG_SORTED2);
				} else {
					new CMissionPausePanel(this, this->children[CHILD_PANEL], eACTFLAG_SORTED2);
				}
			}
			if (this->children[CHILD_MARQUEE] == 0 && this->pauseOptions != NULL && this->pauseOptions->pauseMarquee != NULL) {
				this->children[CHILD_MARQUEE] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
				new CScrollingText(this, this->children[CHILD_MARQUEE], eACTFLAG_SORTED2, 5.0f, 50.0f, 2.0f, this->pauseOptions->pauseMarquee);
			}
		} else {
			this->ShowMap(this->shownMap, FALSE);
			if (this->children[CHILD_PANEL] != 0) {
				if (g_lpActMan->GetAction(this->children[CHILD_PANEL]) != NULL) {
					child = g_lpActMan->GetAction(this->children[CHILD_PANEL]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[CHILD_PANEL] = (eACTID)0;
			}
			if (this->children[CHILD_MARQUEE] != 0) {
				if (g_lpActMan->GetAction(this->children[CHILD_MARQUEE]) != NULL) {
					child = g_lpActMan->GetAction(this->children[CHILD_MARQUEE]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[CHILD_MARQUEE] = (eACTID)0;
			}
		}
		break;
	case ePAUSEPAGE_CHARACTERS:
		if (create) {
			if (this->children[CHILD_PORTRAITS] == 0) {
				this->children[CHILD_PORTRAITS] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
				new CCharacterPortraits(this, this->children[CHILD_PORTRAITS], eACTFLAG_SORTED2);
			}
		} else {
			if (this->children[CHILD_PORTRAITS] != 0) {
				if (g_lpActMan->GetAction(this->children[CHILD_PORTRAITS]) != NULL) {
					child = g_lpActMan->GetAction(this->children[CHILD_PORTRAITS]);
					if (child != NULL) {
						child->SetDelete(child);
						child->SetDeleteChild(child->m_lpChild);
					}
				}
				this->children[CHILD_PORTRAITS] = (eACTID)0;
			}
		}
		break;
	}
}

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
PauseItem g_pauseMainItems[5] = {
	{ 0, 1, 1, 0, { 0, 0, 0, 0 } },
	{ 1, 2, 1, 0, { 0, 0, 0, 0 } },
	{ 2, 3, 1, 0, { 0, 0, 0, 0 } },
	{ 3, 4, 1, 0, { 0, 0, 0, 0 } },
	{ 4, 5, 1, 0, { 0, 0, 0, 0 } }
};
