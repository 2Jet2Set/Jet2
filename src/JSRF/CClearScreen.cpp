/* JSRF Decompilation: JSRF/CClearScreen.cpp
Object 0x00072BA0-0x0007409E (provisional name): CClearScreen, the test-run
clear screen. The two methods in
front of the object (0x00072990, 0x000729B0) are in ClearScreenInput.cpp; moving
them into this unit changes nothing in the other functions.

Open: Exec0Default (0x00073C20) does not match yet, see its comment. The
scalar deleting destructor 0x00074080 is generated with the vtable by the
constructor.
*/

#include "CClearScreen.hpp"
#include "MissionClock.hpp"
#include "CSysTagManager.hpp"

// Fills a 0x118-byte block from the mission (id 9); the block is left as it was
// when there is no mission (the constructor reads it anyway).
#include "MissionStats.hpp"
#include "PadHost.hpp"
void FillPauseSummary(struct MissionStats * out);
BOOL AllFlagsTaken();
UINT PlayerFlagCount(UINT playerIndex);
DWORD StageIndex(DWORD dwStageId);
BOOL IsMessageBoxAbsent();
void showReconnectNMessage(UINT controllerId);
void SetMenuOpen(UINT val);
void __cdecl SetClockHidden(struct CMissionClock * clock, BOOL hidden);
void __cdecl SetBarsTarget(int target);
void SetBarsFrames(float frames);

extern CSysTagManager g_lpTagManager;
extern DWORD g_dwTestRunStageIndices[4][14];
extern DWORD g_dwJetGraffitiScoresPerStage[6][13];
extern DWORD g_dwJetTechScoresPerStage[6][13];
extern DWORD g_dwJetDashScoresPerStage[6][6];
extern DWORD g_dwJetFlagScoresPerStage[6][7];

// Address: 0x00072BA0
// Status: matching
// Reports the run once to the object with the id 0x1163 (two calls with this
// actor id and padId) and remembers it in statusFlags.
void CClearScreen::ReportToMissionManager() {
	if (!(this->statusFlags & 0x20000000)) {
		CMissionOverlay * child = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
		if (child != NULL) {
			child->SetPadAction(this->m_ActID, this->padId);
			child->ConfirmPad(this->m_ActID, this->padId);
			this->statusFlags |= 0x20000000;
		}
	}
}

// Address: 0x00072C00
// Status: matching
// Chooses the state that follows current (Exec0Default stores the result in
// state): states 0-2 create the result objects, states 4-10 walk through
// the option bits (0x1000000 down to 0x40000, plus 0x800000 from
// state 5, 0x400 and 0x200 from state 2, 0x20000 in state 10), setting the
// matching bit in revealFlags, and every chain that finds none of its bits ends
// in the common step to state 0x10 or 0x11.
// The chains are written out per state, with the step at the end of each:
// VC7 merges the identical action blocks and tails. A single shared label
// per block, or a loop over the bits, lays the blocks out differently and
// does not keep the zero in ecx; this form matches.
UINT CClearScreen::NextState(UINT current) {
	UINT state = 0;
	UINT kind = 4;
	int extra = -1;
	switch (current) {
	case 0:
		if (this->options & 0x40000000) {
			state = 1;
			SetBarsTarget(state);
			if (this->options & 0x80000000) {
				SetBarsFrames(1.0f);
			} else {
				SetBarsFrames(60.0f);
			}
			break;
		}
		if (this->options & 0x10000000) {
			kind = 7;
		} else if (this->options & 0x10000) {
			kind = 0;
			extra = 0xB4;
		} else if (this->options & 0x4000000) {
			kind = 0xD;
		} else if (this->options & 0x4000) {
			kind = 0xE;
		} else if (this->options & 0x80) {
			kind = 2;
		} else if (this->options & 0x40) {
			kind = 0xB;
		} else if (this->options & 0x20) {
			kind = 5;
		}
		new CEffectModel(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, kind, &this->childReady, 0x14000000, extra);
		state = 2;
		break;
	case 1:
		if (this->options & 0x10000000) {
			kind = 7;
		} else if (this->options & 0x10000) {
			kind = 0;
			extra = 0xB4;
		} else if (this->options & 0x4000000) {
			kind = 0xD;
		} else if (this->options & 0x4000) {
			kind = 0xE;
		} else if (this->options & 0x80) {
			kind = 2;
		} else if (this->options & 0x40) {
			kind = 0xB;
		} else if (this->options & 0x20) {
			kind = 5;
		}
		new CEffectModel(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, kind, &this->childReady, 0x14000000, extra);
		state = 2;
		break;
	case 2:
		if (this->options & 0x8000000) {
			new CEffectModel(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, this->stageIndex + 0xF, &this->childReady, 0x14000000, -1);
			state = 3;
		} else if (this->options & 0x2000000) {
			this->childReady = 0;
			new CEffectModel(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, this->effectBase_MAYBE + 0x27, &this->childReady, 0x14000000, -1);
			state = 4;
		} else if (this->options & 0x1000000) {
			this->revealFlags |= 0x10000000;
			state = 5;
			SetClockHidden((CMissionClock *)(g_lpActMan->GetAction((eACTID)this->clockId)), 0);
		} else if (this->options & 0x400000) {
			this->revealFlags |= 0x8000000;
			state = 6;
		} else if (this->options & 0x200000) {
			this->revealFlags |= 0x4000000;
			state = 7;
		} else if (this->options & 0x100000) {
			this->revealFlags |= 0x1000000;
			state = 8;
		} else if (this->options & 0x80000) {
			this->revealFlags |= 0x2000000;
			state = 9;
		} else if (this->options & 0x40000) {
			this->revealFlags |= 0x800000;
			state = 10;
		} else if (this->options & 0x400) {
			if (this->childIds[1] != 0) {
				CActBase * old = g_lpActMan->GetAction(this->childIds[1]);
				if (old != NULL) {
					old->SetDelete(old);
					old->SetDeleteChild(old->m_lpChild);
				}
			}
			this->childIds[1] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CResultCounters(this, this->childIds[1], (eACTFLAG)0x300, 1, 0);
			state = 0xD;
		} else if (this->options & 0x200) {
			if (this->childIds[1] != 0) {
				CActBase * old = g_lpActMan->GetAction(this->childIds[1]);
				if (old != NULL) {
					old->SetDelete(old);
					old->SetDeleteChild(old->m_lpChild);
				}
			}
			this->childIds[1] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CResultCounters(this, this->childIds[1], (eACTFLAG)0x300, 0, 0);
			state = 0xE;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 4:
		if (this->options & 0x1000000) {
			this->revealFlags |= 0x10000000;
			state = 5;
			SetClockHidden((CMissionClock *)(g_lpActMan->GetAction((eACTID)this->clockId)), 0);
		} else if (this->options & 0x400000) {
			this->revealFlags |= 0x8000000;
			state = 6;
		} else if (this->options & 0x200000) {
			this->revealFlags |= 0x4000000;
			state = 7;
		} else if (this->options & 0x100000) {
			this->revealFlags |= 0x1000000;
			state = 8;
		} else if (this->options & 0x80000) {
			this->revealFlags |= 0x2000000;
			state = 9;
		} else if (this->options & 0x40000) {
			this->revealFlags |= 0x800000;
			state = 10;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 5:
		if (this->options & 0x400000) {
			this->revealFlags |= 0x8000000;
			state = 6;
		} else if (this->options & 0x200000) {
			this->revealFlags |= 0x4000000;
			state = 7;
		} else if (this->options & 0x100000) {
			this->revealFlags |= 0x1000000;
			state = 8;
		} else if (this->options & 0x80000) {
			this->revealFlags |= 0x2000000;
			state = 9;
		} else if (this->options & 0x40000) {
			this->revealFlags |= 0x800000;
			state = 10;
		} else if (this->options & 0x800000) {
			if (this->childIds[0] != 0) {
				CActBase * old = g_lpActMan->GetAction(this->childIds[0]);
				if (old != NULL) {
					old->SetDelete(old);
					old->SetDeleteChild(old->m_lpChild);
				}
			}
			this->childIds[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CClearSprites(this, this->childIds[0], (eACTFLAG)0x300, this->timeRank, 1);
			state = 0xB;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 6:
		if (this->options & 0x200000) {
			this->revealFlags |= 0x4000000;
			state = 7;
		} else if (this->options & 0x100000) {
			this->revealFlags |= 0x1000000;
			state = 8;
		} else if (this->options & 0x80000) {
			this->revealFlags |= 0x2000000;
			state = 9;
		} else if (this->options & 0x40000) {
			this->revealFlags |= 0x800000;
			state = 10;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 7:
		if (this->options & 0x100000) {
			this->revealFlags |= 0x1000000;
			state = 8;
		} else if (this->options & 0x80000) {
			this->revealFlags |= 0x2000000;
			state = 9;
		} else if (this->options & 0x40000) {
			this->revealFlags |= 0x800000;
			state = 10;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 8:
		if (this->options & 0x80000) {
			this->revealFlags |= 0x2000000;
			state = 9;
		} else if (this->options & 0x40000) {
			this->revealFlags |= 0x800000;
			state = 10;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 9:
		if (this->options & 0x40000) {
			this->revealFlags |= 0x800000;
			state = 10;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 10:
		if (this->options & 0x20000) {
			if (this->childIds[0] != 0) {
				CActBase * old = g_lpActMan->GetAction(this->childIds[0]);
				if (old != NULL) {
					old->SetDelete(old);
					old->SetDeleteChild(old->m_lpChild);
				}
			}
			this->childIds[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CClearSprites(this, this->childIds[0], (eACTFLAG)0x300, this->scoreRank, 1);
			state = 0xC;
		} else {
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				state = 0x10;
			} else {
				state = 0x11;
				this->ReportToMissionManager();
			}
		}
		break;
	case 3:
	case 15:
		if (!(this->options & 0x8000)) {
			this->frameCount = 0;
			state = 0x10;
		} else {
			state = 0x11;
			this->ReportToMissionManager();
		}
		break;
	case 16:
		state = 0x12;
	}
	return state;
}

// Address: 0x000732A0
// Status: matching
// thiscall on any object with a flag word at +0x44 (also called from other
// objects); declared __fastcall so that ecx is the only argument.
void __fastcall DeleteActor(DeletableActor * actor) {
	actor->flags |= 0x40000000;
	actor->SetDelete(actor);
	actor->SetDeleteChild(actor->m_lpChild);
}

// Address: 0x000732D0
// Status: matching
// For the clear types 4 and 5: nonzero when exactly one of the four players
// has a positive count (clear type 4: PlayerFlagCount, 5: tags of the player) and
// that player's value playerId equals the one stored for it. Type 5 first
// returns 0 when the first dword of the block from FillPauseSummary is greater
// than the second.
BOOL CClearScreen::IsOnlyPlayerCounted(int clearType, int playerId) {
	UINT counts[4];
	int ids[4];
	MissionStats info;
	switch (clearType) {
	case 5:
		FillPauseSummary(&info);
		if (info.totalTags > info.finishedTags) {
			return FALSE;
		}
		break;
	case 4:
		if (!AllFlagsTaken()) {
			return FALSE;
		}
		break;
	}
	int active = 0;
	for (int player = 0; player < 4; player++) {
		ClearPlayerState * state = (ClearPlayerState *)g_lpActMan->GetAction((eACTID)(eACTID_SOMEPLAYERSTATE_MIN + player));
		if (state != NULL) {
			ClearPlayer * p = (ClearPlayer *)g_lpActMan->GetAction(state->playerObjectId);
			if (p != NULL) {
				ids[player] = p->playerId_MAYBE;
				switch (clearType) {
				case 5:
					counts[player] = g_lpTagManager.countTagsByPlayer(player, 0);
					break;
				case 4:
					counts[player] = PlayerFlagCount(player);
					break;
				}
				if ((int)counts[player] > 0) {
					active++;
				}
			} else {
				ids[player] = -1;
				counts[player] = 0;
			}
		}
	}
	if (active != 1) {
		return FALSE;
	}
	for (int n = 0; n < 4; n++) {
		if (ids[n] >= 0 && (int)counts[n] > 0 && playerId == ids[n]) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x000733F0
// Status: matching
// Index of the stage in the test-run table (clear types 9 and above); also
// stores the stage id of the mission.
DWORD CClearScreen::FindStageIndex() {
	ClearMission * mssn = (ClearMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mssn != NULL) {
		this->stageId = mssn->stageId;
		if (this->clearType >= 9) {
			return g_dwTestRunStageIndices[this->clearType - 9][StageIndex(this->stageId)];
		}
	}
	return 0;
}

// Address: 0x00073440
// Status: matching
// The switch is on the clear type (cases 9-12) held in an int local; VC7
// lowers it as `add eax, -9` and passes that register as the test-run type
// (clear - 9). A switch on the member reloads it into ecx and uses a lea.
void CClearScreen::AddPlayerHighScore() {
	SYSTEMTIME time;
	STestRunScoreUnpacked highScore;
	GetLocalTime(&time);
	highScore.m_Character = (ePLAYERCHARID)g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
	int clear = this->clearType;
	switch (clear) {
	case 9:
	case 11:
	case 12:
		highScore.m_dwScore = this->score;
		break;
	case 10:
		highScore.m_dwScore = this->totalScore;
	}
	highScore.m_dwScoreRank = this->scoreRank;
	highScore.m_dwTimeRank = this->timeRank;
	highScore.m_dwYear = time.wYear;
	highScore.m_dwMonth = time.wMonth;
	highScore.m_dwDay = time.wDay;
	highScore.m_dwHour = time.wHour;
	highScore.m_dwMinute = time.wMinute;
	highScore.m_dwSecond = time.wSecond;
	g_SaveData.AddHighScore(this->stageId, (eTESTRUN)(clear - 9), &highScore);
}

// Address: 0x00073500
// Status: matching
// The two child ids childIds are cleared in a loop: VC7 unrolls it into a
// fresh xor ecx and two stores ([0xA8] first), where a chained assignment
// reuses the zero in ebx in the other order.
// The block filled by FillPauseSummary is read although the function leaves it
// alone when there is no mission (original defect). The last pointer of the
// block is the clear type, read through it.
CClearScreen::CClearScreen(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, eACTID windowId, UINT flags) :
	CActBase(lpParent, ActID, Flags), ownerId(windowId) {
	MissionStats info;
	this->options = flags;
	this->originalOptions = flags;
	FillPauseSummary(&info);
	this->clearType = (info.pauseOptions != NULL) ? info.pauseOptions->showPauseIntro : 0;
	this->scoreIndex = this->FindStageIndex();
	int param = 0;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	ClearTarget * target;
	ClearResults * results;
	if (owner != NULL
		&& (target = (ClearTarget *)g_lpActMan->GetAction(owner->cameraId)) != NULL
		&& (results = (ClearResults *)target->m_lpParent) != NULL) {
		this->score = results->score;
		this->bonus6 = results->bonus6;
		this->bonus7 = results->bonus7;
		this->bonus8 = results->bonus8;
		this->bonus9 = (results->bonus9Flag == -1) ? 0 : 300;
		this->controllerId = owner->controller;
		this->padId = owner->pad;
		this->effectBase_MAYBE = results->effectBase_MAYBE;
		param = results->playerId_MAYBE;
	} else {
		this->score = 0;
		this->bonus6 = 0xA28;
		this->bonus7 = 0x4D8;
		this->bonus8 = 0x514;
		this->bonus9 = 300;
		this->controllerId = 0;
		this->padId = -1;
	}
	this->scoreTimes10 = this->score * 10;
	this->statusFlags = 0;
	this->state = 0;
	this->frameCount = 0;
	this->totalScore = this->bonus6;
	this->scoreRank = 0;
	this->timeRank = 0;
	switch (this->clearType) {
	case 9:
		if (this->score <= g_dwJetGraffitiScoresPerStage[0][this->scoreIndex]) {
			this->timeRank = 1;
		}
		if (this->score <= g_dwJetGraffitiScoresPerStage[1][this->scoreIndex]) {
			this->timeRank = 2;
		}
		if (this->score <= g_dwJetGraffitiScoresPerStage[2][this->scoreIndex]) {
			this->timeRank = 3;
		}
		if (this->score <= g_dwJetGraffitiScoresPerStage[3][this->scoreIndex]) {
			this->timeRank = 4;
		}
		if (this->score <= g_dwJetGraffitiScoresPerStage[4][this->scoreIndex]) {
			this->timeRank = 5;
		}
		if (this->score <= g_dwJetGraffitiScoresPerStage[5][this->scoreIndex]) {
			this->timeRank = 6;
		}
		if (this->timeRank > 5) {
			this->timeRank = 5;
		}
		this->AddPlayerHighScore();
		break;
	case 10:
		if (this->totalScore >= g_dwJetTechScoresPerStage[0][this->scoreIndex]) {
			this->scoreRank = 0;
		}
		if (this->totalScore >= g_dwJetTechScoresPerStage[1][this->scoreIndex]) {
			this->scoreRank = 1;
		}
		if (this->totalScore >= g_dwJetTechScoresPerStage[2][this->scoreIndex]) {
			this->scoreRank = 2;
		}
		if (this->totalScore >= g_dwJetTechScoresPerStage[3][this->scoreIndex]) {
			this->scoreRank = 3;
		}
		if (this->totalScore >= g_dwJetTechScoresPerStage[4][this->scoreIndex]) {
			this->scoreRank = 4;
		}
		if (this->totalScore >= g_dwJetTechScoresPerStage[5][this->scoreIndex]) {
			this->scoreRank = 5;
		}
		this->AddPlayerHighScore();
		break;
	case 11:
		if (this->score <= g_dwJetDashScoresPerStage[0][this->scoreIndex]) {
			this->timeRank = 1;
		}
		if (this->score <= g_dwJetDashScoresPerStage[1][this->scoreIndex]) {
			this->timeRank = 2;
		}
		if (this->score <= g_dwJetDashScoresPerStage[2][this->scoreIndex]) {
			this->timeRank = 3;
		}
		if (this->score <= g_dwJetDashScoresPerStage[3][this->scoreIndex]) {
			this->timeRank = 4;
		}
		if (this->score <= g_dwJetDashScoresPerStage[4][this->scoreIndex]) {
			this->timeRank = 5;
		}
		if (this->score <= g_dwJetDashScoresPerStage[5][this->scoreIndex]) {
			this->timeRank = 6;
		}
		if (this->timeRank > 5) {
			this->timeRank = 5;
		}
		this->AddPlayerHighScore();
		break;
	case 12:
		if (this->score <= g_dwJetFlagScoresPerStage[0][this->scoreIndex]) {
			this->timeRank = 1;
		}
		if (this->score <= g_dwJetFlagScoresPerStage[1][this->scoreIndex]) {
			this->timeRank = 2;
		}
		if (this->score <= g_dwJetFlagScoresPerStage[2][this->scoreIndex]) {
			this->timeRank = 3;
		}
		if (this->score <= g_dwJetFlagScoresPerStage[3][this->scoreIndex]) {
			this->timeRank = 4;
		}
		if (this->score <= g_dwJetFlagScoresPerStage[4][this->scoreIndex]) {
			this->timeRank = 5;
		}
		if (this->score <= g_dwJetFlagScoresPerStage[5][this->scoreIndex]) {
			this->timeRank = 6;
		}
		if (this->timeRank > 5) {
			this->timeRank = 5;
		}
		this->AddPlayerHighScore();
		break;
	case 4:
	case 5:
		if (!(this->options & 0x600) && this->IsOnlyPlayerCounted(this->clearType, param)) {
			this->options = (this->options & 0xCBFEBF3F) | 0x20;
		}
	}
	if (this->score == 0 && (this->originalOptions & 0x8000)) {
		this->options &= 0xFEFFFFFF;
	}
	if ((this->options & 0x40000000)
		&& g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) == 1
		&& g_lpActMan->GetAction((eACTID)0x1164) == NULL) {
		new CScreenBars(this, (eACTID)0x1164, (eACTFLAG)0x100, 0, 4.0f, 0);
	}
	if (this->options & 0x40000) {
		new CTotalCounter(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, 2, this->totalScore, 1, &this->childReady);
	}
	this->clockId = g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
	if (!(this->options & 0x1000)) {
		DWORD flag = 0;
		if (this->options & 0x800) {
			flag = 0x80000000;
		}
		new CMissionClock(this, (eACTID)this->clockId, (eACTFLAG)0x300, this->score, 4, this->score / 100, this->ownerId, flag);
	} else {
		new CMissionClock(this, (eACTID)this->clockId, (eACTFLAG)0x300, this->score, 6, this->score / 100, this->ownerId, 0);
	}
	SetClockHidden((CMissionClock *)(g_lpActMan->GetAction((eACTID)this->clockId)), TRUE);
	SetMenuOpen(1);
	for (int i = 0; i < 2; i++) {
		this->childIds[i] = (eACTID)0;
	}
	this->stageIndex = 0;
	ClearMission * mssn = (ClearMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mssn != NULL) {
		this->stageIndex = StageIndex(mssn->stageId);
	}
}

// Address: 0x00073AD0
// Status: matching
// Closes the creator object and the children the screen made.
CClearScreen::~CClearScreen() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL && !(this->statusFlags & 0x40000000)) {
		owner->ForgetPart(0x12);
		owner->windowFlags |= 0x80000000;
	}
	CActBase * act = g_lpActMan->GetAction((eACTID)0x1164);
	if (act != NULL) {
		act->SetDelete(act);
		act->SetDeleteChild(act->m_lpChild);
	}
	for (int i = 0; i < 2; i++) {
		if (this->childIds[i] != 0) {
			act = g_lpActMan->GetAction(this->childIds[i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
		}
	}
	if ((this->options & 0x8000) && !(this->statusFlags & 0x20000000)) {
		CMissionOverlay * child = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
		if (child != NULL) {
			child->SetPadAction(this->m_ActID, this->padId);
			child->ConfirmPad(this->m_ActID, this->padId);
			this->statusFlags |= 0x20000000;
		}
	}
	SetMenuOpen(0);
}

// Address: 0x00073C20
// Status: matching
// Each case that ends in the check of IsSelectPressed has the check written out, 11 to 14 too: the merge after
// allocation joins those four to case 7's copy and leaves 6, 8, 9 and 10 their own, as in the original. Case 16
// sets state 0x12 under each of its two tests: the constant then takes ebx ahead of the zero and, with two stores,
// goes back to immediates, which leaves the zero in ebp and ebx unused, as in the original.
void CClearScreen::Exec0Default() {
	if (IsMessageBoxAbsent()) {
		if (g_inputs[this->controllerId].connected == 0) {
			showReconnectNMessage(this->controllerId);
			return;
		}
		CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
		if (owner != NULL) {
			owner->CloseWindow();
		}
		switch (this->state) {
		case 0:
			this->frameCount = 0;
			this->revealFlags = 0;
			this->state = this->NextState(0);
		case 1:
			this->frameCount++;
			if (!(this->options & 0x80000000)) {
				if (this->frameCount > 0x3C) {
					this->frameCount = 0;
					this->revealFlags |= 0x20000000;
					this->state = this->NextState(this->state);
					return;
				}
				break;
			} else {
				this->revealFlags |= 0x20000000;
				this->frameCount = 0;
				this->state = this->NextState(this->state);
				return;
			}
		case 2:
			if (this->childReady == 1) {
				this->state = this->NextState(2);
				return;
			}
			break;
		case 3:
			if (this->childReady == 1) {
				this->state = this->NextState(3);
				return;
			}
			break;
		case 4:
			if (this->childReady == 1) {
				this->state = this->NextState(4);
				return;
			}
			break;
		case 5:
			this->state = this->NextState(5);
			return;
		case 7:
			if (this->revealFlags & 0x100000) {
				this->totalScore += this->bonus7;
				this->state = this->NextState(7);
			}
			if (this->IsSelectPressed() == 1) {
				this->UpdateChildren();
				this->state = 0xF;
				return;
			}
			break;
		case 6:
			if (this->revealFlags & 0x80000) {
				this->totalScore += this->bonus6;
				this->state = this->NextState(6);
			}
			if (this->IsSelectPressed() == 1) {
				this->UpdateChildren();
				this->state = 0xF;
				return;
			}
			break;
		case 9:
			if (this->revealFlags & 0x40000) {
				this->totalScore += this->bonus9;
				this->state = this->NextState(9);
			}
			if (this->IsSelectPressed() == 1) {
				this->UpdateChildren();
				this->state = 0xF;
				return;
			}
			break;
		case 8:
			if (this->revealFlags & 0x20000) {
				this->totalScore += this->bonus8;
				this->state = this->NextState(8);
			}
			if (this->IsSelectPressed() == 1) {
				this->UpdateChildren();
				this->state = 0xF;
				return;
			}
			break;
		case 10:
			if (this->revealFlags & 0x10000) {
				this->state = this->NextState(10);
			}
			if (this->IsSelectPressed() == 1) {
				this->UpdateChildren();
				this->state = 0xF;
				return;
			}
			break;
		case 11:
		case 12: {
			CClearSprites * a = (CClearSprites *)g_lpActMan->GetAction(this->childIds[0]);
			if (a != NULL) {
				if (a->IsSpriteHeld()) {
					if (!(this->options & 0x8000)) {
						this->frameCount = 0;
						this->state = 0x10;
					} else {
						this->state = 0x11;
						this->ReportToMissionManager();
					}
				}
			}
			if (this->IsSelectPressed() == 1) {
				this->UpdateChildren();
				this->state = 0xF;
				return;
			}
			break;
		}
		case 13:
		case 14: {
			CResultCounters * b = (CResultCounters *)g_lpActMan->GetAction(this->childIds[1]);
			if (b != NULL) {
				if (b->IsFinished()) {
					if (!(this->options & 0x8000)) {
						this->frameCount = 0;
						this->state = 0x10;
					} else {
						this->state = 0x11;
						this->ReportToMissionManager();
					}
				}
			}
			if (this->IsSelectPressed() == 1) {
				this->UpdateChildren();
				this->state = 0xF;
				return;
			}
			break;
		}
		case 15:
			if (this->options & 0x40000) {
				if (!(this->revealFlags & 0x10000)) {
					break;
				}
				if (!(this->options & 0x8000)) {
					this->frameCount = 0;
					this->state = 0x10;
					return;
				}
				this->state = 0x11;
				this->ReportToMissionManager();
				return;
			}
			if (!(this->options & 0x8000)) {
				this->frameCount = 0;
				this->state = 0x10;
				return;
			}
			this->state = 0x11;
			this->ReportToMissionManager();
			return;
		case 16:
			this->frameCount++;
			if ((this->options & 0x2000) && this->frameCount > 300 && owner != NULL) {
				this->state = 0x12;
				return;
			}
			if (!(this->options & 0x100) && this->IsSelectPressed() == 1 && owner != NULL) {
				this->state = 0x12;
				return;
			}
			break;
		case 18:
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	}
}

// Address: 0x00074080
// Status: matching
// CClearScreen::`scalar_deleting_destructor', generated here with the vtable
// by the constructor 0x00073500.

// Slots 4 and 7: not in this object's code; folded into the identical body at
// 0x000AECC0 (a virtual call of slot 1). Slots 6 and 9: folded into 0x000B3DE0
// (a virtual call of slot 3).
inline void CClearScreen::Exec0Event() {
	this->Exec0Default();
}

inline void CClearScreen::DrawListEvent(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CClearScreen::Exec0CoveredPause() {
	this->Exec0Default();
}

inline void CClearScreen::DrawListCoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x0020CE40
DWORD g_dwTestRunStageIndices[4][14] = { { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0, 0xb, 0xc }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0, 0xb, 0xc }, { 0, 0, 1, 0, 0, 0, 2, 3, 0, 0, 4, 0, 5, 0 }, { 0, 0, 0, 1, 2, 3, 0, 0, 4, 5, 0, 0, 0, 6 } };

extern DWORD g_dwJetGraffitiScoresPerStage[6][13];

extern DWORD g_dwJetTechScoresPerStage[6][13];

extern DWORD g_dwJetDashScoresPerStage[6][6];

extern DWORD g_dwJetFlagScoresPerStage[6][7];
