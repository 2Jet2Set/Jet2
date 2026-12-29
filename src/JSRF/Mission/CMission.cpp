/* The mission and its script commands, the resource manager, the mission manager and its steps, the character select
with its previews, and the mission effects (CMissionChild1/2/3). */

#include <stdio.h>
#include <string.h>
#include "../Stage/CSysTagManager.hpp"
#include "CMission.hpp"
#include "../Event/EventPlayerTypes.hpp"  // CopSpawnData
#include "../Core/TickRate.hpp"
#include "../Files/WideDemo.hpp"  // PlayerRecordDisc
#include "CProgress.hpp"
#include "../Player/CPlayer.hpp"
#include "CTalkEvent.hpp"  // PlayerCamera
#include "../Stage/CSysTagManager.hpp"  // g_lpTagManager
#include "MissionObjectManager.hpp"  // CMissionObjectManager
#include "CMissionOverlay.hpp"
extern "C" int HostDiscFileExists(const char * name);   // host/files.cpp
#include "../Player/PlayerHelpers.hpp"
#include "../Stage/CStage.hpp"  // CStage
#include "../Effect/CSparks.hpp"  // StageObjectSpawn
#include "../Hud/CMessageWindowManager.hpp"  // CMessageWindowManager
#include "CMissionOverlay.hpp"  // eOVERLAY2
#include "../../MUSASHI/MMatrix.hpp"
#include "../Sound/CVoiceQueue.hpp"
#include "../Menu/CharacterGridMenu.hpp"  // MenuVertex
#include "CGizaProgress_MAYBE.hpp"

void __cdecl MissionCreate(UINT chapter, UINT idDigits34, BOOL alwaysFalse);

extern CQuadBatch * g_quadBatch;

// Defined below
void __cdecl ClearGameFlags();
void __cdecl createMission(UINT chapter, UINT mssnDigits34, BOOL alwaysFalse);
inline CMission * nextMission();
struct MissionManagerChildEB;
inline MissionManagerChildEB * actionManager();
UINT Random();

#include "../../MUSASHI/CMGameGLFont.hpp"
extern char * keyStrings[];

#include "../Sound/CSoundSources.hpp"

// Declared here because their headers disagree on some prototypes
void  __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall TransformVertex(float * out, float * v);
void  __fastcall TransformNormal(float * out, float * v);
void  __cdecl ShowWindowMenu(UINT ActID, int kind);
int   __cdecl MenuSelection_MAYBE(UINT textOverlayID_MAYBE);
void setMusic(int id, UINT mode);
void setGarageMusic(int id);   // custom music may replace it (Sound/CTrtADXStreamManagerXbox.cpp)
UINT GetMusicState();
UINT GetJingleState();
void  stopAdx1();
void  showReconnectNMessage(UINT controllerId);
BOOL  IsMessageBoxAbsent();
int   GetWindowState(int kind);
void  TurnPage(int kind);
void MakeChoiceBox(int * answer, int * choice);
void  setShowText(int kind, int iconCharacter, UINT charDelay, char * str, int canSkip);
DWORD uncoveredPauseClosed_MAYBE();
void  EndAllEffects();
extern CCarriedBall g_CarriedBall;
void SetManagerKinds(UINT kinds, int on);
void MakePauseWindow(int kind_MAYBE);
void __cdecl OpenBars(float frames);
void __cdecl CloseBars(float frames);
int  __cdecl IsWindowClearScreenGone(UINT ActID);
#include "../Event/Event.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
void SampleCameraAnimSmooth(const CameraBlock * in, CameraAnim * anim, float frame, CameraBlock * out);   // CEventCamera.cpp
#include "../Files/Language.hpp"
#include "../Input/PadHost.hpp"
void  freeCurrentFile();
void  ClearSoundSources();
BOOL  SpawnMenuFromFlags(CActBase * lpParent, DWORD missionId);
UINT  PlayerFlagCount(UINT playerIndex);
void  Clear(UINT ActID, UINT clearType);
void  SetFadeEndColour(DWORD packed, float fSpeed);
void  SetFadeStartColour(DWORD packed);
void __cdecl MakeWindowCounter(UINT ActID, int part, int count, int total, int extra_MAYBE);
int   getSomeUnknownAllocated_0x6Field();
void  CreateUncoveredPause(CActBase * lpParent);
BOOL  IsReadPending();
BOOL  FileCheck(enum eFILETYPE fileType, size_t id);
BOOL  FileQueue(enum eFILETYPE fileType, size_t id);
// host/watch.cpp: logs who frees the mission's file while the mission runs, and the mission's end
extern "C" void HostMissionFile(void * mission, void * file, unsigned id);
extern "C" void HostMissionEnded(void * mission);
// The online world's doors into the versus arenas (NetDoors.cpp)
void NetDoorsMission(MissionBin * bin, UINT missionId);
void NetDoorsStage(struct StageBin * stage, UINT missionId);
int  NetDoorsExit(UINT missionId, int * place);
BOOL NetDoorsRespawns(UINT missionId);
extern "C" int HostNetTagHolds(void);   // host/online.cpp
extern void HostLog(const char * format, ...);
extern void HostGameEvent(const char * format, ...);   // the flight recorder (host/log.cpp)

// The game's part of a flight recorder line (host/log.cpp HostFrameRecord): the mission, the first player and the
// random number
extern "C" int HostFrameState(char * out, int size) {
	if (!g_lpActMan) return 0;
	int used = 0;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL)
		used += snprintf(out + used, size - used, "mission %x state %x return %x spawn %lx", (unsigned)mission->missionId, mission->nextSwitcherFunction,
		                 mission->returnSwitcherFunction, (unsigned long)g_lpActMan->GetGlobal(eGLOBAL_SPAWNPOSINDEXALSO_MAYBE));
	CPlayer * p = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (p != NULL && used < size)
		used += snprintf(out + used, size - used, "%splayer %.3f %.3f %.3f speed %.4f %.4f angles %d %d %d move %x ground %d cans %d tag %x/%d/%d rnd %08lX",
		                 used ? "; " : "", p->position.x, p->position.y, p->position.z, p->speedForwards, p->someSpeed, (int)p->angleX, (int)p->angleY,
		                 (int)p->angleZ, (unsigned)p->movementState, (int)p->onGround, (int)p->cans, (unsigned)p->tagQuery.tagID, (int)p->tagQuery.found,
		                 (int)p->tagMenuShown, (unsigned long)g_dwRandom);
	return used;
}
void  __cdecl SetPlayerOverlayFlag(CmdArg * args, int flag);
void  __cdecl ScriptFade(CmdArg * args, int flag);
void  EndWindow(int kind);
void  playVoiceLine(UINT voiceLineId);
BOOL  VoiceLinePlaying();
void  playProfKClip(UINT clipID, UINT charID_MAYBE, UINT secondRow);
extern ePLAYERCHARID charIds[32];
// Writes the flags a command sets when its condition holds
#define WriteListenerFlags(cmd) g_SaveData.WriteStateFlags((DWORD *)(cmd)->header.writes.offset.p, (cmd)->header.writes.count)
BOOL __cdecl getSomeController_MAYBE(UINT * out);
BOOL FindPressedController(UINT * out);
UINT __cdecl TeamFlagCount(UINT team);

BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);
void TransformVolume(D3DVECTOR * out, D3DVECTOR * in);
int xyToAngle(float x, float y);
int AngleDiff(int a, int b);
int TurnAngle(int a, int b, int step);
float Approach(float a, float b, float step);

// Address: 0x0004A910
// Starts a mission: stores its chapter, digits and id, and clears the per-player globals and the mission's state
// flags
CMission::CMission(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT chapter, UINT idDigits34, BOOL alwaysFalse)
	: CActBase(lpParent, ActID, ActFlag) {
	someCtorArg = alwaysFalse;
	this->chapter = chapter & 0xFFFF;
	setupProgress = 0;
	this->idDigits34 = idDigits34 & 0xFFFF;
	missionId = (this->chapter << 16) | this->idDigits34;
	nextSwitcherFunction = 0;
	m_dwOnscreenTimerFrames = 0;
	g_lpActMan->SetGlobal(eGLOBAL_NEXTMISSIONDIGITS34, 0xFFFFFFFF);
	UINT i;
	for (i = 109; i <= 140; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)i, 0);
	}
	for (i = 141; i <= 172; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)i, 0);
	}
	for (i = 205; i <= 236; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)i, 0);
	}
	for (UINT i = 0; i < 4; i++) {
		profKModeSettings[i] = 0;
		profKClipsPlayed[i] = 0;
	}
	actNodes = NULL;
	actNodesTail = &actNodes;
	portalsAllocated = NULL;
	planeRegionsAllocated = NULL;
	boxRegionListsAllocated = NULL;
	exitNameRegionsAllocated = NULL;
	racePathListsAllocated = NULL;
	cameraRegionsAllocated = NULL;
	deathWarpsAllocated = NULL;
	teleportersAllocated = NULL;
	challengeRegionListsAllocated = NULL;
	enemyGroupListsAllocated = NULL;
	objectListsAllocated = NULL;
	stationaryCarsListsAllocated = NULL;
	pickupListsAllocated = NULL;
	graffitiSoulsAllocated = NULL;
	tagListActIDs = NULL;
	talkCharactersAllocated = NULL;
	pedestrianListsAllocated = NULL;
	mysteryTapesAllocated = NULL;
	hasPendingLoaderCmd = FALSE;
	showText1Active = 0;
	showText1Ended = 0;
	showText1PageFrames = 0;
	showText1PageCountdown = 0;
	currentShowText1 = NULL;
	showText1Sequencing = 0;
	showText1Delay = 0;
	transmissionActive = 0;
	transmissionEnded = 0;
	transmissionPageFrames = 0;
	transmissionPageCountdown = 0;
	currentShowTransmission = NULL;
	transmissionSequencing = 0;
	transmissionDelay = 0;
	showTextActive = 0;
	showTextEnded = 0;
	showTextPageFrames = 0;
	showTextPageCountdown = 0;
	currentShowText = NULL;
	sequencingMode = 0;
	showTextSequencingDelay = 0;
	nextImmediateCmdIndex = 0;
	pendingWaitFrames = 0;
	pendingWaitCmd = 0;
	memset(&pauseOptions, 0, sizeof(pauseOptions));
	keepStage = 0;
	for (UINT i = 0; i < 32; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CHARID_ALSO_MAYBE + i), 0xFFFFFFFF);
	}
	lastFlagTeam = -1;
	lastBallTeam = -1;
	ballState_MAYBE = 0;
	seatedCount = 0;
	musicIs10 = FALSE;
	playerFieldsSet = 0;
	playerFieldsFrames = 0;
	g_SaveData.ClearStateFlags(0);
	activeController = 0;
}

// Address: 0x0004ABA0
// Queues the mission bin read and goes to state 1
void CMission::InitMssnBin() {
	if (!IsReadPending() && FileQueue(eFILETYPE_MISSIONBIN, missionId)) {
		nextSwitcherFunction = 1;
	}
}

// Address: 0x0004ABD0
// Queues the mission data read and goes to state 4
void CMission::InitMssnDat() {
	if (!IsReadPending() && FileQueue(eFILETYPE_MISSIONDAT, missionId)) {
		nextSwitcherFunction = 4;
	}
}

// Address: 0x0004AC00
// Queues the mark file, or goes on if it's loaded
void CMission::InitMark() {
	if (FileCheck(eFILETYPE_MARKDEFAULT, layout->multipleControllers)) {
		nextSwitcherFunction = 7;
		return;
	}
	if (!IsReadPending() && FileQueue(eFILETYPE_MARKDEFAULT, layout->multipleControllers)) {
		nextSwitcherFunction = 6;
	}
}

// Address: 0x0004AC50
void CMission::WaitMark() {
	if (FileCheck(eFILETYPE_MARKDEFAULT, layout->multipleControllers)) {
		nextSwitcherFunction = 7;
	}
}

// Address: 0x0004AC80
void CMission::InitStage1() {
	if (!IsReadPending() && FileQueue(eFILETYPE_STAGE1, layout->stageId)) {
		nextSwitcherFunction = 0xA;
	}
}

// Address: 0x0004ACB0
void CMission::InitStage2() {
	if (!IsReadPending() && FileQueue(eFILETYPE_STAGE2, layout->stageId)) {
		nextSwitcherFunction = 0xC;
	}
}

// Address: 0x0004ACE0
void CMission::WaitStage2() {
	if (FileCheck(eFILETYPE_STAGE2, layout->stageId)) {
		setupProgress = 2;
		nextSwitcherFunction = 0xD;
	}
}

// Address: 0x0004AD10
// Blocking command 0xE2, part 1: shows the menu overlay on the player's camera and pauses uncovered
void CMission::blockingCmd0xE2_1() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			ShowWindowMenu(camera->textOverlayID_MAYBE, 4);
		}
	}
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextSwitcherFunction = 0x11;
}

// Address: 0x0004AD70
// Blocking command 0xE2, part 2: stores the menu choice in the command's response slot, writes its flags and resumes
void CMission::blockingCmd0xE2_2() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			int choice = MenuSelection_MAYBE(camera->textOverlayID_MAYBE);
			if (choice >= 0) {
				yesNoResponses[currentBlockingCmd->args[0].i] = choice;
				nextSwitcherFunction = returnSwitcherFunction;
				Cmd * cmd = currentBlockingCmd;
				g_SaveData.WriteStateFlags((DWORD *)cmd->header.writes.offset.p, cmd->header.writes.count);
				g_lpActMan->setUncoveredPauseNextFrame(FALSE);
			}
		}
	}
}

// Address: 0x0004AE00
// Game over when the player is dead or lost (movement state 0x15 or 0x16), part 1: starts the music
void CMission::gameOverIfDeadOrLost_1() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			if (player->movementState == 0x15 || player->movementState == 0x16) {
				setMusic(currentBlockingCmd->args[3].i, 0x14);
				nextSwitcherFunction = 0x15;
			}
		}
	}
}

// Address: 0x0004AE70
void CMission::gameOverIfDeadOrLost_2() {
	if (GetMusicState() == 2) {
		nextSwitcherFunction = 0x16;
	}
}

// Address: 0x0004AE90
// Reads the game over menu choice: 0 retries (state 0x63), 1 leaves (0x6B)
void CMission::gameOverIfDeadOrLost_4() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			int choice = MenuSelection_MAYBE(camera->textOverlayID_MAYBE);
			if (choice >= 0) {
				stopAdx1();
				g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p,
					currentBlockingCmd->header.writes.count);
				switch (choice) {
				case 1:
					nextSwitcherFunction = 0x6B;
					break;
				case 0:
					g_lpActMan->SetGlobal((eGLOBAL)0x199, 10);
					nextSwitcherFunction = 0x63;
					break;
				}
			}
		}
	}
}

// Address: 0x0004AF30
// Victory dance, part 1: sends the player to the command's end position, if it has one, and tells it to dance
void CMission::victoryDance_1() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		Cmd * cmd = currentBlockingCmd;
		int player = cmd->args[0].i;
		int index = cmd->args[1].i;
		if (index >= 0) {
			Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[index];
			UINT type = coord->type;
			BOOL hasEnd = type > COORDTYPE_START && type <= COORDTYPE_STARTDEST;
			if (hasEnd) {
				D3DVECTOR * dst = &endPositions[player];
				*dst = coord->endPos;
				state->setAutoskate(dst);
				state->setWillPlayVictoryDance(TRUE);
			}
		}
		state->setSomethingTo1();
	}
	nextSwitcherFunction = 0x19;
}

// Address: 0x0004AFC0
void CMission::victoryDance_2() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		if ((state->state == 0 || state->state == 6) && state->cutsceneActive_MAYBE == 0) {
			nextSwitcherFunction = 0x1A;
		}
	}
}

// Address: 0x0004B010
// Starts the victory music. musicIs10 records whether it's stream 10.
void CMission::victoryDance_3() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[4].i == 10);
	setMusic(cmd->args[4].i, 0);
	nextSwitcherFunction = 0x1B;
}

// Address: 0x0004B050
void CMission::victoryDance_4() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == 2) {
		nextSwitcherFunction = 0x1C;
	}
}

// Address: 0x0004B080
void CMission::PauseForReconnect() {
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	showReconnectNMessage(g_activeController_MAYBE);
	nextSwitcherFunction = 0x21;
}

// Address: 0x0004B0B0
void CMission::EndReconnectPause() {
	if (IsMessageBoxAbsent()) {
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextSwitcherFunction = 0x1F;
	}
}

// Address: 0x0004B0E0
// Shows the command's text in the current language (text slot 1)
void CMission::ShowCommandText() {
	Cmd * cmd = currentBlockingCmd;
	setShowText(1, cmd->args[7].i, cmd->args[8].i, cmd->args[g_Language.Get()].s, 0);
	showText1PageCountdown = showText1PageFrames = 60;
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextSwitcherFunction = 0x23;
}

// Address: 0x0004B140
void CMission::UpdateCommandText() {
	switch (GetWindowState(1)) {
	case 3:
		if (showText1PageFrames > 0) {
			showText1PageFrames--;
			return;
		}
	case 0:
		nextSwitcherFunction = 0x24;
		break;
	case 1:
		if (showText1PageCountdown > 0) {
			showText1PageCountdown--;
			return;
		}
		TurnPage(1);
		showText1PageCountdown = showText1PageFrames;
		break;
	}
}

// Address: 0x0004B1B0
void CMission::StartYesNoChoice1() {
	choiceMade = 0;
	yesNoResponses[0] = -1;
	MakeChoiceBox(&choiceMade, &yesNoResponses[0]);
	nextSwitcherFunction = 0x25;
}

// Address: 0x0004B1E0
void CMission::FinishYesNoChoice1() {
	if (choiceMade != 0) {
		TurnPage(1);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextSwitcherFunction = returnSwitcherFunction;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags((DWORD *)cmd->header.writes.offset.p, cmd->header.writes.count);
	}
}

// Address: 0x0004B230
void CMission::ShowTextWindow0() {
	Cmd * cmd = currentBlockingCmd;
	yesNoResponses[0] = -1;
	setShowText(0, cmd->args[7].i, cmd->args[8].i, cmd->args[g_Language.Get()].s, 0);
	transmissionPageCountdown = transmissionPageFrames = 60;
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextSwitcherFunction = 0x27;
}

// Address: 0x0004B290
void CMission::WaitTextWindow0() {
	switch (GetWindowState(0)) {
	case 3:
		if (transmissionPageFrames > 0) {
			transmissionPageFrames--;
			return;
		}
	case 0:
		nextSwitcherFunction = 0x28;
		break;
	case 1:
		if (transmissionPageCountdown > 0) {
			transmissionPageCountdown--;
			return;
		}
		TurnPage(0);
		transmissionPageCountdown = transmissionPageFrames;
		break;
	}
}

// Address: 0x0004B300
void CMission::StartYesNoChoice0() {
	choiceMade = 0;
	yesNoResponses[0] = -1;
	MakeChoiceBox(&choiceMade, &yesNoResponses[0]);
	nextSwitcherFunction = 0x29;
}

// Address: 0x0004B330
void CMission::FinishYesNoChoice0() {
	if (choiceMade != 0) {
		TurnPage(0);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextSwitcherFunction = returnSwitcherFunction;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags((DWORD *)cmd->header.writes.offset.p, cmd->header.writes.count);
	}
}

// Address: 0x0004B380
void CMission::ShowTextWindow2() {
	Cmd * cmd = currentBlockingCmd;
	yesNoResponses[0] = -1;
	setShowText(2, 0, cmd->args[7].i, cmd->args[g_Language.Get()].s, 0);
	showTextPageCountdown = showTextPageFrames = 60;
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextSwitcherFunction = 0x2B;
}

// Address: 0x0004B3E0
void CMission::WaitTextWindow2() {
	switch (GetWindowState(2)) {
	case 3:
		if (showTextPageFrames > 0) {
			showTextPageFrames--;
			return;
		}
	case 0:
		nextSwitcherFunction = 0x2C;
		break;
	case 1:
		if (showTextPageCountdown > 0) {
			showTextPageCountdown--;
			return;
		}
		TurnPage(2);
		showTextPageCountdown = showTextPageFrames;
		break;
	}
}

// Address: 0x0004B450
void CMission::StartYesNoChoice2() {
	choiceMade = 0;
	yesNoResponses[0] = -1;
	MakeChoiceBox(&choiceMade, &yesNoResponses[0]);
	nextSwitcherFunction = 0x2D;
}

// Address: 0x0004B480
void CMission::FinishYesNoChoice2() {
	if (choiceMade != 0) {
		TurnPage(2);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextSwitcherFunction = returnSwitcherFunction;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags((DWORD *)cmd->header.writes.offset.p, cmd->header.writes.count);
	}
}

// Address: 0x0004B4D0
void CMission::GoToState2F() {
	nextSwitcherFunction = 0x2F;
}

// Address: 0x0004B4E0
void CMission::GoToState30() {
	nextSwitcherFunction = 0x30;
}

// Address: 0x0004B4F0
void CMission::EndEffects() {
	EndAllEffects();
	nextSwitcherFunction = 0x31;
}

// Address: 0x0004B510
void CMission::StartCountdown() {
	frameCountdown = 180;
	nextSwitcherFunction = 0x33;
}

// Address: 0x0004B530
void CMission::WaitCountdown() {
	if (--frameCountdown == 0) {
		nextSwitcherFunction = 0x34;
	}
}

// Address: 0x0004B540
void CMission::StartMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 0x14);
	nextSwitcherFunction = 0x35;
}

// Address: 0x0004B580
void CMission::WaitForMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == 2) {
		nextSwitcherFunction = 0x36;
	}
}

// Address: 0x0004B5B0
// Creates the cop spawn view for the command's cop spawn camera (0x40 bytes each in the bin)
void CMission::MakeCopSpawnView() {
	copSpawnViewActID = createCopSpawnView(this,
		&((CopSpawnData *)layout->copSpawnCameras.offset.p)[currentBlockingCmd->args[0].i]);
	nextSwitcherFunction = 0x39;
}

// Address: 0x0004B5F0
void CMission::FadeToBlack() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	nextSwitcherFunction = 0x3B;
}

// Address: 0x0004B610
void CMission::setPauseOpts_2() {
	if (uncoveredPauseClosed_MAYBE()) {
		nextSwitcherFunction = returnSwitcherFunction;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags((DWORD *)cmd->header.writes.offset.p, cmd->header.writes.count);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
	}
}

// Address: 0x0004B650
void CMission::ShowRoboyMenu() {
	g_SaveData.SetReturnMissionNo(0);
	g_SaveData.SetSpawnPosIndex(0);
	g_lpTagManager.updateSaveDataTagState();
	CmdArg overlay;
	overlay.i = eOVERLAY2_ROBOYMENU;
	showOverlay2(&overlay);
	nextSwitcherFunction = 0x41;
}

// Address: 0x0004B6A0
// Ranks the players by PlayerFlagCount when each one is on a different team. The best score gets rank 1. Then sends
// the players in state 0 along the command's path and shows overlay 0x11 on the first camera. Original bug kept: the
// first loop stores the index j instead of the team.
void CMission::RankByFlags() {
	UINT scores[4];
	UINT playerCount = 0;
	UINT teamCount = 0;
	UINT i, j;
	for (i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_SOMEPLAYERSTATE_MIN + i));
		if (state) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player) {
				playerCount++;
				for (j = 0; j < teamCount; j++) {
					if (scores[j] == (UINT)player->team) {
						break;
					}
				}
				if (j >= teamCount) {
					scores[teamCount] = j;
					teamCount++;
				}
			}
		}
	}
	for (i = 0; i < 4; i++) {
		scores[i] = 0;
	}
	for (i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_SOMEPLAYERSTATE_MIN + i));
		if (state) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player && player->movementState != 0x15) {
				scores[player->team] += PlayerFlagCount(player->controllerIndex);
			}
		}
	}
	if (teamCount == playerCount) {
		UINT rank = 1;
		int best;
		UINT used = 0;
		UINT ranked[4];
		for (i = 0; i < 4; i++) {
			UINT firstRank = rank;
			best = -1;
			for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != 0x15) {
						int score = scores[player->team];
						if (best < score) {
							for (j = 0; j < used; j++) {
								if (ranked[j] == (UINT)score) {
									break;
								}
							}
							if (j >= used) {
								best = score;
							}
						}
					}
				}
			}
			if (best >= 0) {
				ranked[used] = best;
				used++;
			}
			for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != 0x15) {
						if (firstRank == 1 && best <= 0) {
							continue;
						}
						if ((int)scores[player->team] == best) {
							player->rank = firstRank;
							rank++;
						}
					}
				}
			}
		}
	}
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state && state->state == 0) {
			if (g_lpActMan->GetAction(state->childActID)) {
				UINT index = state->controllerIndex;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
				SomePerPlayerObjMember * member = &perPlayer[index];
				*member = child->perPlayer[index];
				void * path = &((BinPlayerPath *)layout->playerPaths.offset.p)[currentBlockingCmd->args[2].i];
				member->state = 4;
				member->inputRecord = NULL;
				member->path = path;
				child->perPlayer[index] = *member;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + index), member);
				g_lpActMan->SetGlobal((eGLOBAL)(205 + index), 1);
			}
		}
	}
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera) {
				Clear(camera->textOverlayID_MAYBE, 0x11);
				break;
			}
		}
	}
	frameCountdown = 180;
	nextSwitcherFunction = 0x43;
}

// Address: 0x0004B9D0
void CMission::WaitCountdown2() {
	if (--frameCountdown == 0) {
		nextSwitcherFunction = 0x44;
	}
}

// Address: 0x0004B9E0
void CMission::StartMusic2() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 0x14);
	nextSwitcherFunction = 0x45;
}

// Address: 0x0004BA20
void CMission::WaitForMusic2() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == 2) {
		nextSwitcherFunction = 0x46;
	}
}

// Address: 0x0004BA50
void CMission::WaitCountdown3() {
	if (--frameCountdown == 0) {
		nextSwitcherFunction = 0x4A;
	}
}

// Address: 0x0004BA60
void CMission::StartMusic3() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 0x14);
	nextSwitcherFunction = 0x4B;
}

// Address: 0x0004BAA0
void CMission::WaitForMusic3() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == 2) {
		nextSwitcherFunction = 0x4C;
	}
}

// Address: 0x0004BAD0
void CMission::StartMusic4() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[2].i == 10);
	setMusic(cmd->args[2].i, 0x14);
	nextSwitcherFunction = 0x4F;
}

// Address: 0x0004BB10
void CMission::WaitForMusic4() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == 2) {
		nextSwitcherFunction = 0x50;
	}
}

// Address: 0x0004BB40
// Like RankByFlags, but by tag count. Shows overlay 0x10 unless the onscreen timer runs.
void CMission::RankByTags() {
	UINT scores[4];
	UINT playerCount = 0;
	UINT teamCount = 0;
	UINT i, j;
	for (i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_SOMEPLAYERSTATE_MIN + i));
		if (state) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player) {
				playerCount++;
				for (j = 0; j < teamCount; j++) {
					if (scores[j] == (UINT)player->team) {
						break;
					}
				}
				if (j >= teamCount) {
					scores[teamCount] = j;
					teamCount++;
				}
			}
		}
	}
	for (i = 0; i < 4; i++) {
		scores[i] = 0;
	}
	for (i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_SOMEPLAYERSTATE_MIN + i));
		if (state) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player && player->movementState != 0x15) {
				scores[player->team] += g_lpTagManager.countTagsByPlayer(player->controllerIndex, 0);
			}
		}
	}
	if (teamCount == playerCount) {
		UINT rank = 1;
		int best;
		UINT used = 0;
		UINT ranked[4];
		for (i = 0; i < 4; i++) {
			UINT firstRank = rank;
			best = -1;
			for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != 0x15) {
						int score = scores[player->team];
						if (best < score) {
							for (j = 0; j < used; j++) {
								if (ranked[j] == (UINT)score) {
									break;
								}
							}
							if (j >= used) {
								best = score;
							}
						}
					}
				}
			}
			if (best >= 0) {
				ranked[used] = best;
				used++;
			}
			for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != 0x15) {
						if (firstRank == 1 && best <= 0) {
							continue;
						}
						if ((int)scores[player->team] == best) {
							player->rank = firstRank;
							rank++;
						}
					}
				}
			}
		}
	}
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state && state->state == 0) {
			if (g_lpActMan->GetAction(state->childActID)) {
				UINT index = state->controllerIndex;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
				SomePerPlayerObjMember * member = &perPlayer[index];
				*member = child->perPlayer[index];
				void * path = &((BinPlayerPath *)layout->playerPaths.offset.p)[currentBlockingCmd->args[2].i];
				member->state = 4;
				member->inputRecord = NULL;
				member->path = path;
				child->perPlayer[index] = *member;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + index), member);
				g_lpActMan->SetGlobal((eGLOBAL)(205 + index), 1);
			}
		}
	}
	if (m_dwOnscreenTimerFrames == 0) {
		for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
			if (state) {
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera) {
					Clear(camera->textOverlayID_MAYBE, 0x10);
					break;
				}
			}
		}
	}
	frameCountdown = 180;
	nextSwitcherFunction = 0x53;
}

// Address: 0x0004BE80
void CMission::WaitCountdown4() {
	if (--frameCountdown == 0) {
		nextSwitcherFunction = 0x54;
	}
}

// Address: 0x0004BE90
void CMission::StartMusic5() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 0x14);
	nextSwitcherFunction = 0x55;
}

// Address: 0x0004BED0
void CMission::WaitForMusic5() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == 2) {
		nextSwitcherFunction = 0x56;
	}
}

// Address: 0x0004BF00
void CMission::endTestRun_1() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[2].i == 10);
	setMusic(cmd->args[2].i, 0x14);
	nextSwitcherFunction = 0x59;
}

// Address: 0x0004BF40
void CMission::endTestRun_2() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == 2) {
		nextSwitcherFunction = 0x5A;
	}
}

// Address: 0x0004BF70
// End of a test run: copies player 0's block into includesPosAndAngles with state 0xA and the command's end position,
// publishes it as global 0x6D and hands the onscreen timer to player 0
void CMission::endTestRun_3() {
	int coordIndex = currentBlockingCmd->args[0].i;
	CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
	includesPosAndAngles = child->perPlayer[0];
	if (coordIndex >= 0) {
		Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
		SomePerPlayerObjMember * member = &includesPosAndAngles;
		member->state = 0xA;
		vCopy(&member->startPosMaybe, &coord->startPos);
		vCopy(&member->startAngleX, coord->startAngles);
	}
	g_lpActMan->SetGlobalPointer(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER, &includesPosAndAngles);
	g_lpActMan->SetGlobal(eGLOBAL_ENDPOS, 0);
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->m_dwSomeOnscreenTimerTimestamp_MAYBE = m_dwOnscreenTimerFrames;
		}
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			Clear(camera->textOverlayID_MAYBE, currentBlockingCmd->args[1].i);
		}
	}
	EndAllEffects();
	nextSwitcherFunction = 0x5B;
}

// Address: 0x0004C070
void CMission::waitForSomePlayerState() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		if ((state->state == 0 || state->state == 6) && state->cutsceneActive_MAYBE == 0) {
			nextSwitcherFunction = returnSwitcherFunction;
		}
	}
}

// Address: 0x0004C0C0
void CMission::exitNextChapter_chap9() {
	if (getSomeUnknownAllocated_0x6Field() && this != NULL) {
		SetDelete(this);
		SetDeleteChild(m_lpChild);
	}
}

// Address: 0x0004C0F0
void CMission::OpenUncoveredPause() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	CreateUncoveredPause(this);
	nextSwitcherFunction = 0x6A;
}

// Address: 0x0004C120
void CMission::WaitUncoveredPauseClosed() {
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1A1) != 0) {
		if (g_lpActMan->GetGlobal((eGLOBAL)0x19C) != 0) {
			g_lpActMan->SetGlobal((eGLOBAL)0x199, 0x38);
			nextSwitcherFunction = 0x63;
		} else if (g_lpActMan->GetGlobal((eGLOBAL)0x19D) != 0) {
			g_lpActMan->SetGlobal((eGLOBAL)0x199, 10);
			nextSwitcherFunction = 0x63;
		} else {
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			nextSwitcherFunction = 0x6B;
		}
	}
}

// Address: 0x00051630
// Frees the pending load and the mission's objects, then the stage and mission resources unless the next mission
// needs them
CMission::~CMission() {
	HostLog("mission %x ends; the next %x", missionId, nextMission() ? nextMission()->missionId : 0xFFFFFFFF);
	HostMissionEnded(this);   // its file may be freed from here on
	if (hasPendingLoaderCmd != 0) {
		freeCurrentFile();
	}
	FreeBinData();
	g_stageRegions.setFirstMember(NULL);
	CMissionObjectManager * child = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
	if (child != NULL) {
		child->FreeSingletons();
	}
	EndAllEffects();
	ClearSoundSources();
	if (g_lpActMan->GetGlobal((eGLOBAL)0xB) == 0) {
		CMission * next = nextMission();
		if (next != NULL) {
			if (next->stageId != stageId) {
				g_ResourceManager.FreeResource((eRESTYPE)3, stageId);
			}
			if (next->missionId != missionId) {
				g_ResourceManager.FreeResource((eRESTYPE)0, missionId);
				g_ResourceManager.FreeResource((eRESTYPE)0x1D, missionId);
			}
			if (next->setupProgress == 1) {
				next->nextSwitcherFunction = 3;
			}
		} else {
			if (keepStage == 0) {
				g_ResourceManager.FreeResource((eRESTYPE)3, stageId);
			}
			g_ResourceManager.FreeResource((eRESTYPE)0, missionId);
			g_ResourceManager.FreeResource((eRESTYPE)0x1D, missionId);
		}
	}
}

// Address: 0x00051780
// Finishes the setup from the bin. With loadBin, first loads the bin and the stage file and lists the resources whose
// conditions hold and whose character is unlocked (character -1 means every character in play). In setup step 2,
// allocates the tables of live actions and makes the stage objects manager.
UINT CMission::setupFromBin(BOOL loadBin) {
	// Address: 0x001FA0E0
	static UINT g_profKModeSettings[13][4] = { { 0, 0, 0, 0 }, { 0x200, 0x3ff, 0, 0 }, { 0, 0xe0, 0, 0 }, { 0xa9, 0xe0, 0, 0 }, { 0x148, 0xe0, 0, 0 }, { 0xe, 0xe0, 0, 0 }, { 0x10, 0xe0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0x3908 }, { 0, 0, 0, 0x489 }, { 0, 0, 0, 0x268 }, { 0, 0, 0, 0x18 }, { 0, 0, 0, 0xe } };
	if (loadBin != 0) {
		layout = (MissionBin *)FileGet(eFILETYPE_MISSIONBIN, missionId, 0, 0);
		HostMissionFile(this, layout, missionId);
		NetDoorsMission(layout, missionId);
		stageId = layout->stageId;
		stageFile = FileGet(eFILETYPE_STAGE1, layout->stageId, 0, 0);
		NetDoorsStage((StageBin *)stageFile, missionId);
		resources = (Resource *)operator new((layout->resources.count + 9) * sizeof(Resource));
		resourceCnt = 0;
		for (UINT i = 0; i < layout->resources.count; i++) {
			Resource * res = (Resource *)layout->resources.offset.p + i;
			if (g_SaveData.CheckFlagConditions((DWORD *)res->conditions.offset.p, ((Resource *)layout->resources.offset.p)[i].conditions.count)) {
				res = (Resource *)layout->resources.offset.p + i;
				BOOL unlocked = TRUE;
				if (res->resType == 2 && (res->dwResId & 0x80000000) != 0 && res->dwResId != 0xFFFFFFFF) {
					unlocked = g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)(res->dwResId & 0xFF));
				}
				if (unlocked) {
					if (((Resource *)layout->resources.offset.p)[i].resType == 2 && ((Resource *)layout->resources.offset.p)[i].dwResId == 0xFFFFFFFF) {
						ePLAYERCHARID chars[9];
						UINT n = populateSomeCharIdArray(chars);
						for (UINT k = 0; k < n; k++) {
							resources[resourceCnt].resType = (eRESTYPE)2;
							resources[resourceCnt].dwResId = chars[k];
							resourceCnt++;
						}
					} else {
						resources[resourceCnt].resType = ((Resource *)layout->resources.offset.p)[i].resType;
						resources[resourceCnt].dwResId = ((Resource *)layout->resources.offset.p + i)->dwResId & 0xFFFF;
						resourceCnt++;
					}
					Resource * done = (Resource *)layout->resources.offset.p + i;
					g_SaveData.WriteStateFlags((DWORD *)done->writes.offset.p, done->writes.count);
				}
			}
		}
		setupProgress = 2;
	}
	if (setupProgress == 2) {
		setupProgress = 3;
		nextSwitcherFunction = 0xE;
		SetGameFlags();
		SetManagerKinds(~layout->missionFlags[1], 0);
		SetManagerKinds(layout->missionFlags[1], 1);
		void * table;
		if (layout->portals_MAYBE.count > 0) {
			table = operator new(layout->portals_MAYBE.count * sizeof(*portalsAllocated));
			portalsAllocated = (Portal * __ptr32 *)table;
			memset(table, 0, layout->portals_MAYBE.count * sizeof(*portalsAllocated));
			for (UINT i = 0; i < layout->portals_MAYBE.count; i++) {
				portalsAllocated[i] = g_PortalManager.AddPortal(&((RaceSectionSource *)layout->portals_MAYBE.offset.p)[i],
					&((RaceSectionSource *)layout->portals_MAYBE.offset.p)[i].position);
			}
		}
		if (layout->planeRegions.count > 0) {
			table = operator new(layout->planeRegions.count * sizeof(*planeRegionsAllocated));
			planeRegionsAllocated = (PlaneRegion * __ptr32 *)table;
			memset(table, 0, layout->planeRegions.count * sizeof(*planeRegionsAllocated));
		}
		if (layout->boxRegionLists.count > 0) {
			table = operator new(layout->boxRegionLists.count * sizeof(*boxRegionListsAllocated));
			boxRegionListsAllocated = (BoxArea * __ptr32 *)table;
			memset(table, 0, layout->boxRegionLists.count * sizeof(*boxRegionListsAllocated));
		}
		if (layout->exitNameRegions.count > 0) {
			table = operator new(layout->exitNameRegions.count * sizeof(*exitNameRegionsAllocated));
			exitNameRegionsAllocated = (void * __ptr32 *)table;
			memset(table, 0, layout->exitNameRegions.count * sizeof(*exitNameRegionsAllocated));
		}
		if (layout->racePathLists.count > 0) {
			table = operator new(layout->racePathLists.count * sizeof(*racePathListsAllocated));
			racePathListsAllocated = (RacePath * __ptr32 *)table;
			memset(table, 0, layout->racePathLists.count * sizeof(*racePathListsAllocated));
		}
		if (layout->cameraRegions.count > 0) {
			table = operator new(layout->cameraRegions.count * sizeof(*cameraRegionsAllocated));
			cameraRegionsAllocated = (CameraRegion * __ptr32 *)table;
			memset(table, 0, layout->cameraRegions.count * sizeof(*cameraRegionsAllocated));
		}
		if (layout->deathWarps.count > 0) {
			table = operator new(layout->deathWarps.count * sizeof(*deathWarpsAllocated));
			deathWarpsAllocated = (DeathWarp * __ptr32 *)table;
			memset(table, 0, layout->deathWarps.count * sizeof(*deathWarpsAllocated));
		}
		if (layout->teleporters.count > 0) {
			table = operator new(layout->teleporters.count * sizeof(*teleportersAllocated));
			teleportersAllocated = (Teleporter * __ptr32 *)table;
			memset(table, 0, layout->teleporters.count * sizeof(*teleportersAllocated));
		}
		if (layout->challengeRegionLists.count != 0) {
			table = operator new(layout->challengeRegionLists.count * sizeof(*challengeRegionListsAllocated));
			challengeRegionListsAllocated = (ChallengeRegion * __ptr32 *)table;
			memset(table, 0, layout->challengeRegionLists.count * sizeof(*challengeRegionListsAllocated));
		}
		if (layout->enemyGroupLists_MAYBE.count != 0) {
			table = operator new(layout->enemyGroupLists_MAYBE.count * sizeof(ActIdList));
			enemyGroupListsAllocated = (ActIdList *)table;
			memset(table, 0, layout->enemyGroupLists_MAYBE.count * sizeof(ActIdList));
		}
		if (layout->objectLists.count != 0) {
			table = operator new(layout->objectLists.count * sizeof(ActIdList));
			objectListsAllocated = (ActIdList *)table;
			memset(table, 0, layout->objectLists.count * sizeof(ActIdList));
		}
		if (layout->stationaryCarsLists.count != 0) {
			table = operator new(layout->stationaryCarsLists.count * sizeof(ActIdList));
			stationaryCarsListsAllocated = (ActIdList *)table;
			memset(table, 0, layout->stationaryCarsLists.count * sizeof(ActIdList));
		}
		if (layout->pickupLists.count != 0) {
			table = operator new(layout->pickupLists.count * sizeof(DWORD));
			pickupListsAllocated = (DWORD *)table;
			memset(table, 0, layout->pickupLists.count * sizeof(DWORD));
		}
		if (layout->graffitiSouls.count != 0) {
			table = operator new(layout->graffitiSouls.count * sizeof(DWORD));
			graffitiSoulsAllocated = (DWORD *)table;
			memset(table, 0, layout->graffitiSouls.count * sizeof(DWORD));
		}
		if (layout->tagLists.count != 0) {
			table = operator new(layout->tagLists.count * sizeof(eACTID));
			tagListActIDs = (eACTID *)table;
			memset(table, 0, layout->tagLists.count * sizeof(eACTID));
		}
		if (layout->talkCharacters.count != 0) {
			table = operator new(layout->talkCharacters.count * sizeof(eACTID));
			talkCharactersAllocated = (eACTID *)table;
			memset(table, 0, layout->talkCharacters.count * sizeof(eACTID));
		}
		if (layout->pedestrianLists.count != 0) {
			table = operator new(layout->pedestrianLists.count * sizeof(DWORD));
			pedestrianListsAllocated = (DWORD *)table;
			memset(table, 0, layout->pedestrianLists.count * sizeof(DWORD));
		}
		if (layout->mysteryTapes.count != 0) {
			table = operator new(layout->mysteryTapes.count * sizeof(DWORD));
			mysteryTapesAllocated = (DWORD *)table;
			memset(table, 0, layout->mysteryTapes.count * sizeof(DWORD));
		}
		g_lpActMan->SetGlobal((eGLOBAL)0x19F, layout->global19FValue_MAYBE);
		g_lpActMan->SetGlobal(eGLOBAL_EXITMISSION_MAYBE, 0);
		((StageBin *)stageFile)->SetExtraTextures();
		g_CarriedBall.Reset();
		new CStageObjectManager(this, eACTID_STAGEOBJECTMANAGER, (eACTFLAG)0, -1);
		UINT * dst = profKModeSettings;
		dst[0] = g_profKModeSettings[layout->professorKMode][0];
		dst[1] = g_profKModeSettings[layout->professorKMode][1];
		dst[2] = g_profKModeSettings[layout->professorKMode][2];
		dst[3] = g_profKModeSettings[layout->professorKMode][3];
		charIdsInPlayCnt = 0;
		TearDown();
		SetFadeEndColour(0, (1.0f / 60.0f));
		g_lpActMan->SetGlobal((eGLOBAL)10, 0);
	}
	return setupProgress;
}

// Address: 0x00051FC0
// Runs the current state, then draws the texts
void CMission::Exec0Default() {
	playerFieldsSet = 0;
	if (playerFieldsFrames > 0) {
		setManyPlayerStateFieldsToOne();
		playerFieldsFrames--;
	}
	if (nextSwitcherFunction < 0x77) {
		SwitcherMethod method = fMissionDefaultMethods[nextSwitcherFunction];
		if (method != NULL) {
			(this->*method)();
		}
		DrawTextForFrame();
	}
}

// Address: 0x00052010
// Runs the current state without drawing the texts
void CMission::Exec0Event() {
	playerFieldsSet = 0;
	if (playerFieldsFrames > 0) {
		setManyPlayerStateFieldsToOne();
		playerFieldsFrames--;
	}
	if (nextSwitcherFunction < 0x77) {
		SwitcherMethod method = fMissionEventMethods[nextSwitcherFunction];
		if (method != NULL) {
			(this->*method)();
		}
	}
}

// Address: 0x00052050
void CMission::Exec0CoveredPause() {
	playerFieldsSet = 0;
	if (playerFieldsFrames > 0) {
		setManyPlayerStateFieldsToOne();
		playerFieldsFrames--;
	}
	if (nextSwitcherFunction < 0x77) {
		SwitcherMethod method = fMissionCoveredPauseMethods[nextSwitcherFunction];
		if (method != NULL) {
			(this->*method)();
		}
	}
}

// Address: 0x00052090
void CMission::Exec0UncoveredPause() {
	playerFieldsSet = 0;
	if (playerFieldsFrames > 0) {
		setManyPlayerStateFieldsToOne();
		playerFieldsFrames--;
	}
	if (nextSwitcherFunction < 0x77) {
		SwitcherMethod method = fMissionUncoveredPauseMethods[nextSwitcherFunction];
		if (method != NULL) {
			(this->*method)();
		}
	}
}

// Address: 0x000520D0
// State 1: once the mission bin is loaded, registers it and goes to state 3, or 2 if someCtorArg is set
void CMission::WaitMssnBin() {
	if (FileCheck(eFILETYPE_MISSIONBIN, missionId)) {
		g_ResourceManager.CreateResource((eRESTYPE)0, missionId);
		layout = (MissionBin *)FileGet(eFILETYPE_MISSIONBIN, missionId, 0, 0);
		HostMissionFile(this, layout, missionId);
		NetDoorsMission(layout, missionId);
		stageId = layout->stageId;
		setupProgress = 1;
		nextSwitcherFunction = (someCtorArg != 0) ? 2 : 3;
	}
}

// Address: 0x00052150
// State 4: registers the mission data once it's loaded
void CMission::WaitMssnDat() {
	if (FileCheck(eFILETYPE_MISSIONDAT, missionId)) {
		g_ResourceManager.CreateResource((eRESTYPE)0x1D, missionId);
		nextSwitcherFunction = 5;
	}
}

// Address: 0x000521B0
// State 7: lists the bin's resources, as setupFromBin does, for the resource manager
void CMission::ReadResourceList() {
	resources = (Resource *)operator new((layout->resources.count + 9) * sizeof(Resource));
	resourceCnt = 0;
	for (UINT i = 0; i < layout->resources.count; i++) {
		Resource * res = (Resource *)layout->resources.offset.p + i;
		if (g_SaveData.CheckFlagConditions((DWORD *)res->conditions.offset.p, ((Resource *)layout->resources.offset.p)[i].conditions.count)) {
			res = (Resource *)layout->resources.offset.p + i;
			BOOL unlocked = TRUE;
			if (res->resType == 2 && (res->dwResId & 0x80000000) != 0 && res->dwResId != 0xFFFFFFFF) {
				unlocked = g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)(res->dwResId & 0xFF));
			}
			if (unlocked) {
				if (((Resource *)layout->resources.offset.p)[i].resType == 2 && ((Resource *)layout->resources.offset.p)[i].dwResId == 0xFFFFFFFF) {
					ePLAYERCHARID chars[9];
					UINT n = populateSomeCharIdArray(chars);
					for (UINT k = 0; k < n; k++) {
						resources[resourceCnt].resType = (eRESTYPE)2;
						resources[resourceCnt].dwResId = chars[k];
						resourceCnt++;
					}
				} else {
					resources[resourceCnt].resType = ((Resource *)layout->resources.offset.p)[i].resType;
					resources[resourceCnt].dwResId = ((Resource *)layout->resources.offset.p + i)->dwResId & 0xFFFF;
					resourceCnt++;
				}
				Resource * done = (Resource *)layout->resources.offset.p + i;
				g_SaveData.WriteStateFlags((DWORD *)done->writes.offset.p, done->writes.count);
			}
		}
	}
	g_ResourceManager.FreeUnusedResources(resources, resourceCnt);
	resourcePendingIndex = 0;
	resourceLoading = 0;
	nextSwitcherFunction = 8;
}

// Address: 0x00052350
// State 8: loads the listed resources one at a time, skipping the ones already loaded. resourceLoading is set while
// one loads.
void CMission::LoadResources() {
	if (resourceLoading != 0) {
		if (FileCheck((eFILETYPE)resources[resourcePendingIndex].resType, resources[resourcePendingIndex].dwResId)) {
			DWORD id = resources[resourcePendingIndex].dwResId;
			eRESTYPE type = resources[resourcePendingIndex].resType;
			g_ResourceManager.CreateResource(type, id);
			resourcePendingIndex++;
			resourceLoading = 0;
		}
		if (resourceLoading != 0) {
			return;
		}
	}
	while (resourcePendingIndex < resourceCnt) {
		ResourceNode * node;
		for (node = g_ResourceManager.m_lpFront; node != NULL; node = node->lpNext) {
			if (node->resType == resources[resourcePendingIndex].resType && node->dwResId == resources[resourcePendingIndex].dwResId) {
				break;
			}
		}
		if (node == NULL) {
			break;
		}
		resourcePendingIndex++;
	}
	if (resourcePendingIndex < resourceCnt) {
		if (IsReadPending()) {
			return;
		}
		if (!FileQueue((eFILETYPE)resources[resourcePendingIndex].resType, resources[resourcePendingIndex].dwResId)) {
			return;
		}
		resourceLoading = 1;
		return;
	}
	nextSwitcherFunction = 9;
}

// Address: 0x00052460
// State 10: registers the stage file once it's loaded
void CMission::WaitStage1() {
	if (FileCheck(eFILETYPE_STAGE1, layout->stageId)) {
		g_ResourceManager.CreateResource((eRESTYPE)3, layout->stageId);
		stageFile = FileGet(eFILETYPE_STAGE1, layout->stageId, 0, 0);
		NetDoorsStage((StageBin *)stageFile, missionId);
		nextSwitcherFunction = 0xB;
	}
}

// Address: 0x000524E0
// Plays the command's event (id 0x1DDB) and waits for it in state 0x13
void CMission::playEvent_1() {
	new Event(this, eACTID_EVENT, (eACTFLAG)0x20, currentBlockingCmd->args[0].i);
	setManyPlayerStateFieldsToOne();
	nextSwitcherFunction = 0x13;
}

// Address: 0x00052560
// The event is over: writes the command's flags, frees the event file and returns to the saved state
void CMission::playEvent_2() {
	g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p, currentBlockingCmd->header.writes.count);
	g_ResourceManager.FreeResource((eRESTYPE)9, currentBlockingCmd->args[0].i);
	setManyPlayerStateFieldsToOne();
	nextSwitcherFunction = returnSwitcherFunction;
}

// Address: 0x000525B0
// Game over screen: hands the timer to the player, shows the overlay and drops the mission's actions (state 0x17)
void CMission::gameOverIfDeadOrLost_3() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->m_dwSomeOnscreenTimerTimestamp_MAYBE = m_dwOnscreenTimerFrames;
		}
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			ShowWindowMenu(camera->textOverlayID_MAYBE, currentBlockingCmd->args[1].i);
		}
	}
	FreeBinData();
	EndAllEffects();
	setDeleteSomePlayerStates();
	nextSwitcherFunction = 0x17;
}

// Address: 0x00052640
// Victory dance, last step: gives the player the destination in argument 1 and the onscreen timer, and shows the
// overlay
void CMission::victoryDance_5() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		int coordIndex = currentBlockingCmd->args[1].i;
		int slot = currentBlockingCmd->args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &includesPosAndAngles + slot;
		*member = child->perPlayer[slot];
		if (coordIndex >= 0) {
			Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
			member->state = 0xA;
			vCopy(&member->startPosMaybe, &coord->startPos);
			vCopy(&member->startAngleX, coord->startAngles);
		}
		g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->m_dwSomeOnscreenTimerTimestamp_MAYBE = m_dwOnscreenTimerFrames;
		}
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			Clear(camera->textOverlayID_MAYBE, currentBlockingCmd->args[2].i);
		}
	}
	EndAllEffects();
	setDeleteSomePlayerStates();
	nextSwitcherFunction = 0x1d;
}

// Address: 0x00052780
// Talk event, step 1: resets globals 0x193-0x197, turns the first player and the talk character to each other and
// starts the event (id 0x1DDE). Waits in state 0x1F.
void CMission::playTalkEvent_1() {
	ClearGameFlags();
	SetManagerKinds(0xFFFFFFFF, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0x193, 0xFFFFFFFF);
	g_lpActMan->SetGlobal((eGLOBAL)0x194, 0xFFFFFFFF);
	g_lpActMan->SetGlobal((eGLOBAL)0x195, 0xFFFFFFFF);
	g_lpActMan->SetGlobal((eGLOBAL)0x196, 0xFFFFFFFF);
	g_lpActMan->SetGlobal((eGLOBAL)0x197, 0);
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			TalkCharLive * talk = (TalkCharLive *)g_lpActMan->GetAction(
				talkCharactersAllocated[currentBlockingCmd->args[1].i]);
			if (talk != NULL) {
				talk->StartTalk(&player->position);
			}
		}
		D3DVECTOR translation;
		PushMatrix();
		LoadMatrix((float *)((TalkCharacter *)layout->talkCharacters.offset.p)[currentBlockingCmd->args[1].i].matrix);
		TransformVertex(&translation.x, NULL);
		PopMatrix();
		state->TurnTowards(&translation, 7, 0);
	}
	new CTalkEvent(this, eACTID_TALKEVENT, (eACTFLAG)0x10, currentBlockingCmd->args[0].i,
		((TalkCharacter *)layout->talkCharacters.offset.p)[currentBlockingCmd->args[1].i].event,
		(float *)((TalkCharacter *)layout->talkCharacters.offset.p)[currentBlockingCmd->args[1].i].matrix,
		yesNoResponses);
	OpenBars(0);
	setManyPlayerStateFieldsToOne();
	playerFieldsFrames = 2;
	nextSwitcherFunction = 0x1F;
}

// Address: 0x00052950
// Talk event, step 2: goes to state 0x20 if a player's pad is gone, or ends the talk once the event is gone
void CMission::playTalkEvent_2() {
	UINT controller;
	if (getSomeController_MAYBE(&controller) && playerFieldsSet == 0) {
		g_activeController_MAYBE = controller;
		nextSwitcherFunction = 0x20;
		return;
	}
	if (g_lpActMan->GetAction(eACTID_TALKEVENT) == NULL) {
		g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p, currentBlockingCmd->header.writes.count);
		nextSwitcherFunction = returnSwitcherFunction;
		TalkCharLive * talk = (TalkCharLive *)g_lpActMan->GetAction(
			talkCharactersAllocated[currentBlockingCmd->args[1].i]);
		if (talk != NULL) {
			talk->StopTalk();
		}
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
		if (state != NULL) {
			state->ResetState();
		}
		SetGameFlags();
		SetManagerKinds(~layout->missionFlags[1], 0);
		SetManagerKinds(layout->missionFlags[1], 1);
		setManyPlayerStateFieldsToOne();
		playerFieldsFrames = 1;
		CloseBars(0);
	}
}

// Address: 0x00052A50
// Results, step 1: players whose team is in play get the destination in argument 0 and the win overlay. The others go
// to state 0xC and their overlay is answered.
void CMission::ResultsStep1() {
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == 0xB) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && MenuSelection_MAYBE(camera->textOverlayID_MAYBE) >= 0) {
				ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
			}
		} else {
			if (charInPlay((UINT)player->team)) {
				int coordIndex = currentBlockingCmd->args[0].i;
				int slot = state->controllerIndex;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
				SomePerPlayerObjMember * member = &includesPosAndAngles + slot;
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
					member->state = 0xA;
					vCopy(&member->startPosMaybe, &coord->startPos);
					vCopy(&member->startAngleX, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					Clear(camera->textOverlayID_MAYBE, 0xE);
				}
			} else {
				state->state = 0xC;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowMenu(camera->textOverlayID_MAYBE, 9);
				}
			}
		}
	}
	EndAllEffects();
	nextSwitcherFunction = 0x37;
}

// Address: 0x00052C50
// Waits for the action in copSpawnViewActID to end, then ends the command
void CMission::WaitForAction() {
	if (g_lpActMan->GetAction((eACTID)copSpawnViewActID) == NULL) {
		setManyPlayerStateFieldsToOne();
		g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p, currentBlockingCmd->header.writes.count);
		nextSwitcherFunction = returnSwitcherFunction;
	}
}

// Address: 0x00052CA0
// Pause options, step 1: argument 8 is the pause type and picks the window colour. Types above 0xC do nothing.
void CMission::setPauseOpts_1() {
	switch (currentBlockingCmd->args[8].i) {
	case 0:
	case 2:
	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
		MakePauseWindow(0);
		g_lpActMan->setUncoveredPauseNextFrame(1);
		nextSwitcherFunction = 0x3D;
		break;
	case 1:
		MakePauseWindow(0x80000000);
		g_lpActMan->setUncoveredPauseNextFrame(1);
		nextSwitcherFunction = 0x3D;
		break;
	}
	setManyPlayerStateFieldsToOne();
}

// Address: 0x00052D10
// Results, step 2: like step 1, but each player in play takes the next coordinates entry from argument 1 on, and the
// overlays depend on whether every player is on a different team. Original bug kept: the list of teams stores
// positions instead of teams.
void CMission::ResultsStep2() {
	UINT withChild = 0;
	UINT distinct = 0;
	UINT list[4];
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		withChild++;
		UINT k;
		for (k = 0; k < distinct; k++) {
			if (list[k] == (UINT)player->team) {
				break;
			}
		}
		if (k < distinct) {
			continue;
		}
		list[distinct] = k;
		distinct++;
	}
	int next = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == 0xB) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && MenuSelection_MAYBE(camera->textOverlayID_MAYBE) >= 0) {
				ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
			}
		} else {
			if (charInPlay((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
				SomePerPlayerObjMember * member = &includesPosAndAngles + slot;
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
					member->state = 0xA;
					vCopy(&member->startPosMaybe, &coord->startPos);
					vCopy(&member->startAngleX, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						Clear(camera->textOverlayID_MAYBE, 0xE);
					} else {
						Clear(camera->textOverlayID_MAYBE, 0x14);
					}
				}
			} else {
				state->state = 0xC;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						ShowWindowMenu(camera->textOverlayID_MAYBE, 9);
					} else {
						ShowWindowMenu(camera->textOverlayID_MAYBE, 0xB);
					}
				}
			}
		}
	}
	EndAllEffects();
	nextSwitcherFunction = 0x47;
}

// Address: 0x00052FC0
// Results, wait: once a player's overlay is answered, writes the command's flags and goes to state 0x69
void CMission::WaitForOverlayAnswer() {
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera == NULL) {
			continue;
		}
		if (charInPlay((UINT)player->team)) {
			if (IsWindowClearScreenGone(camera->textOverlayID_MAYBE)) {
				Cmd * cmd = currentBlockingCmd;
				g_SaveData.WriteStateFlags((DWORD *)cmd->header.writes.offset.p, cmd->header.writes.count);
				nextSwitcherFunction = 0x69;
				return;
			}
		} else {
			if (MenuSelection_MAYBE(camera->textOverlayID_MAYBE) >= 0) {
				Cmd * cmd = currentBlockingCmd;
				g_SaveData.WriteStateFlags((DWORD *)cmd->header.writes.offset.p, cmd->header.writes.count);
				nextSwitcherFunction = 0x69;
				return;
			}
		}
	}
}

// Address: 0x000530A0
// Sends each player in state 0 along the command's path (argument 2) and shows the overlay for those in play
void CMission::SendPlayersAlongPath() {
	UINT playerCount = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			if (g_lpActMan->GetAction(state->childActID) != NULL) {
				playerCount++;
			}
		}
	}
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL || state->state != 0) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		UINT slot = state->controllerIndex;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		void * path = &((BinPlayerPath *)layout->playerPaths.offset.p)[currentBlockingCmd->args[2].i];
		member->state = 4;
		member->inputRecord = NULL;
		member->path = path;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
		g_lpActMan->SetGlobal((eGLOBAL)(205 + slot), 1);
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			if (charInPlay((UINT)player->team)) {
				if (playerCount > 2) {
					Clear(camera->textOverlayID_MAYBE, 0x15);
				} else {
					Clear(camera->textOverlayID_MAYBE, 0x15);
				}
			}
		}
	}
	frameCountdown = 180;
	nextSwitcherFunction = 0x49;
}

// Address: 0x00053270
// Like ResultsStep2 without the counts. Players in play get overlay 0x14, the others are answered with 0xB.
void CMission::PlaceResultPlayers() {
	int next = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == 0xB) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && MenuSelection_MAYBE(camera->textOverlayID_MAYBE) >= 0) {
				ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
			}
		} else {
			if (charInPlay((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
				SomePerPlayerObjMember * member = &includesPosAndAngles + slot;
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
					member->state = 0xA;
					vCopy(&member->startPosMaybe, &coord->startPos);
					vCopy(&member->startAngleX, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					Clear(camera->textOverlayID_MAYBE, 0x14);
				}
			} else {
				state->state = 0xC;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowMenu(camera->textOverlayID_MAYBE, 0xB);
				}
			}
		}
	}
	EndAllEffects();
	nextSwitcherFunction = 0x4D;
}

// Address: 0x00053480
// Results, step 3: like PlaceResultPlayers. The first loop has no effect.
void CMission::ResultsStep3() {
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			g_lpActMan->GetAction(state->childActID);
		}
	}
	int next = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == 0xB) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			CSysTagManagerChild * tag;
			if (camera != NULL && MenuSelection_MAYBE(camera->textOverlayID_MAYBE) >= 0
				&& (tag = g_lpTagManager.FindTag(player->backTagId)) != NULL) {
				if (tag->stamina > 0.0f) {
					ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
				} else {
					ShowWindowMenu(camera->textOverlayID_MAYBE, 0xB);
				}
			}
		} else {
			if (charInPlay((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
				SomePerPlayerObjMember * member = &includesPosAndAngles + slot;
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
					member->state = 0xA;
					vCopy(&member->startPosMaybe, &coord->startPos);
					vCopy(&member->startAngleX, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					Clear(camera->textOverlayID_MAYBE, 0x14);
				}
			} else {
				state->state = 0xC;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowMenu(camera->textOverlayID_MAYBE, 0xB);
				}
			}
		}
	}
	EndAllEffects();
	nextSwitcherFunction = 0x51;
}

// Address: 0x00053700
// Results, step 4: like ResultsStep2, then state 0x57
void CMission::ResultsStep4() {
	UINT withChild = 0;
	UINT distinct = 0;
	UINT list[4];
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		withChild++;
		UINT k;
		for (k = 0; k < distinct; k++) {
			if (list[k] == (UINT)player->team) {
				break;
			}
		}
		if (k < distinct) {
			continue;
		}
		list[distinct] = k;
		distinct++;
	}
	int next = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == 0xB) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && MenuSelection_MAYBE(camera->textOverlayID_MAYBE) >= 0) {
				ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
			}
		} else {
			if (charInPlay((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
				SomePerPlayerObjMember * member = &includesPosAndAngles + slot;
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
					member->state = 0xA;
					vCopy(&member->startPosMaybe, &coord->startPos);
					vCopy(&member->startAngleX, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						Clear(camera->textOverlayID_MAYBE, 0xE);
					} else {
						Clear(camera->textOverlayID_MAYBE, 0x14);
					}
				}
			} else {
				state->state = 0xC;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						ShowWindowMenu(camera->textOverlayID_MAYBE, 9);
					} else {
						ShowWindowMenu(camera->textOverlayID_MAYBE, 0xB);
					}
				}
			}
		}
	}
	EndAllEffects();
	nextSwitcherFunction = 0x57;
}

// Address: 0x000539B0
// Instant exit, step 1: starts the next mission and fades from black
void CMission::exitInstant_1() {
	createMission(chapter, nextIdDigits34, TRUE);
	SetFadeStartColour(0xFF000000);
	nextSwitcherFunction = 0x5E;
}

// Address: 0x000539E0
// Instant exit, step 2: once the next mission is loading, tells the manager and ends this one
void CMission::exitInstant_2() {
	setManyPlayerStateFieldsToOne();
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 1) {
		g_lpActMan->SetGlobal((eGLOBAL)10, 1);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// Address: 0x00053A30
// Fade exit, step 1: starts the fade to black and the next mission
void CMission::exitFadeToLoad_1() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	createMission(chapter, nextIdDigits34, TRUE);
	nextSwitcherFunction = 0x60;
}

// Address: 0x00053A60
// Cut exit, step 1: covers the screen and starts the next mission
void CMission::exitCutToLoad_1() {
	g_lpActMan->setCoveredPauseNextFrame(TRUE);
	createMission(chapter, nextIdDigits34, TRUE);
	setManyPlayerStateFieldsToOne();
	nextSwitcherFunction = 0x62;
}

// Address: 0x00053AA0
// Cut exit, step 2: ends this mission once the next one is loading
void CMission::exitCutToLoad_2() {
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 1) {
		g_lpActMan->SetGlobal((eGLOBAL)10, 0);
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// Address: 0x00053AF0
void CMission::exitNoNewMission_1() {
	setManyPlayerStateFieldsToOne();
	nextSwitcherFunction = 100;
}

// Address: 0x00053B10
// Exit without a next mission, step 2: ends this one
void CMission::exitNoNewMission_2() {
	setManyPlayerStateFieldsToOne();
	g_lpActMan->SetGlobal(eGLOBAL_NEXTMISSIONDIGITS34, 0xFFFFFFFF);
	if (this != NULL) {
		SetDelete(this);
		SetDeleteChild(m_lpChild);
	}
}

// Address: 0x00053B40
// Next chapter exit: clears the state flags and the clutch timer, starts the chapter's first mission (0x60) and ends
// this one. After chapter 9, fades out to director function 0x34 (state 0x66).
void CMission::exitNextChapter() {
	g_SaveData.IncreaseChapter();
	g_SaveData.ClearStateFlags(1);
	g_SaveData.ResetTimer(eTIMER_CLUTCH);
	if (g_SaveData.GetReturnChapterNo() == 9) {
		SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
		g_lpActMan->SetGlobal(eGLOBAL_NEXTMISSIONDIGITS34, 0xFFFFFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)0x199, 0x34);
		nextSwitcherFunction = 0x66;
		return;
	}
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, g_SaveData.GetReturnChapterNo());
	g_lpActMan->SetGlobal(eGLOBAL_NEXTMISSIONDIGITS34, 0x60);
	if (this != NULL) {
		SetDelete(this);
		SetDeleteChild(m_lpChild);
	}
	setManyPlayerStateFieldsToOne();
}

// Address: 0x00053C00
// Fades out and starts the mission chosen in the menu
void CMission::exitToMenuSelectedMission_1() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	createMission(chapter, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34), TRUE);
	nextSwitcherFunction = 0x68;
}

// Address: 0x00053C40
// Fade exit, step 2: ends this mission once the fade is over and the next one is loading
void CMission::exitFadeToLoad_2() {
	if (getSomeUnknownAllocated_0x6Field()) {
		CMission * next = nextMission();
		if (next != NULL && next->setupProgress >= 1) {
			g_lpActMan->SetGlobal((eGLOBAL)10, 0);
			if (this != NULL) {
				SetDelete(this);
				SetDeleteChild(m_lpChild);
			}
		}
	}
}

// Address: 0x00053C90
// Covers the screen and starts mission idDigits34 of this chapter
void CMission::CreateNextMission() {
	g_lpActMan->setCoveredPauseNextFrame(TRUE);
	createMission(chapter, idDigits34, FALSE);
	setManyPlayerStateFieldsToOne();
	nextSwitcherFunction = 0x6C;
}

// Address: 0x00053CD0
// Once the next mission has loaded (setupProgress 2), has the manager reset the globals and ends this one
void CMission::WaitNextMission() {
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 2) {
		g_lpActMan->SetGlobal((eGLOBAL)10, 1);
		CMissionManager * mgr = (CMissionManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
		mgr->needsToResetSomeGlobals = 1;
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// The spawn position for a character change, saved when the menu opens (RunCmdsNoBlocking). The game's global goes
// back to -1 when the player leaves the save point, and indexing with that crashes in CPlayerHolder. Falls back to
// the global, then to the first position.
static DWORD s_menuSpawn = (DWORD)-1;
static DWORD MenuSpawn(DWORD count) {
	DWORD spawn = s_menuSpawn;
	if (spawn >= count) spawn = g_lpActMan->GetGlobal(eGLOBAL_SPAWNPOSINDEXALSO_MAYBE);
	if (spawn >= count) spawn = 0;
	return spawn;
}

// Address: 0x00053D40
// Makes the child that places the player at the spawn position, then state 0x70
void CMission::MakeSpawnChild() {
	g_lpActMan->setCoveredPauseNextFrame(FALSE);
	g_lpActMan->setEventNextFrame(TRUE);
	childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
	DWORD spawn = MenuSpawn(layout->coordinates.count);
	new CMissionChild1(this, childActID, eFLAGLIST_MISSION, &((Coordinates *)layout->coordinates.offset.p)[spawn].startPos, ((Coordinates *)layout->coordinates.offset.p)[spawn].startAngles);
	g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, spawn);
	nextSwitcherFunction = 0x70;
}

// Address: 0x00053E20
// Waits for the child to end. A button press (bits 1 or 4) ends it early. Then frees the player resource and sets
// player 1's character.
void CMission::WaitDestructChild1() {
	BOOL pressed = FALSE;
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
		pressed = TRUE;
	}
	CActBase * child = g_lpActMan->GetAction(childActID);
	if (child != NULL) {
		if (pressed) {
			child->SetDelete(child);
			child->SetDeleteChild(child->m_lpChild);
		}
	} else {
		g_ResourceManager.FreeResource((eRESTYPE)1, 0);
		g_lpActMan->SetGlobal(eGLOBAL_CHARID_P1, g_lpActMan->GetGlobal(eGLOBAL_SOMECHARID));
		nextSwitcherFunction = 0x71;
	}
}

// Address: 0x00053EA0
// Registers the current player file once it's loaded, ends the child and goes to state 0x73
void CMission::RegisterPlayerFile() {
	if (FileCheck((eFILETYPE)1, 0)) {
		g_ResourceManager.CreateResource((eRESTYPE)1, 0);
		CActBase * child = g_lpActMan->GetAction(childActID);
		if (child != NULL) {
			child->SetDelete(child);
			child->SetDeleteChild(child->m_lpChild);
		}
		nextSwitcherFunction = 0x73;
	}
}

// Address: 0x00053F20
// Covers the screen, leaves the event state and starts mission idDigits34 of this chapter
void CMission::CreateEventCoveredPause() {
	g_lpActMan->setCoveredPauseNextFrame(TRUE);
	g_lpActMan->setEventNextFrame(FALSE);
	createMission(chapter, idDigits34, FALSE);
	nextSwitcherFunction = 0x76;
}

// Address: 0x00053F60
// Once the next mission has loaded (setupProgress 2), uncovers the screen and ends this one
void CMission::DeleteWhenNextMssnReady() {
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 2) {
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		g_lpActMan->SetGlobal((eGLOBAL)10, 1);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// Address: 0x000564C0
// Victory dance, exit: once the camera's overlay is finished, writes the command's flags and leaves through the exit
// in argument 3
void CMission::victoryDance_6() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			if (IsWindowClearScreenGone(camera->textOverlayID_MAYBE)) {
				g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p,
					currentBlockingCmd->header.writes.count);
				handleMssnExit(currentBlockingCmd->args[3].i);
			}
		}
	}
}

// Address: 0x00056540
// Leaves through the exit in argument 0 once the fade is over
void CMission::LeaveAfterFade() {
	if (getSomeUnknownAllocated_0x6Field()) {
		g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p,
			currentBlockingCmd->header.writes.count);
		handleMssnExit(currentBlockingCmd->args[0].i);
	}
}

// Address: 0x00056580
// Ends the character select: deletes the two previews (0x12AD, 0x12AE), has the selection (0x12AC) place the chosen
// player and resumes
void CMission::EndCharacterSelect() {
	CActBase * child = g_lpActMan->GetAction(eACTID_CHARPREVIEWTEXTURE);
	if (child != NULL) {
		child->SetDelete(child);
		child->SetDeleteChild(child->m_lpChild);
	}
	child = g_lpActMan->GetAction(eACTID_CHARPREVIEWVIEW);
	if (child != NULL) {
		child->SetDelete(child);
		child->SetDeleteChild(child->m_lpChild);
	}
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	if (select != NULL) {
		select->PlaceSelectedPlayer(currentBlockingCmd->args[0].i);
	}
	setManyPlayerStateFieldsToOne();
	selectButtonPressed = 0;
	selectFadeStarted = 0;
	nextSwitcherFunction = 0x3F;
}

// Address: 0x00056620
// Character select: a button press (bits 1 or 4) or a finished selection starts the fade out, then the mission leaves
// through the exit in argument 1
void CMission::WaitCharacterSelect() {
	if (selectButtonPressed == 0 && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
		selectButtonPressed = 1;
	}
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	if (select != NULL) {
		if (selectFadeStarted != 0) {
			if (getSomeUnknownAllocated_0x6Field()) {
				g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p,
					currentBlockingCmd->header.writes.count);
				handleMssnExit(currentBlockingCmd->args[1].i);
			}
		} else if (select->IsSelectedAnimationDone() || selectButtonPressed != 0) {
			SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
			selectFadeStarted = 1;
		}
	}
}

// Address: 0x000566D0
// Leaves by the Roboy menu's exit type (global 0x1AA): 1, 2 and 3 (tutorial) take the exits in arguments 0, 1 and 2.
// Any other type writes the command's flags and goes to state 0xF.
void CMission::LeaveByRoboyExit() {
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1A2) != 0) {
		switch (g_lpActMan->GetGlobal(eGLOBAL_ROBOYEXITTYPE)) {
		default:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p,
				currentBlockingCmd->header.writes.count);
			nextSwitcherFunction = 0xF;
			break;
		case 3:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			keepStage = 1;
			g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 0);
			g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, 0x20);
			handleMssnExit(currentBlockingCmd->args[2].i);
			break;
		case 2:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			handleMssnExit(currentBlockingCmd->args[1].i);
			break;
		case 1:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, 0x14);
			handleMssnExit(currentBlockingCmd->args[0].i);
			break;
		}
	}
}

// Address: 0x000567C0
// End of the test run: like victoryDance_6, for player 0
void CMission::endTestRun_4() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			if (IsWindowClearScreenGone(camera->textOverlayID_MAYBE)) {
				g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p,
					currentBlockingCmd->header.writes.count);
				handleMssnExit(currentBlockingCmd->args[3].i);
			}
		}
	}
}

// Address: 0x00056830
// Once the current player file is loaded, makes the child that places the player (CMissionChild2) and goes to state
// 0x72
void CMission::SpawnWhenLoaded() {
	if (!IsReadPending() && FileQueue(eFILETYPE_CURRENT_PLAYER, 0)) {
		childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
		DWORD spawn = MenuSpawn(layout->coordinates.count);
		new CMissionChild2(this, childActID, eFLAGLIST_MISSION,
			&((Coordinates *)layout->coordinates.offset.p)[spawn].startPos,
			((Coordinates *)layout->coordinates.offset.p)[spawn].startAngles);
		nextSwitcherFunction = 0x72;
	}
}

// Address: 0x000568F0
// Makes the child that places the player (CMissionChild3) and goes to state 0x74
void CMission::SpawnPlayer() {
	childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
	DWORD spawn = MenuSpawn(layout->coordinates.count);
	new CMissionChild3(this, childActID, eACTFLAG_NONE,
		&((Coordinates *)layout->coordinates.offset.p)[spawn].startPos,
		((Coordinates *)layout->coordinates.offset.p)[spawn].startAngles);
	nextSwitcherFunction = 0x74;
}

BOOL AllFlagsTaken();

// Address: 0x00056990
// Runs the listener commands whose flag conditions hold. Each tests the game (a timer, a score, the enemies, the
// tags, the regions, the players' moves) and writes its flags if the test passes. Opcode 0x2A works out who won a
// points, tag, ball or race game (charIdsInPlay), 0x2B ranks a race. Comparisons with arguments are unsigned.
void CMission::runListenerCmds(Cmd * listeners, UINT count) {
	for (UINT i = 0; i < count; i++) {
		Cmd * cmd = listeners + i;
		if (!g_SaveData.CheckFlagConditions((DWORD *)cmd->header.conditions.offset.p, cmd->header.conditions.count)) {
			continue;
		}
		switch (cmd->header.opcode) {
		case CMD_LISTENOFFSCREENTIMER: {
			UINT seconds = g_SaveData.GetTimer((eTIMER)cmd->args[3].i) / 60;
			if (seconds >= (UINT)cmd->args[1].i && seconds <= (UINT)cmd->args[2].i) {
				WriteListenerFlags(&listeners[i]);
			}
			break;
		}
		case CMD_LISTENPLAYERPASSEDPLANE: {
			PlaneRegion * region = planeRegionsAllocated[cmd->args[2].i];
			if (region != NULL && region->hitCount != 0) {
				for (UINT j = 0; j < region->hitCount; j++) {
					if (region->hits[j].controllerIndex == (UINT)cmd->args[0].i) {
						// Nobody can leave the stage of a Tagger's Tag. Turn the player back as the game does at a
						// closed exit (teleporters in CPlayerInput::Exec0Default), with the camera held where it was.
						if (HostNetTagHolds()) {
							CPlayerInput * input = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
							CPlayer * player = input != NULL ? (CPlayer *)P64(g_lpActMan->GetAction(input->childActID)) : NULL;
							if (player != NULL && player->teleported == 0 && input->state == 0) {
								float x = player->position.x - player->lastPosition.x, z = player->position.z - player->lastPosition.z;
								float length = sqrtf(x * x + z * z);
								if (length > 0.001f) {
									x /= length, z /= length;
									input->autoskateTarget.x = player->position.x - x * 30.0f;
									input->autoskateTarget.y = player->position.y;
									input->autoskateTarget.z = player->position.z - z * 30.0f;
									input->playerMember->startPosMaybe.x = player->position.x - x * 3.0f;
									input->playerMember->startPosMaybe.y = player->position.y;
									input->playerMember->startPosMaybe.z = player->position.z - z * 3.0f;
									input->playerMember->startAngleX = 0;
									input->playerMember->startAngleMaybe = xyToAngle(-x, -z);
									input->playerMember->startAngleZ = 0;
									PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(input->cameraActID);
									player->ResetAtStart(input->playerMember, input->willPlayVictoryDance);
									player->teleported = 1;
									if (camera != NULL) memcpy(&player->teleportCameraPosition, &camera->cameraPosition, sizeof(D3DVECTOR));
									input->state = 5;
									HostLog("tag: turned back at an exit");
								}
							}
							break;
						}
						WriteListenerFlags(cmd);
						break;
					}
				}
			}
			break;
		}
		case CMD_LISTENPLAYERTAGGED: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->hasBackTag != 0) {
				CSysTagManagerChild * tag = g_lpTagManager.FindTag(player->backTagId);
				if (tag != NULL && (UINT)(int)((1.0f - tag->stamina / tag->maxStamina) * 100.0f) >= (UINT)cmd->args[1].i) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case CMD_LISTENCOMBOSCORE: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->comboScore >= (UINT)cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case 4:
			if (g_talkRegistry.IsTriggerEntered(cmd->args[0].i, cmd->args[1].i)) {
				WriteListenerFlags(cmd);
			}
			break;
		case 5:
			if (g_SaveData.GetSoulHeld(cmd->args[1].i)) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENCOMBOLENGTH: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->comboCount >= (UINT)cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENNTAGSFINISHED:
			if (g_lpTagManager.getFinishedTagCount(TRUE) >= (UINT)cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENTAGCLEAR:
			if (g_lpTagManager.allTagsFinished(TRUE)) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENENEMIESTAGGED_MAYBE: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL && enemyGroupListsAllocated[cmd->args[1].i].items != NULL) {
				UINT j = 0;
				while (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					if (!manager->IsTagged_MAYBE(enemyGroupListsAllocated[cmd->args[1].i].items[j])) {
						break;
					}
					j++;
				}
				if (j >= enemyGroupListsAllocated[cmd->args[1].i].count) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case 11: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL) {
				UINT group;
				for (group = 0; group < layout->enemyGroupLists_MAYBE.count; group++) {
					if (enemyGroupListsAllocated[group].items != NULL) {
						UINT j = 0;
						while (j < enemyGroupListsAllocated[group].count) {
							if (!manager->IsTagged_MAYBE(enemyGroupListsAllocated[group].items[j])) {
								break;
							}
							j++;
						}
						if (j < enemyGroupListsAllocated[group].count) {
							break;
						}
					}
				}
				if (group >= layout->enemyGroupLists_MAYBE.count) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case 12: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL) {
				int first;
				int second;
				manager->GetCounts(&first, &second);
				if ((UINT)first >= (UINT)cmd->args[2].i) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case CMD_LISTENENEMIESDEFEATED: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL && enemyGroupListsAllocated[cmd->args[1].i].items != NULL) {
				UINT j = 0;
				while (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					if (!manager->IsDefeated(enemyGroupListsAllocated[cmd->args[1].i].items[j])) {
						break;
					}
					j++;
				}
				if (j >= enemyGroupListsAllocated[cmd->args[1].i].count) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case CMD_LISTENSPECIALCHALLENGE: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL) {
				UINT group;
				for (group = 0; group < layout->enemyGroupLists_MAYBE.count; group++) {
					if (enemyGroupListsAllocated[group].items != NULL) {
						UINT j = 0;
						while (j < enemyGroupListsAllocated[group].count) {
							if (!manager->IsDefeated(enemyGroupListsAllocated[group].items[j])) {
								break;
							}
							j++;
						}
						if (j < enemyGroupListsAllocated[group].count) {
							break;
						}
					}
				}
				if (group >= layout->enemyGroupLists_MAYBE.count) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case 15: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL && enemyGroupListsAllocated[cmd->args[1].i].items != NULL) {
				UINT j = 0;
				while (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					if (manager->IsKnockedOverOrGone_MAYBE(enemyGroupListsAllocated[cmd->args[1].i].items[j])) {
						break;
					}
					j++;
				}
				if (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case 16: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && (float)player->stamina * 100.0f / player->staminaMax <= (float)cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case 17:
			if (g_ChallengeRegionManager.IsRegionDone(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i)) {
				WriteListenerFlags(cmd);
				g_ChallengeRegionManager.ClearRegionDone(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i);
			}
			break;
		case 18:
			if (g_ChallengeRegionManager.IsRegionFailed(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i)) {
				WriteListenerFlags(cmd);
				g_ChallengeRegionManager.ClearRegionFailed(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i);
			}
			break;
		case 19: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->racePathMember->lap >= cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case 20:
			if (EveryoneLostOrDead_MAYBE()) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENONSCREENTIMERZERO:
			if (m_dwOnscreenTimerFrames == 0) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENYES:
			if (yesNoResponses[cmd->args[0].i] == 1) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENNO:
			if (yesNoResponses[cmd->args[0].i] == 0) {
				WriteListenerFlags(cmd);
			}
			break;
		case 24:
			if (boxRegionListsAllocated[cmd->args[1].i] != 0) {
				for (UINT j = 0; j < (boxRegionListsAllocated[cmd->args[1].i])->hitCount; j++) {
					AreaHit * entry = &(boxRegionListsAllocated[cmd->args[1].i])->hits[j];
					if (entry->kind == 0 && entry->id == cmd->args[0].i) {
						WriteListenerFlags(cmd);
					}
				}
			}
			break;
		case 25: {
			BoxArea * box = boxRegionListsAllocated[cmd->args[1].i];
			if (box != NULL) {
				UINT j;
				for (j = 0; j < (boxRegionListsAllocated[cmd->args[1].i])->hitCount; j++) {
					if (box->hits[j].kind == 0 && box->hits[j].id == cmd->args[0].i) {
						break;
					}
				}
				if (j >= (boxRegionListsAllocated[cmd->args[1].i])->hitCount) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case 26: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state != NULL) {
				if ((state->state != 0 && state->state != 6) || state->cutsceneActive_MAYBE != 0) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case 27: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state != NULL && (state->state == 0 || state->state == 6) && state->cutsceneActive_MAYBE == 0) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENLAPSCOMPLETE: {
			int lapCount = cmd->args[0].i;
			if (lapCount == 0) {
				lapCount = g_lpActMan->GetGlobal((eGLOBAL)0x1A0);
			}
			if (CheckLapsComplete(lapCount, cmd->args[1].i)) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENSOULCOUNT:
			if (g_SaveData.GetSoulCount() >= (UINT)cmd->args[0].i) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENENEMIESKNOCKEDOVER_MAYBE: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL && enemyGroupListsAllocated[cmd->args[1].i].items != NULL) {
				UINT j = 0;
				while (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					if (manager->IsKnockedOver_MAYBE(enemyGroupListsAllocated[cmd->args[1].i].items[j])) {
						break;
					}
					j++;
				}
				if (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case 31:
			if (g_SaveData.CountMiscObjectives() >= (UINT)cmd->args[0].i) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENMISSIONFLAGS:
			WriteListenerFlags(cmd);
			break;
		case 33:
			if (m_dwOnscreenTimerFrames / 60 >= (UINT)cmd->args[0].i) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENPLAYERACTION: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player == NULL) {
				break;
			}
			switch (cmd->args[1].i) {
			case 0: // Jump
				if (player->jumpCount < (int)cmd->args[2].f) {
					continue;
				}
				break;
			case 1: // Grind (vertical rails like phone poles don't count)
				if (player->framesGrinded < (int)(cmd->args[2].f * 60.0f)) {
					continue;
				}
				break;
			case 2: // Cans
				if (player->cans < (int)cmd->args[2].f) {
					continue;
				}
				break;
			case 3: // Boost dash
				if (player->boostDashCount_MAYBE == 0) {
					continue;
				}
				break;
			case 4: // Turn
				if ((UINT)player->turnCount_MAYBE < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 5: // Wallride
				if ((UINT)player->wallrideCount < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 6: // Vertical grind (e.g. phone poles)
				if (player->framesVerticalGrinded < (int)(cmd->args[2].f * 60.0f)) {
					continue;
				}
				break;
			case 7: // Movement while locked on
				if (!(cmd->args[2].f * 10.0f <= player->distanceTravelledWhileLockedOn)) {
					continue;
				}
				break;
			case 8: // Lock dash
				if (player->lockDashCount_MAYBE == 0) {
					continue;
				}
				break;
			case 9: // Shuffle
				if (player->shuffleCount_MAYBE == 0) {
					continue;
				}
				break;
			case 10: // Braking while grinding
				if (player->grindBrakeCount_MAYBE == 0) {
					continue;
				}
				break;
			case 11: // Consecutive Y tricks while grinding
				if ((UINT)player->consecutiveGrindYTricks < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 12: // Consecutive X tricks while grinding
				if ((UINT)player->consecutiveGrindXTricks < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 13: // Halfpipe air, and a measure of it scaled by 0.0462833 in the fifth argument
				if ((UINT)player->halfpipeAirCount < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				if (!(cmd->args[4].f * 0.04628333f <= player->maxAirSpeed)) {
					continue;
				}
				break;
			case 14: // Handplant
				if ((UINT)player->handplantCount_MAYBE < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 15: // Backflip off pole (only when facing forwards)
				if ((UINT)player->backflipCount_MAYBE < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 16: // X tricks in air combo
				if ((UINT)player->airComboXTrickCount < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 17: // Y tricks in air combo
				if ((UINT)player->airComboYTrickCount < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 18: // Passing ball
				if (player->passedBall == 0) {
					continue;
				}
				break;
			case 19: // Grind combo
				if ((UINT)player->grindComboCount < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 20: // Air combo
				if ((UINT)player->airComboCount < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			default:
				continue;
			}
			WriteListenerFlags(cmd);
			if (cmd->args[3].i != 0) {
				player->resetActionCounters();
			}
			break;
		}
		case CMD_LISTENNCANSORFEWER: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->cans <= cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case 36: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->cans >= cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case 37: {
			UINT j;
			for (j = 0; j < 4; j++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN));
				CPlayer * player = state != NULL ? (CPlayer *)g_lpActMan->GetAction(state->childActID) : NULL;
				if (player != NULL && player->team == cmd->args[0].i && player->hasBackTag != 0) {
					CSysTagManagerChild * tag = g_lpTagManager.FindTag(player->backTagId);
					if (tag != NULL && tag->stamina > 0.0f) {
						break;
					}
				}
			}
			if (j >= 4) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case 38: {
			float sumCC = 0.0f;
			float sumC8 = 0.0f;
			for (UINT j = 0; j < 4; j++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN));
				CPlayer * player = state != NULL ? (CPlayer *)g_lpActMan->GetAction(state->childActID) : NULL;
				if (player != NULL && player->team == cmd->args[0].i && player->hasBackTag != 0) {
					CSysTagManagerChild * tag = g_lpTagManager.FindTag(player->backTagId);
					if (tag != NULL) {
						sumCC += tag->maxStamina;
						sumC8 += tag->stamina;
					}
				}
			}
			if ((UINT)(int)((1.0 - sumC8 / sumCC) * 100.0) >= (UINT)cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case 39:
			g_SaveData.SetUnusedPerStageBitmask(stageId, cmd->args[0].i);
			break;
		case CMD_LISTENFLAGSCLEARED:
			switch (cmd->args[0].i) {
			case 0:
				if (AllFlagsTaken()) {
					UINT counts[4];
					UINT best = 0;
					for (UINT j = 0; j < 4; j++) {
						counts[j] = TeamFlagCount(j);
						if (best < counts[j]) {
							best = counts[j];
						}
					}
					if (counts[cmd->args[1].i] == best) {
						WriteListenerFlags(cmd);
					}
				}
				break;
			case 1: {
				int controller;
				int team;
				if (g_CarriedBall.GetCarrierAfterLap(&controller, &team) && team == cmd->args[1].i) {
					WriteListenerFlags(cmd);
				}
				break;
			}
			}
			break;
		case 42:
			switch (cmd->args[0].i) {
			case 0:
				if (AllFlagsTaken()) {
					UINT totals[4];
					for (UINT n = 0; n < 4; n++) {
						totals[n] = 0;
					}
					for (UINT j = 0; j < 4; j++) {
						CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN));
						CPlayer * player = state != NULL ? (CPlayer *)g_lpActMan->GetAction(state->childActID) : NULL;
						if (player != NULL && player->movementState != MOVESTATE_DEAD) {
							totals[player->team] += PlayerFlagCount(player->controllerIndex);
						}
					}
					UINT best = 0;
					if (best < totals[0]) {
						best = totals[0];
					}
					if (best < totals[1]) {
						best = totals[1];
					}
					if (best < totals[2]) {
						best = totals[2];
					}
					if (best < totals[3]) {
						best = totals[3];
					}
					charIdsInPlayCnt = 0;
					if (totals[0] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 0;
						charIdsInPlayCnt++;
					}
					if (totals[1] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 1;
						charIdsInPlayCnt++;
					}
					if (totals[2] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 2;
						charIdsInPlayCnt++;
					}
					if (totals[3] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 3;
						charIdsInPlayCnt++;
					}
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else if (CountCharacters() <= 1) {
					CollectCharacters();
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				}
				break;
			case 1: {
				int controller;
				int team;
				if (g_CarriedBall.GetCarrierAfterLap(&controller, &team)) {
					charIdsInPlayCnt = 0;
					charIdsInPlay[charIdsInPlayCnt] = team;
					charIdsInPlayCnt++;
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else if (CountCharacters() <= 1) {
					CollectCharacters();
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				}
				break;
			}
			case 2:
				if (m_dwOnscreenTimerFrames == 0) {
					UINT totals[4];
					for (UINT n = 0; n < 4; n++) {
						totals[n] = 0;
					}
					for (UINT j = 0; j < 4; j++) {
						CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN));
						CPlayer * player = state != NULL ? (CPlayer *)g_lpActMan->GetAction(state->childActID) : NULL;
						if (player != NULL && player->movementState != MOVESTATE_DEAD) {
							totals[player->team] += g_lpTagManager.countTagsByPlayer(player->controllerIndex, 0);
						}
					}
					UINT best = 0;
					if (best < totals[0]) {
						best = totals[0];
					}
					if (best < totals[1]) {
						best = totals[1];
					}
					if (best < totals[2]) {
						best = totals[2];
					}
					if (best < totals[3]) {
						best = totals[3];
					}
					charIdsInPlayCnt = 0;
					if (totals[0] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 0;
						charIdsInPlayCnt++;
					}
					if (totals[1] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 1;
						charIdsInPlayCnt++;
					}
					if (totals[2] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 2;
						charIdsInPlayCnt++;
					}
					if (totals[3] == best) {
						charIdsInPlay[charIdsInPlayCnt] = 3;
						charIdsInPlayCnt++;
					}
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else if (CountCharacters() <= 1) {
					CollectCharacters();
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				}
				break;
			case 3: {
				UINT distinct[4];
				UINT distinctCount = 0;
				for (UINT j = 0; j < 4; j++) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN));
					CPlayer * player = state != NULL ? (CPlayer *)g_lpActMan->GetAction(state->childActID) : NULL;
					if (player != NULL && player->movementState != MOVESTATE_DEAD) {
						UINT k;
						for (k = 0; k < distinctCount; k++) {
							if (distinct[k] == player->team) {
								break;
							}
						}
						if (k >= distinctCount) {
							distinct[distinctCount] = player->team;
							distinctCount++;
						}
					}
				}
				if (distinctCount <= 1) {
					charIdsInPlayCnt = 0;
					for (UINT k = 0; k < distinctCount; k++) {
						charIdsInPlay[charIdsInPlayCnt] = distinct[k];
						charIdsInPlayCnt++;
					}
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				}
				for (UINT j = 0; j < 4; j++) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_SOMEPLAYERSTATE_MIN));
					if (state == NULL) {
						continue;
					}
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player != NULL && player->movementState == MOVESTATE_DEAD && player->rank >= 0) {
						PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
						if (camera != NULL) {
							CSysTagManagerChild * tag = g_lpTagManager.FindTag(player->backTagId);
							if (tag != NULL) {
								if (tag->stamina > 0.0f) {
									ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
								} else {
									ShowWindowMenu(camera->textOverlayID_MAYBE, 0xB);
								}
							}
						}
						player->rank = -1;
					}
				}
				break;
			}
			case 4: {
				int controller;
				int team;
				if (g_CarriedBall.GetCarrierAfterLap(&controller, &team)) {
					charIdsInPlayCnt = 0;
					charIdsInPlay[charIdsInPlayCnt] = team;
					charIdsInPlayCnt++;
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
					if (state != NULL) {
						CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
						if (player != NULL && player->movementState == MOVESTATE_DEAD) {
							if (player->rank >= 0) {
								PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
								if (camera != NULL) {
									ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
								}
								player->rank = -1;
							}
							charIdsInPlayCnt = 0;
							PlayVictoryDances();
							WriteListenerFlags(cmd);
							break;
						}
					}
					if (CountCharacters() <= 1) {
						CollectCharacters();
						PlayVictoryDances();
						WriteListenerFlags(cmd);
					}
				}
				break;
			}
			}
			break;
		case 43:
			RankRace();
			break;
		}
	}
}

// Address: 0x00057DE0
// Makes the first blocking command whose conditions hold the current one. Returns its opcode, or -1 if there is none.
// Two are handled here: 0xF6 waits for the answer in global 0x1AF (2 leaves for state 0x63 through global 0x199), and
// 0xF9 leaves the mission when the event has been seen and a button is pressed. 0xEF to 0xF1 don't block.
int CMission::startBlockingCall() {
	int place, next = NetDoorsExit(missionId, &place);
	if (next >= 0) {   // like a fading exit (252 in handleMssnExit)
		nextIdDigits34 = next;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, place);
		nextSwitcherFunction = 0x5F;
		return -1;
	}
	Cmd * calls = (Cmd *)layout->blockingCmds.offset.p;
	for (UINT i = 0; i < layout->blockingCmds.count; i++) {
		// No game over in the online world: the player respawns (NetRace.cpp)
		if (calls[i].header.opcode == CMD_GAMEOVERIFDEADORLOST && NetDoorsRespawns(missionId)) continue;
		if (g_SaveData.CheckFlagConditions((DWORD *)calls[i].header.conditions.offset.p, calls[i].header.conditions.count)) {
			switch (calls[i].header.opcode) {
			case 0xE2: case 0xE3: case 0xE4: case 0xE5: case 0xE6: case 0xE7: case 0xE8:
			case 0xE9: case 0xEA: case 0xEB: case 0xEC: case 0xED: case 0xEE:
			case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF7: case 0xF8:
				currentBlockingCmd = calls + i;
				return calls[i].header.opcode;
			case 0xF6: {
				DWORD answer = g_lpActMan->GetGlobal((eGLOBAL)0x1AF);
				if (answer != 0) {
					if (answer == 2) {
						if (idDigits34 == 0x61) {
							g_lpActMan->setCoveredPauseNextFrame(FALSE);
							g_lpActMan->SetGlobal((eGLOBAL)0x199, 0xE);
							nextSwitcherFunction = 0x63;
						} else {
							g_lpActMan->setCoveredPauseNextFrame(FALSE);
							g_lpActMan->SetGlobal((eGLOBAL)0x199, 0x14);
							nextSwitcherFunction = 0x63;
						}
						return -1;
					}
					currentBlockingCmd = calls + i;
					return calls[i].header.opcode;
				}
				break;
			}
			case 0xF9:
				// Tests, or holding start, can skip the event (host/start.cpp)
				if (HostSkipEvent(g_activeControllerInput_MAYBE.heldButtonMask & 1) || g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
					CmdArg args[16];
					args[0].i = 0;
					args[1].i = 1;
					args[2].i = 0;
					ScriptFade(args, 0);
					g_SaveData.WriteStateFlags((DWORD *)calls[i].header.writes.offset.p, calls[i].header.writes.count);
					handleMssnExit(calls[i].args[1].i);
				}
				break;
			}
		}
	}
	return -1;
}

// Address: 0x00057F90
// Sets the state that runs a blocking command. Some commands first mark the players (setManyPlayerStateFieldsToOne).
// The victory dance tells player 0 to dance and picks its state by the music (10). 0xE6 leaves at once through the
// exit in argument 0.
void CMission::setNextSwitchFuncFromCmdID(int opcode) {
	switch (opcode) {
	case 0xE2:
		nextSwitcherFunction = 0x10;
		break;
	case 0xE3:
		setManyPlayerStateFieldsToOne();
		nextSwitcherFunction = 0x12;
		break;
	case 0xE4:
		nextSwitcherFunction = 0x14;
		break;
	case 0xE5: {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				player->willPlayVictoryDance = TRUE;
			}
		}
		nextSwitcherFunction = (currentBlockingCmd->args[2].i != 10) ? 0x1A : 0x18;
		break;
	}
	case 0xE6:
		g_SaveData.WriteStateFlags((DWORD *)currentBlockingCmd->header.writes.offset.p,
			currentBlockingCmd->header.writes.count);
		handleMssnExit(currentBlockingCmd->args[0].i);
		break;
	case 0xE7:
		setManyPlayerStateFieldsToOne();
		nextSwitcherFunction = 0x1E;
		break;
	case 0xE8:
		nextSwitcherFunction = 0x22;
		break;
	case 0xE9:
		nextSwitcherFunction = 0x26;
		break;
	case 0xEA:
		nextSwitcherFunction = 0x2A;
		break;
	case 0xEB:
		nextSwitcherFunction = 0x2E;
		break;
	case 0xEC:
		nextSwitcherFunction = 0x32;
		break;
	case 0xED:
		setManyPlayerStateFieldsToOne();
		nextSwitcherFunction = 0x38;
		break;
	case 0xEE:
		nextSwitcherFunction = 0x3A;
		break;
	case 0xEF:
		setManyPlayerStateFieldsToOne();
		nextSwitcherFunction = 0x3C;
		break;
	case 0xF2:
		nextSwitcherFunction = 0x42;
		break;
	case 0xF3:
		nextSwitcherFunction = 0x48;
		break;
	case 0xF4:
		nextSwitcherFunction = 0x4E;
		break;
	case 0xF5:
		nextSwitcherFunction = 0x52;
		break;
	case 0xF6:
		nextSwitcherFunction = 0x3E;
		break;
	case 0xF7:
		nextSwitcherFunction = 0x58;
		break;
	case 0xF8:
		setManyPlayerStateFieldsToOne();
		nextSwitcherFunction = 0x40;
		break;
	case 0x7E:
		nextSwitcherFunction = 0x5C;
		break;
	}
}

// Address: 0x00053FB0
// Leaves through the bin's exit: instant (0x5D), fade (0x5F), cut (0x61), no new mission (0x63), next chapter (0x65)
// or menu selection (0x67). The first three also set the next mission and the spawn position. Type 256 does nothing.
void CMission::handleMssnExit(UINT exitIndex) {
	if (HostNetTagHolds()) return;   // nobody can leave the stage of a Tagger's Tag
	MissionExit * exit = &((MissionExit *)layout->missionExits.offset.p)[exitIndex];
	switch (exit->opcode) {
	case 251:
		setManyPlayerStateFieldsToOne();
		nextIdDigits34 = exit->args[0].i;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, exit->args[1].i);
		nextSwitcherFunction = 0x5D;
		return;
	case 252:
		nextIdDigits34 = exit->args[0].i;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, exit->args[1].i);
		nextSwitcherFunction = 0x5F;
		return;
	case 253:
		setManyPlayerStateFieldsToOne();
		nextIdDigits34 = exit->args[0].i;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, exit->args[1].i);
		nextSwitcherFunction = 0x61;
		return;
	case 254:
		setManyPlayerStateFieldsToOne();
		nextSwitcherFunction = 0x63;
		return;
	case 255:
		setManyPlayerStateFieldsToOne();
		nextSwitcherFunction = 0x65;
		return;
	case 257:
		nextSwitcherFunction = 0x67;
	}
}

// Address: 0x000540B0
// Finds or makes the action list entry for the key and passes the four values to its cars (action 0xEB)
void CMission::SetListEntry(int key, DWORD carCount, DWORD carKind, DWORD spacingX_MAYBE, DWORD spacingZ_MAYBE) {
	MissionManagerChildEB * manager = actionManager();
	if (manager != NULL) {
		MissionActNode * node = actNodes;
		while (node != NULL && node->key != key) {
			node = node->next;
		}
		if (node == NULL) {
			node = (MissionActNode *)operator new(sizeof(MissionActNode));
			node->actID = (eACTID)((CStageObjectManager *)manager)->AddCarSet(key, 0);
			node->key = key;
			node->next = NULL;
			*actNodesTail = node;
			node->ptrToNextOfPrev = actNodesTail;
			actNodesTail = &node->next;
		}
		// The last two arguments are the bits of floats. Convert them: ARM64 and System V pass floats and ints in
		// different registers.
		float startDistance, speed;
		memcpy(&startDistance, &spacingX_MAYBE, 4);
		memcpy(&speed, &spacingZ_MAYBE, 4);
		((CStageObjectManager *)manager)->AddCarToGroup(node->actID, carCount, carKind, startDistance, speed);
	}
}

// Address: 0x00054150
// Race laps: counts each player's laps up to lapCount (overlay 2 before the last) and sets their ranks. A player who
// finishes has the time stored, is sent along path dwPathIndex and sees the finish overlay. Returns 1 when the race
// is decided.
BOOL CMission::CheckLapsComplete(int lapCount, DWORD dwPathIndex) {
	UINT playerCount = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				int laps = player->racePathMember->lap;
				if (player->lap < laps) {
					player->lap = laps;
					if (laps >= lapCount) {
						player->lap = lapCount;
					}
					if (player->lap == lapCount - 1) {
						PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
						if (camera != NULL) {
							MakeWindowCounter(camera->textOverlayID_MAYBE, 2, 0, 0, 0);
						}
					}
				}
				playerCount++;
			}
		}
	}
	UINT finished = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		if (finished >= playerCount) {
			break;
		}
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (player->finished != 0) {
					finished++;
				} else if (state->state != 0xB) {
					player->rank = 0;
				}
			}
		}
	}
	for (; finished < playerCount; finished++) {
		int bestLaps = -1000;
		int bestSub = -1000;
		float bestFrac = 10000.0f;
		int bestId = -1;
		for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					if (state->state == 0xB) {
						if (player->rank >= 0) {
							PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
							if (camera != NULL) {
								ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
							}
							player->rank = -1;
						}
					} else if (player->finished == 0 && player->rank == 0) {
						CSysRacePathManagerMember * progress = player->racePathMember;
						if (progress->lap > bestLaps) {
							bestLaps = progress->lap;
							bestSub = progress->section;
							bestFrac = progress->distance;
							bestId = id;
						} else if (progress->lap == bestLaps) {
							if (progress->section > bestSub) {
								bestFrac = progress->distance;
								bestLaps = progress->lap;
								bestSub = progress->section;
								bestId = id;
							} else if (progress->section == bestSub && progress->distance < bestFrac) {
								bestFrac = progress->distance;
								bestLaps = progress->lap;
								bestSub = progress->section;
								bestId = id;
							}
						}
					}
				}
			}
		}
		if (bestId >= 0) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)bestId);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					player->rank = finished + 1;
				}
			}
		}
	}
	UINT done = 0;
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_SOMEPLAYERSTATE_MIN + i));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (player->finished == 0 && state->state != 0xB) {
					if (player->racePathMember->lap >= lapCount) {
						done++;
						if (player->rank == 1) {
							charIdsInPlay[0] = player->team;
							charIdsInPlayCnt = 1;
						}
						player->finished = 1;
						CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
						SomePerPlayerObjMember * member = &perPlayer[i];
						*member = child->perPlayer[i];
						void * path = &((BinPlayerPath *)layout->playerPaths.offset.p)[dwPathIndex];
						member->state = 4;
						member->inputRecord = NULL;
						member->path = path;
						child->perPlayer[i] = *member;
						g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + i), member);
						g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + 0x60 + i), 1);
						player->m_dwSomeOnscreenTimerTimestamp_MAYBE = m_dwOnscreenTimerFrames;
						PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
						if (camera != NULL) {
							if (playerCount > 2) {
								Clear(camera->textOverlayID_MAYBE, 0xD);
							} else {
								Clear(camera->textOverlayID_MAYBE, 0xD);
							}
						}
					}
				} else {
					done++;
				}
			}
		}
	}
	if (done >= playerCount - 1) {
		for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
			if (state != NULL && state->state == 0) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL && player->finished == 0) {
					UINT slot = state->controllerIndex;
					CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
					SomePerPlayerObjMember * member = &perPlayer[slot];
					*member = child->perPlayer[slot];
					void * path = &((BinPlayerPath *)layout->playerPaths.offset.p)[dwPathIndex];
					member->state = 4;
					member->inputRecord = NULL;
					member->path = path;
					child->perPlayer[slot] = *member;
					g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
					g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + 0x60 + slot), 1);
					player->m_dwSomeOnscreenTimerTimestamp_MAYBE = 0;
					player->finished = 1;
					if (g_lpActMan->GetAction(state->cameraActID) != NULL && player->rank == 1) {
						charIdsInPlay[0] = player->team;
						charIdsInPlayCnt = 1;
					}
				}
			}
		}
		return TRUE;
	}
	if (CountCharacters() <= 1) {
		CollectCharacters();
		return TRUE;
	}
	return FALSE;
}

int FlagsLeft();
int  FlagsTaken();
int FlagTaker(UINT index);

// The player in slot 0-3, or NULL
static __inline CPlayer * SlotPlayer(UINT slot) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(slot + eACTID_SOMEPLAYERSTATE_MIN));
	if (state == NULL) {
		return NULL;
	}
	return (CPlayer *)g_lpActMan->GetAction(state->childActID);
}

// Laps times the lap length, plus the section
static __inline int RaceProgress(CPlayer * player) {
	CSysRacePathManagerMember * progress = player->racePathMember;
	return g_RacePathManager.getLapLength_MAYBE() * progress->lap + progress->section;
}

// Address: 0x00054750
// Professor K's commentary, once a frame: team changes, the ball's team, new players (seatedPlayers), and tag, race
// and graffiti milestones. profKModeSettings[0] and [3] say which clips are on for the two tracks, and
// profKClipsPlayed[0] and [3] which were played. Original bug kept: the fewest-tags test (bit 0x200) compares the
// team read at the start instead of the score it just fetched.
void CMission::UpdateProfKCommentary() {
	int ballTeam;
	UINT team = FlagsLeft();
	UINT i1;
	UINT seated;
	int previousTeam = lastFlagTeam;
	if (previousTeam != team) {
		lastFlagTeam = team;
		if (previousTeam != -1) {
			UINT clipPlayer = FlagTaker(FlagsTaken() - 1);
			if ((transmissionActive == 0 && (profKModeSettings[0] & 1)) || (transmissionActive == 0 && (profKModeSettings[3] & 1))) {
				switch (team) {
				case 1:
					playProfKClipForPlayer_MAYBE(0xA6, clipPlayer, 1);
					break;
				case 2:
					playProfKClipForPlayer_MAYBE(0xA6, clipPlayer, 2);
					break;
				default:
					playProfKClipForPlayer_MAYBE(0xA6, clipPlayer, team);
				}
			}
		}
	}
	if (g_CarriedBall.GetFirstDWORDMember() != 0) {
		int ballPlayer;
		int newTeam = -1;
		if (g_CarriedBall.GetCarrier(&ballPlayer, &ballTeam)) {
			newTeam = ballTeam;
		}
		if (lastBallTeam != newTeam) {
			if (newTeam == -1) {
				if (g_CarriedBall.GetSecondDWORDMember() == 0
					&& (IsPlayerSettingOn(0, 4) || IsPlayerSettingOn(3, 4))) {
					playProfKClipForPlayer_MAYBE(0xAC, 0, 0);
				}
			} else {
				if (transmissionActive == 0 && (profKModeSettings[0] & 2) && ballTeam == 0) {
					playProfKClipForPlayer_MAYBE(4, ballPlayer, 0);
				}
				if (transmissionActive == 0 && (profKModeSettings[3] & 2)) {
					playProfKClipForPlayer_MAYBE(0xA7, ballPlayer, 0);
				}
			}
		}
		ballState_MAYBE = g_CarriedBall.GetSecondDWORDMember();
		if (ballState_MAYBE != 1) {
			lastBallTeam = newTeam;
		}
	}

	// Players who joined since the last pass
	i1 = 0;
	seated = seatedCount;
	for (UINT i = 0; i < 4; i++) {
		CPlayer * player = SlotPlayer(i);
		if (player != NULL) {
			if (player->movementState == 0x15) {
				UINT j;
				for (j = 0; j < seated; j++) {
					if (seatedPlayers[j] == i) {
						break;
					}
				}
				if (j >= seated) {
					seatedPlayers[seated] = i;
					seated++;
				}
			} else {
				i1++;
			}
		}
	}
	if (seatedCount != seated) {
		if (i1 > 2) {
			if (transmissionActive == 0) {
				if ((profKModeSettings[0] & 8) && seatedPlayers[seatedCount] > 0) {
					playProfKClipForPlayer_MAYBE(0xD, seatedPlayers[seatedCount], 0);
				}
				if (transmissionActive == 0 && (profKModeSettings[3] & 8) && seatedPlayers[seatedCount] != -1) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(seatedPlayers[seatedCount] + eACTID_SOMEPLAYERSTATE_MIN));
					if (state != NULL) {
						CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
						if (player != NULL) {
							playProfKClip(0xD, player->charID, 0);
						}
					}
				}
			}
		} else if (i1 == 2) {
			if (transmissionActive == 0 && (profKModeSettings[0] & 0x10)) {
				CPlayer * player = SlotPlayer(0);
				if (player != NULL) {
					playProfKClip(0x18, player->charID, 0);
				}
			} else if (transmissionActive == 0 && (profKModeSettings[0] & 8) && seatedPlayers[seatedCount] > 0) {
				playProfKClipForPlayer_MAYBE(0xD, seatedPlayers[seatedCount], 0);
			}
			if (transmissionActive == 0 && (profKModeSettings[3] & 0x10)) {
				CPlayer * player = SlotPlayer(0);
				if (player != NULL) {
					playProfKClip(0x18, player->charID, 0);
				}
			} else if (transmissionActive == 0 && (profKModeSettings[3] & 8)) {
				playProfKClipForPlayer_MAYBE(0xD, seatedPlayers[seatedCount], 0);
			}
		}
		seatedCount = seated;
	}

	// First track: tag counts (TeamFlagCount)
	if (transmissionActive == 0) {
		if ((profKModeSettings[0] & 0x20) && !(profKClipsPlayed[0] & 0x20)) {
			UINT first = TeamFlagCount(0);
			UINT best = 0;
			for (UINT i = 1; i < 4; i++) {
				UINT count = TeamFlagCount(i);
				if (best < count) {
					best = count;
				}
			}
			if (best >= first + 2) {
				CPlayer * player = SlotPlayer(0);
				if (player != NULL) {
					playProfKClip(0x10, player->charID, 0);
				}
				profKClipsPlayed[0] |= 0xA0;
			}
		}
		if (transmissionActive == 0) {
			BOOL enabled = profKModeSettings[0] & 0x80;
			if (enabled && !(profKClipsPlayed[0] & 0x80)) {
				UINT first = TeamFlagCount(0);
				UINT best = 5;
				for (UINT i = 1; i < 4; i++) {
					UINT count = TeamFlagCount(i);
					if (best < count) {
						best = count;
					}
				}
				if (first >= best + 2) {
					CPlayer * player = SlotPlayer(0);
					if (player != NULL) {
						playProfKClip(0xF, player->charID, 0);
					}
					profKClipsPlayed[0] |= 0xA0;
				}
			}
			if (transmissionActive == 0 && (profKModeSettings[0] & 0x40) && !(profKClipsPlayed[0] & 0x40)) {
				int first = -10000;
				CPlayer * player = SlotPlayer(0);
				if (player != NULL) {
					first = RaceProgress(player);
				}
				int best = -10000;
				i1 = 1;
				do {
					player = SlotPlayer(i1);
					if (player != NULL) {
						int progress = RaceProgress(player);
						if (best < progress) {
							best = progress;
						}
					}
					i1++;
				} while (i1 < 4);
				if (best >= first + 20) {
					player = SlotPlayer(0);
					if (player != NULL) {
						playProfKClip(0x10, player->charID, 0);
					}
					profKClipsPlayed[0] |= 0x140;
				}
			}
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[0] & 0x100) && !(profKClipsPlayed[0] & 0x100)) {
		int first = 10000;
		CPlayer * player = SlotPlayer(0);
		if (player != NULL) {
			first = RaceProgress(player);
		}
		int best = 10000;
		i1 = 1;
		do {
			player = SlotPlayer(i1);
			if (player != NULL) {
				int progress = RaceProgress(player);
				if (best < progress) {
					best = progress;
				}
			}
			i1++;
		} while (i1 < 4);
		if (first >= best + 20) {
			player = SlotPlayer(0);
			if (player != NULL) {
				playProfKClip(0xF, player->charID, 0);
			}
			profKClipsPlayed[0] |= 0x140;
		}
	}

	// Second track: graffiti scores, tag counts and race positions
	if (transmissionActive == 0) {
		if ((profKModeSettings[3] & 0x40) && !(profKClipsPlayed[3] & 0x40)) {
			UINT best = 0;
			int bestPlayer = -1;
			for (UINT i = 0; i < 4; i++) {
				UINT score = g_lpTagManager.getGraffitiWarsScore(i);
				if (best < score) {
					best = score;
					bestPlayer = i;
				}
			}
			UINT second = 0;
			for (UINT i = 0; i < 4; i++) {
				UINT score = g_lpTagManager.getGraffitiWarsScore(i);
				if (second < score && bestPlayer != i) {
					second = score;
				}
			}
			if (best >= second + 10) {
				playProfKClipForMatchingPlayer(0xF, bestPlayer, 0);
				profKClipsPlayed[3] |= 0x240;
			}
		}
		if (transmissionActive == 0) {
			if ((profKModeSettings[3] & 0x200) && !(profKClipsPlayed[3] & 0x200)) {
				UINT lowest = 1000;
				int lowestPlayer = -1;
				for (UINT i = 0; i < 4; i++) {
					g_lpTagManager.getGraffitiWarsScore(i);
					if (lowest > team) {
						lowest = team;
						lowestPlayer = i;
					}
				}
				UINT second = 1000;
				for (UINT i = 0; i < 4; i++) {
					UINT score = g_lpTagManager.getGraffitiWarsScore(i);
					if (second > score && lowestPlayer != i) {
						second = score;
					}
				}
				if (second >= lowest + 5) {
					playProfKClipForMatchingPlayer(0x10, lowestPlayer, 0);
					profKClipsPlayed[3] |= 0x240;
				}
			}
			if (transmissionActive == 0) {
				BOOL enabled = profKModeSettings[3] & 0x80;
				if (enabled && !(profKClipsPlayed[3] & 0x80)) {
					UINT best = 0;
					int bestPlayer = -1;
					for (UINT i = 0; i < 4; i++) {
						UINT count = TeamFlagCount(i);
						if (best < count) {
							best = count;
							bestPlayer = i;
						}
					}
					UINT second = 0;
					for (UINT i = 0; i < 4; i++) {
						UINT count = TeamFlagCount(i);
						if (second < count && bestPlayer != i) {
							second = count;
						}
					}
					if (best >= second + 2) {
						playProfKClipForMatchingPlayer(0xF, bestPlayer, 0);
						profKClipsPlayed[3] |= 0x480;
					}
				}
			}
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[3] & 0x400) && !(profKClipsPlayed[3] & 0x400)) {
		int lowestPlayer = -1;
		UINT lowest = 5;
		for (UINT i = 0; i < 4; i++) {
			UINT count = TeamFlagCount(i);
			if (lowest > count) {
				lowest = count;
				lowestPlayer = i;
			}
		}
		UINT second = 5;
		for (UINT i = 0; i < 4; i++) {
			UINT count = TeamFlagCount(i);
			if (second > count && lowestPlayer != i) {
				second = count;
			}
		}
		if (second >= lowest + 2) {
			playProfKClipForMatchingPlayer(0x10, lowestPlayer, 0);
			profKClipsPlayed[3] |= 0x480;
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[3] & 0x100) && !(profKClipsPlayed[3] & 0x100)) {
		int best = -10000;
		int bestPlayer = -1;
		for (UINT i = 0; i < 4; i++) {
			CPlayer * player = SlotPlayer(i);
			if (player != NULL) {
				int progress = RaceProgress(player);
				if (best < progress) {
					best = progress;
					bestPlayer = i;
				}
			}
		}
		int second = -10000;
		for (UINT i = 0; i < 4; i++) {
			CPlayer * player = SlotPlayer(i);
			if (player != NULL) {
				int progress = RaceProgress(player);
				if (second < progress && bestPlayer != i) {
					second = progress;
				}
			}
		}
		if (best >= second + 20) {
			if (bestPlayer != -1) {
				CPlayer * player = SlotPlayer(bestPlayer);
				if (player != NULL) {
					playProfKClip(0xF, player->charID, 0);
				}
			}
			profKClipsPlayed[3] |= 0x900;
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[3] & 0x800) && !(profKClipsPlayed[3] & 0x800)) {
		int lowest = 10000;
		int lowestPlayer = -1;
		for (UINT i = 0; i < 4; i++) {
			CPlayer * player = SlotPlayer(i);
			if (player != NULL) {
				int progress = RaceProgress(player);
				if (lowest > progress) {
					lowest = progress;
					lowestPlayer = i;
				}
			}
		}
		int second = 10000;
		for (UINT i = 0; i < 4; i++) {
			CPlayer * player = SlotPlayer(i);
			if (player != NULL) {
				int progress = RaceProgress(player);
				if (second > progress && lowestPlayer != i) {
					second = progress;
				}
			}
		}
		if (second >= lowest + 20) {
			if (lowestPlayer != -1) {
				CPlayer * player = SlotPlayer(lowestPlayer);
				if (player != NULL) {
					playProfKClip(0x10, player->charID, 0);
				}
			}
			profKClipsPlayed[3] |= 0x900;
		}
	}
	if (transmissionActive == 0) {
		if ((profKModeSettings[3] & 0x20) && !(profKClipsPlayed[3] & 0x20) && m_dwOnscreenTimerFrames < 0xE10) {
			UINT best = 0;
			int bestPlayer = -1;
			for (UINT i = 0; i < 4; i++) {
				UINT score = g_lpTagManager.getGraffitiWarsScore(i);
				if (best < score) {
					best = score;
					bestPlayer = i;
				}
			}
			if (bestPlayer != -1) {
				playProfKClipForMatchingPlayer(0xE, bestPlayer, 0);
			}
			profKClipsPlayed[3] |= 0x20;
		}
		if (transmissionActive == 0) {
			if ((profKModeSettings[3] & 0x1000) && !(profKClipsPlayed[3] & 0x1000)) {
				int lapper = -1;
				for (UINT i = 0; i < 4; i++) {
					CPlayer * player = SlotPlayer(i);
					if (player != NULL && player->lap >= 1) {
						lapper = i;
					}
				}
				if (lapper != -1) {
					CPlayer * player = SlotPlayer(lapper);
					if (player != NULL) {
						playProfKClip(0x12, player->charID, 0);
					}
					profKClipsPlayed[3] |= 0x1000;
				}
			}
			if (transmissionActive == 0 && (profKModeSettings[3] & 0x2000) && !(profKClipsPlayed[3] & 0x2000)) {
				int lapper = -1;
				for (UINT i = 0; i < 4; i++) {
					CPlayer * player = SlotPlayer(i);
					if (player != NULL && player->lap >= 2) {
						lapper = i;
					}
				}
				if (lapper != -1) {
					CPlayer * player = SlotPlayer(lapper);
					if (player != NULL) {
						playProfKClip(0x14, player->charID, 0);
					}
					profKClipsPlayed[3] |= 0x2000;
				}
			}
		}
	}
}

// Address: 0x00055530
// Finishes the running mission's setup. The demo calls it with FALSE and TRUE. With FALSE it does nothing before the
// bin is loaded (setupProgress 2). Returns whether it ran.
BOOL setupMssnFromBin(BOOL loadBin) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL) {
		if (loadBin != 0) {
			mission->setupFromBin(1);
			return TRUE;
		}
		if (mission->setupProgress >= 2) {
			mission->setupFromBin(0);
			return TRUE;
		}
	}
	return FALSE;
}

// The mission loading behind this one
inline CMission * nextMission() {
	return (CMission *)g_lpActMan->GetAction(eACTID_NEXTMISSION);
}

// Whether the team is in charIdsInPlay (CollectCharacters)
inline BOOL CMission::charInPlay(UINT charId) {
	UINT n = charIdsInPlayCnt;
	UINT k;
	for (k = 0; k < charIdsInPlayCnt; k++) {
		if (charIdsInPlay[k] == charId) {
			break;
		}
	}
	return k < n;
}

// The manager of the actions that missions make by key
inline MissionManagerChildEB * actionManager() {
	return (MissionManagerChildEB *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
}

// Address: 0x0004C1A0
// Waits for a button press (bits 1 or 4), deletes the child and goes on once it's gone
void CMission::WaitDestructChild3() {
	BOOL pressed = FALSE;
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
		pressed = TRUE;
	}
	CActBase * child = g_lpActMan->GetAction(childActID);
	if (child != NULL) {
		if (pressed) {
			child->SetDelete(child);
			child->SetDeleteChild(child->m_lpChild);
		}
	} else {
		nextSwitcherFunction = 0x75;
	}
}

// Address: 0x0004C200
// Cleans up child 0x12B1 of the mission manager, makes the stage object and frees the resource list
void CMission::TearDown() {
	CMissionObjectManager * child = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
	if (child != NULL) {
		child->InitSingletons();
	}
	CStage * stage = new CStage(this, (eACTID)-1, (eACTFLAG)0, (StageBin *)stageFile);
	g_SaveData.ResetTimer((eTIMER)0);
	if (resources != NULL) {
		delete resources;
		resources = NULL;
	}
}

// Address: 0x0004C2A0
// Drops the entry's cars, deletes its action and unlinks it
void CMission::RemoveListEntry(eACTID key) {
	CActBase * manager = g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (manager != NULL) {
		for (MissionActNode * node = actNodes; node != NULL; node = node->next) {
			if (node->key == (int)key) {
				((CStageObjectManager *)manager)->DeleteCarGroupCars(node->actID);
				CActBase * act = g_lpActMan->GetAction(node->actID);
				if (act != NULL) {
					act->SetDelete(act);
					act->SetDeleteChild(act->m_lpChild);
				}
				*node->ptrToNextOfPrev = node->next;
				if (node->next != NULL) {
					node->next->ptrToNextOfPrev = node->ptrToNextOfPrev;
				} else {
					actNodesTail = node->ptrToNextOfPrev;
				}
				delete node;
				return;
			}
		}
	}
}

// Address: 0x0004C350
// Drops the cars, the action and the node of every entry in the action list
void CMission::ClearList() {
	CActBase * manager = g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	MissionActNode * node = actNodes;
	if (node != NULL) {
		do {
			MissionActNode * next = node->next;
			if (manager != NULL) {
				((CStageObjectManager *)manager)->DeleteCarGroupCars(node->actID);
			}
			CActBase * act = g_lpActMan->GetAction(node->actID);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			delete node;
			node = next;
		} while (node != NULL);
		actNodes = node;
		actNodesTail = &actNodes;
	} else {
		actNodesTail = &actNodes;
		actNodes = NULL;
	}
}

// Address: 0x0004C400
// Steps the three text slots: 0 transmissions, 1 the blocking command's text, 2 the show text list. When a text ends,
// its sequencing mode decides: 0 stops, 1 goes to the next command, 2 writes the flags and goes on, 3 writes the
// flags and stops. A following command of type 4 ends the list.
void CMission::DrawTextForFrame() {
	if (showText1Ended != 0) {
		if (showText1Delay > 0) {
			showText1Delay--;
		} else {
			switch (showText1Sequencing) {
			case 2:
				g_SaveData.WriteStateFlags((DWORD *)currentShowText1->header.writes.offset.p,
				                           currentShowText1->header.writes.count);
			case 1:
				currentShowText1 = currentShowText1 + 1;
				if (currentShowText1->args[11].i != 4) {
					if (g_Language.Get() == eLANGUAGE_JA) {
						setShowText(1, currentShowText1->args[7].i, currentShowText1->args[8].i, currentShowText1->args[g_Language.Get()].s, 0);
					} else {
						setShowText(1, currentShowText1->args[7].i, currentShowText1->args[10].i, currentShowText1->args[g_Language.Get()].s, 0);
					}
					Cmd * cmd = currentShowText1;
					showText1Active = 1;
					showText1PageCountdown = showText1PageFrames = cmd->args[9].i;
					showText1Sequencing = cmd->args[11].i;
					showText1Delay = cmd->args[12].i;
					showText1Ended = 0;
					break;
				}
				g_SaveData.WriteStateFlags((DWORD *)currentShowText1->header.writes.offset.p, currentShowText1->header.writes.count);
				goto stop1;
			case 3:
				g_SaveData.WriteStateFlags((DWORD *)currentShowText1->header.writes.offset.p, currentShowText1->header.writes.count);
			case 0:
			stop1:
				showText1Active = 0;
			default:
				showText1Ended = 0;
			}
		}
	} else if (showText1Active != 0) {
		switch (GetWindowState(1)) {
		case 3:
			if (showText1PageFrames > 0) {
				showText1PageFrames--;
			} else {
				TurnPage(1);
				showText1Ended = 1;
			}
			break;
		case 1:
			if (showText1PageCountdown > 0) {
				showText1PageCountdown--;
			} else {
				TurnPage(1);
				showText1PageCountdown = showText1PageFrames;
			}
			break;
		case 0:
			showText1Active = 0;
			break;
		}
	}

	if (transmissionEnded != 0) {
		static int s_voiceWait = 180;   // the next message lets the voice finish, for three seconds at most
		if (transmissionDelay > 0) {
			transmissionDelay--;
			s_voiceWait = 180;
		} else if ((transmissionSequencing == 1 || transmissionSequencing == 2) && currentShowTransmission[1].args[11].i != 4 &&
		           currentShowTransmission[1].args[13].i > 0 && VoiceLinePlaying() && s_voiceWait > 0) {
			s_voiceWait--;
		} else {
			s_voiceWait = 180;
			switch (transmissionSequencing) {
			case 2:
				g_SaveData.WriteStateFlags((DWORD *)currentShowTransmission->header.writes.offset.p,
				                           currentShowTransmission->header.writes.count);
			case 1:
				currentShowTransmission = currentShowTransmission + 1;
				if (currentShowTransmission->args[11].i != 4) {
					if (g_Language.Get() == eLANGUAGE_JA) {
						setShowText(0, currentShowTransmission->args[7].i, currentShowTransmission->args[8].i, currentShowTransmission->args[g_Language.Get()].s, 0);
					} else {
						setShowText(0, currentShowTransmission->args[7].i, currentShowTransmission->args[10].i, currentShowTransmission->args[g_Language.Get()].s, 0);
					}
					Cmd * cmd = currentShowTransmission;
					transmissionActive = 1;
					transmissionPageCountdown = transmissionPageFrames = cmd->args[9].i;
					transmissionSequencing = cmd->args[11].i;
					transmissionDelay = cmd->args[12].i;
					if (cmd->args[13].i > 0) {
						playVoiceLine(cmd->args[13].i);
						transmissionEnded = 0;
						break;
					}
					goto stopped;
				}
				g_SaveData.WriteStateFlags((DWORD *)currentShowTransmission->header.writes.offset.p, currentShowTransmission->header.writes.count);
				goto stop0;
			case 3:
				g_SaveData.WriteStateFlags((DWORD *)currentShowTransmission->header.writes.offset.p, currentShowTransmission->header.writes.count);
			case 0:
			stop0:
				transmissionActive = 0;
			default:
			stopped:
				transmissionEnded = 0;
			}
		}
	} else if (transmissionActive != 0) {
		switch (GetWindowState(0)) {
		case 3:
			if (transmissionPageFrames > 0) {
				transmissionPageFrames--;
			} else {
				TurnPage(0);
				transmissionEnded = 1;
			}
			break;
		case 1:
			if (transmissionPageCountdown > 0) {
				transmissionPageCountdown--;
			} else {
				TurnPage(0);
				transmissionPageCountdown = transmissionPageFrames;
			}
			break;
		case 0:
			transmissionActive = 0;
			break;
		}
	}

	if (showTextEnded != 0) {
		if (showTextSequencingDelay > 0) {
			showTextSequencingDelay--;
			return;
		}
		switch (sequencingMode) {
		case 2:
			g_SaveData.WriteStateFlags((DWORD *)currentShowText->header.writes.offset.p,
			                           currentShowText->header.writes.count);
		case 1:
			currentShowText = currentShowText + 1;
			if (currentShowText->args[10].i != 4) {
				if (g_Language.Get() == eLANGUAGE_JA) {
					setShowText(2, 0, currentShowText->args[7].i, currentShowText->args[g_Language.Get()].s, 0);
				} else {
					setShowText(2, 0, currentShowText->args[9].i, currentShowText->args[g_Language.Get()].s, 0);
				}
				Cmd * cmd = currentShowText;
				showTextActive = 1;
				showTextPageCountdown = showTextPageFrames = cmd->args[8].i;
				sequencingMode = cmd->args[10].i;
				showTextSequencingDelay = cmd->args[11].i;
				showTextEnded = 0;
				return;
			}
			g_SaveData.WriteStateFlags((DWORD *)currentShowText->header.writes.offset.p, currentShowText->header.writes.count);
			goto stop2;
		case 3:
			g_SaveData.WriteStateFlags((DWORD *)currentShowText->header.writes.offset.p, currentShowText->header.writes.count);
		case 0:
		stop2:
			showTextActive = 0;
		default:
			showTextEnded = 0;
		}
	} else if (showTextActive != 0) {
		switch (GetWindowState(2)) {
		case 3:
			if (showTextPageFrames > 0) {
				showTextPageFrames--;
			} else {
				TurnPage(2);
				showTextEnded = 1;
			}
			break;
		case 1:
			if (showTextPageCountdown > 0) {
				showTextPageCountdown--;
			} else {
				TurnPage(2);
				showTextPageCountdown = showTextPageFrames;
			}
			break;
		case 0:
			showTextActive = 0;
			break;
		}
	}
}

// Address: 0x0004C8E0
void CMission::SetOverlay0Flag(Cmd * cmd) {
	SetPlayerOverlayFlag(cmd->args, 1);
}

// Address: 0x0004C900
void CMission::ClearOverlay0Flag(Cmd * cmd) {
	SetPlayerOverlayFlag(cmd->args, 0);
}

// Address: 0x0004C920
void CMission::ScriptFadeOn(Cmd * cmd) {
	ScriptFade(cmd->args, 1);
}

// Address: 0x0004C940
void CMission::ScriptFadeOff(Cmd * cmd) {
	ScriptFade(cmd->args, 0);
}

// Address: 0x0004C960
// Sets the mission's flags on the game and refreshes every player camera
void CMission::SetGameFlags() {
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONFLAGS1, layout->missionFlags[0]);
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL) {
				camera->ShowFlagOverlays();
			}
		}
	}
}

// Address: 0x0004C9C0
// SetGameFlags with the mission flags cleared
void __cdecl ClearGameFlags() {
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONFLAGS1, 0);
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL) {
				camera->ShowFlagOverlays();
			}
		}
	}
}

// Address: 0x0004CA20
// Takes the pause screen options from the command (intro flag, marquee text, game type) and the map objects from the
// bin
void CMission::setPauseOptions(Cmd * args) {
	pauseOptions.showPauseIntro = args->args[8].i;
	pauseOptions.pauseMarquee = args->args[g_Language.Get()].s;
	pauseOptions.pauseGameType = args->args[9].i;
	pauseOptions.pauseOption6_MAYBE = args->args[10].i;
	pauseOptions.pauseOption7_MAYBE = args->args[11].i;
	if (layout->mapObjects.offset.p != NULL) {
		pauseOptions.mapObjects = (MapObject *)layout->mapObjects.offset.p;
		pauseOptions.mapObjectCnt = layout->mapObjects.count;
	}
}

// Address: 0x0004CA90
// Ranks the players of a race from 1 by laps, then section, then distance (lower is better). Dead players get the
// last living player's rank.
void CMission::RankRace() {
	UINT count = 0;
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (state->state != 0xB) {
					int progress = player->racePathMember->lap;
					if (player->lap < progress) {
						player->lap = progress;
					}
					count++;
					player->rank = 0;
				} else {
					player->rank = -1;
				}
			}
		}
	}
	for (UINT placed = 0; placed < count; placed++) {
		int best4C = -100;
		int best44 = -100;
		float best48 = 10000.0f;
		int bestId = -1;
		for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL && player->rank == 0) {
					CSysRacePathManagerMember * progress = player->racePathMember;
					if (progress->lap > best4C) {
						best44 = progress->section;
						best4C = progress->lap;
						best48 = progress->distance;
						bestId = id;
					} else if (progress->lap == best4C) {
						if (progress->section > best44) {
							best4C = progress->lap;
							best48 = progress->distance;
							best44 = progress->section;
							bestId = id;
						} else if (progress->section == best44 && progress->distance < best48) {
							best4C = progress->lap;
							best48 = progress->distance;
							best44 = progress->section;
							bestId = id;
						}
					}
				}
			}
		}
		if (bestId >= 0) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)bestId);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					player->rank = placed + 1;
				}
			}
		}
	}
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->rank < 0) {
				player->rank = count;
			}
		}
	}
}

// Address: 0x0004CC80
// TRUE when every player present has lost or is dead. Also stamps the onscreen timer into each player.
UINT CMission::EveryoneLostOrDead_MAYBE() {
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			if (state->controller != -1 && state->state != 0xB && state->state != 0xC) {
				return 0;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				player->m_dwSomeOnscreenTimerTimestamp_MAYBE = m_dwOnscreenTimerFrames;
			}
		}
	}
	return 1;
}

// Address: 0x0004CCF0
// Counts the distinct teams of the living players. A dead player loses its rank and sees the menu overlay.
UINT CMission::CountCharacters() {
	int seen[4];
	UINT count = 0;
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (state->state == 0xB) {
					if (player->rank >= 0) {
						PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
						if (camera != NULL) {
							ShowWindowMenu(camera->textOverlayID_MAYBE, 8);
						}
						player->rank = -1;
					}
				} else {
					UINT k;
					for (k = 0; k < count; k++) {
						if (seen[k] == player->team) {
							break;
						}
					}
					if (k >= count) {
						seen[count] = player->team;
						count++;
					}
				}
			}
		}
	}
	return count;
}

// Address: 0x0004CDC0
// Collects the distinct teams of the living players into charIdsInPlay
void CMission::CollectCharacters() {
	charIdsInPlayCnt = 0;
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && state->state != 0xB) {
				UINT n = charIdsInPlayCnt;
				UINT k;
				for (k = 0; k < charIdsInPlayCnt; k++) {
					if (charIdsInPlay[k] == player->team) {
						break;
					}
				}
				if (k >= n) {
					charIdsInPlay[n] = player->team;
					charIdsInPlayCnt++;
				}
			}
		}
	}
}

// Address: 0x0004CE60
// Makes every living player dance
void CMission::PlayVictoryDances() {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && state->state != 0xB) {
				player->willPlayVictoryDance = TRUE;
			}
		}
	}
}

// Address: 0x0004CEB0
// Frees everything the mission allocated from its bin: portals, regions, warps, teleporters, object and stationary
// car lists, show text slots and the action list
void CMission::FreeBinData() {
	if (portalsAllocated != NULL) {
		for (UINT i = 0; i < layout->portals_MAYBE.count; i++) {
			if (portalsAllocated[i] != 0) {
				g_PortalManager.freePortal(portalsAllocated[i]);
			}
		}
		delete portalsAllocated;
		portalsAllocated = NULL;
	}
	if (planeRegionsAllocated != NULL) {
		for (UINT i = 0; i < layout->planeRegions.count; i++) {
			if (planeRegionsAllocated[i] != 0) {
				g_PlaneRegionManager.freePlaneRegion(planeRegionsAllocated[i]);
			}
		}
		delete planeRegionsAllocated;
		planeRegionsAllocated = NULL;
	}
	if (boxRegionListsAllocated != NULL) {
		for (UINT i = 0; i < layout->boxRegionLists.count; i++) {
			if (boxRegionListsAllocated[i] != 0) {
				g_BoxRegionManager.freeBoxRegion((unsigned *)boxRegionListsAllocated[i]);
			}
		}
		delete boxRegionListsAllocated;
		boxRegionListsAllocated = NULL;
	}
	if (exitNameRegionsAllocated != NULL) {
		for (UINT i = 0; i < layout->exitNameRegions.count; i++) {
			if (exitNameRegionsAllocated[i] != 0) {
				g_ExitNameRegionManager.freeExitNameRegion(exitNameRegionsAllocated[i]);
			}
		}
		delete exitNameRegionsAllocated;
		exitNameRegionsAllocated = NULL;
	}
	if (racePathListsAllocated != NULL) {
		for (UINT i = 0; i < layout->racePathLists.count; i++) {
			if (racePathListsAllocated[i] != 0) {
				g_RacePathManager.freeRacePath(racePathListsAllocated[i]);
			}
		}
		delete racePathListsAllocated;
		racePathListsAllocated = NULL;
	}
	if (cameraRegionsAllocated != NULL) {
		for (UINT i = 0; i < layout->cameraRegions.count; i++) {
			if (cameraRegionsAllocated[i] != 0) {
				g_CameraRegionManager.freeCameraRegion(cameraRegionsAllocated[i]);
			}
		}
		delete cameraRegionsAllocated;
		cameraRegionsAllocated = NULL;
	}
	if (deathWarpsAllocated != NULL) {
		for (UINT i = 0; i < layout->deathWarps.count; i++) {
			if (deathWarpsAllocated[i] != 0) {
				g_DeathWarpManager.freeDeathWarp(deathWarpsAllocated[i]);
			}
		}
		delete deathWarpsAllocated;
		deathWarpsAllocated = NULL;
	}
	if (teleportersAllocated != NULL) {
		for (UINT i = 0; i < layout->teleporters.count; i++) {
			if (teleportersAllocated[i] != 0) {
				g_TeleporterManager.freeTeleporter(teleportersAllocated[i]);
			}
		}
		delete teleportersAllocated;
		teleportersAllocated = NULL;
	}
	if (challengeRegionListsAllocated != NULL) {
		for (UINT i = 0; i < layout->challengeRegionLists.count; i++) {
			if (challengeRegionListsAllocated[i] != 0) {
				g_ChallengeRegionManager.freeChallengeRegion(challengeRegionListsAllocated[i]);
			}
		}
		delete challengeRegionListsAllocated;
		challengeRegionListsAllocated = NULL;
	}
	if (enemyGroupListsAllocated != NULL) {
		for (UINT i = 0; i < layout->enemyGroupLists_MAYBE.count; i++) {
			if (enemyGroupListsAllocated[i].items != NULL) {
				delete enemyGroupListsAllocated[i].items;
			}
		}
		delete enemyGroupListsAllocated;
		enemyGroupListsAllocated = NULL;
	}
	if (objectListsAllocated != NULL) {
		for (UINT i = 0; i < layout->objectLists.count; i++) {
			UINT k = 0;
			if (objectListsAllocated[i].items != NULL) {
				for (; k < objectListsAllocated[i].count; k++) {
					CActBase * act = g_lpActMan->GetAction(objectListsAllocated[i].items[k]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete objectListsAllocated[i].items;
			}
		}
		delete objectListsAllocated;
		objectListsAllocated = NULL;
	}
	if (stationaryCarsListsAllocated != NULL) {
		for (UINT i = 0; i < layout->stationaryCarsLists.count; i++) {
			UINT k = 0;
			if (stationaryCarsListsAllocated[i].items != NULL) {
				for (; k < stationaryCarsListsAllocated[i].count; k++) {
					CActBase * act = g_lpActMan->GetAction(stationaryCarsListsAllocated[i].items[k]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete stationaryCarsListsAllocated[i].items;
			}
		}
		delete stationaryCarsListsAllocated;
		stationaryCarsListsAllocated = NULL;
	}
	if (pickupListsAllocated != NULL) {
		delete pickupListsAllocated;
		pickupListsAllocated = NULL;
	}
	if (graffitiSoulsAllocated != NULL) {
		delete graffitiSoulsAllocated;
		graffitiSoulsAllocated = NULL;
	}
	if (tagListActIDs != NULL) {
		delete tagListActIDs;
		tagListActIDs = NULL;
	}
	if (talkCharactersAllocated != NULL) {
		delete talkCharactersAllocated;
		talkCharactersAllocated = NULL;
	}
	if (pedestrianListsAllocated != NULL) {
		delete pedestrianListsAllocated;
		pedestrianListsAllocated = NULL;
	}
	if (mysteryTapesAllocated != NULL) {
		delete mysteryTapesAllocated;
		mysteryTapesAllocated = NULL;
	}
	if (showText1Active != 0) {
		EndWindow(1);
	}
	if (transmissionActive != 0) {
		EndWindow(0);
	}
	if (showTextActive != 0) {
		EndWindow(2);
	}
	ClearList();
}

// Address: 0x0004D460
// Fills the pause screen's summary: tag counts, the bin's item weights (as words) and the pause intro flag
void CMission::FillMissionStats(MissionStats * out) {
	if (out != NULL) {
		out->totalTags = g_lpTagManager.getTotalTagCount();
		out->finishedTags = g_lpTagManager.getFinishedTagCount(FALSE);
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			manager->GetCounts(&out->objectsDefeated, &out->objectsTotal);
			out->extraCount_MAYBE = 0;
		}
		for (UINT i = 0; i < 4; i++) {
			for (UINT j = 0; j < 8; j++) {
				out->itemWeightsWithCamera[i][j] = layout->playerItemWeights[i * 8 + j];
				out->itemWeightsWithoutCamera[i][j] = layout->playerItemWeights[0x20 + i * 8 + j];
			}
		}
		out->pauseOptions = &pauseOptions;
	}
}

// Address: 0x0004D5F0
// Fills buf with unlocked characters in charIds order: five going up from the first player's character, then the four
// before it going down. Returns how many distinct ones.
UINT CMission::populateSomeCharIdArray(ePLAYERCHARID * buf) {
	UINT count = 0;
	ePLAYERCHARID current = (ePLAYERCHARID)g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
	UINT start;
	for (start = 0; start < 32; start++) {
		if (charIds[start] == current) {
			break;
		}
	}
	UINT up = start - 1;
	for (UINT n = 0; n < 5; n++) {
		do {
			up = (up + 1) & 0x1F;
		} while (!g_SaveData.IsCharacterUnlocked(charIds[up]));
		UINT k;
		for (k = 0; k < count; k++) {
			if (buf[k] == charIds[up]) {
				break;
			}
		}
		if (k == count) {
			buf[count] = charIds[up];
			count++;
		}
	}
	UINT down = start;
	for (UINT n = 0; n < 4; n++) {
		do {
			down = (down - 1) & 0x1F;
		} while (!g_SaveData.IsCharacterUnlocked(charIds[down]));
		UINT k;
		for (k = 0; k < count; k++) {
			if (buf[k] == charIds[down]) {
				break;
			}
		}
		if (k == count) {
			buf[count] = charIds[down];
			count++;
		}
	}
	return count;
}

// Address: 0x0004D740
// Deletes the player states of controllers 2 to 4 and their children
void CMission::setDeleteSomePlayerStates() {
	for (UINT i = 1; i < 4; i++) {
		CActBase * state = g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			state->SetDelete(state);
			state->SetDeleteChild(state->m_lpChild);
		}
	}
}

// Address: 0x0004D790
// Whether any bit of mask is set in the player's setting. FALSE during a transmission.
int CMission::IsPlayerSettingOn(int index, UINT mask) {
	if (transmissionActive == 0 && (profKModeSettings[index] & mask) != 0) {
		return 1;
	}
	return 0;
}

// Address: 0x0004D7C0
// Plays a ProfK clip as the character of the controller's player
void CMission::playProfKClipForPlayer_MAYBE(UINT clipID, UINT playerID, UINT flags_MAYBE) {
	if (playerID != 0xFFFFFFFF) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(playerID + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				playProfKClip(clipID, player->charID, flags_MAYBE);
			}
		}
	}
}

// Address: 0x0004D810
// Plays a ProfK clip as the character of the first player on team matchOn
void CMission::playProfKClipForMatchingPlayer(UINT clipID, int matchOn, UINT flags_MAYBE) {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->team == matchOn) {
				playProfKClip(clipID, player->charID, flags_MAYBE);
				return;
			}
		}
	}
}

// Address: 0x0004D880
void CMission::setManyPlayerStateFieldsToOne() {
	g_lpActMan->DrawSkip();
	for (int id = eACTID_SOMEPLAYERSTATE_MIN; id <= 0x2B; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			state->setSomeFieldToOne();
		}
	}
	playerFieldsSet = 1;
}

inline CResourceManager::CResourceManager() {
	m_lpFront = 0;
	m_lpBack = &m_lpFront;
}

inline CResourceManager::~CResourceManager() {
	FreeAllResources();
}

// Address: 0x0004D8C0
inline void CResourceManager::CreateResource(eRESTYPE resType, DWORD dwResId) {
	ResourceNode * node = new ResourceNode;
	node->resType = resType;
	node->dwResId = dwResId;
	// m_lpBack and lpPrevious point to the link to patch
	*m_lpBack = node;
	node->lpPrevious = m_lpBack;
	m_lpBack = &node->lpNext;
	node->lpNext = NULL;
}

// Address: 0x0004D900
void CResourceManager::FreeResource(eRESTYPE resType, DWORD dwResId) {
	ResourceNode * node = m_lpFront;
	if (node != NULL) {
		while (node->resType != resType || node->dwResId != dwResId) {
			node = node->lpNext;
			if (node == NULL) {
				return;
			}
		}
		FileFree((eFILETYPE)node->resType, node->dwResId);
		*node->lpPrevious = node->lpNext;
		ResourceNode * next = node->lpNext;
		if (next != NULL) {
			next->lpPrevious = node->lpPrevious;
		} else {
			m_lpBack = node->lpPrevious;
		}
		delete node;
	}
}

// Address: 0x0004D970
// Frees the loaded resources that aren't in the list. Types 0, 3, 4 and 0x1D always stay. The four players'
// characters stay if the list asks for the current players.
void CResourceManager::FreeUnusedResources(Resource * lpResources, UINT count) {
	ResourceNode * node = m_lpFront;
	while (node != NULL) {
		eRESTYPE type = node->resType;
		ResourceNode * next = node->lpNext;
		switch ((UINT)type) {
		case 0:
		case 3:
		case 4:
		case 0x1D:
			break;
		case 2: {
			UINT k;
			for (k = 0; k < count; k++) {
				if (lpResources[k].resType == 2 && lpResources[k].dwResId == node->dwResId) {
					break;
				}
			}
			if (k < count) {
				break;
			}
			for (k = 0; k < count; k++) {
				if (lpResources[k].resType == 1) {
					break;
				}
			}
			if (k < count) {
				UINT player;
				for (player = 0; player < 4; player++) {
					if (node->dwResId == g_lpActMan->GetGlobal((eGLOBAL)(player + eGLOBAL_CHARID_P1))) {
						break;
					}
				}
				if (player < 4) {
					break;
				}
				FreeResource(node->resType, node->dwResId);
			} else {
				FreeResource(eRESTYPE_CHARACTER, node->dwResId);
			}
			break;
		}
		default: {
			UINT k;
			for (k = 0; k < count; k++) {
				if (type == lpResources[k].resType && node->dwResId == lpResources[k].dwResId) {
					break;
				}
			}
			if (k < count) {
				break;
			}
			FreeResource(type, node->dwResId);
			break;
		}
		}
		node = next;
	}
}

// Address: 0x0004DAA0
void CResourceManager::FreeAllResources() {
	ResourceNode * node = m_lpFront;
	while (node != NULL) {
		ResourceNode * next = node->lpNext;
		FileFree((eFILETYPE)node->resType, node->dwResId);
		delete node;
		node = next;
	}
	m_lpBack = &m_lpFront;
	m_lpFront = NULL;
}

// Address: 0x0004DAE0
// Frees the loaded characters that aren't in keepIds
void CResourceManager::FreeCharacter_MAYBE(UINT * keepIds, UINT idCount) {
	ResourceNode * node = m_lpFront;
	while (node != NULL) {
		ResourceNode * next = node->lpNext;
		if (node->resType == eRESTYPE_CHARACTER) {
			UINT k;
			for (k = 0; k < idCount; k++) {
				if (node->dwResId == keepIds[k]) {
					break;
				}
			}
			if (k >= idCount) {
				FreeResource(eRESTYPE_CHARACTER, node->dwResId);
			}
		}
		node = next;
	}
}

// Address: 0x0004E930
// Creates the mission (action 9) under the mission manager and stores its id there
void __cdecl MissionCreate(UINT chapter, UINT idDigits34, BOOL alwaysFalse) {
	CMissionManager * mgr = (CMissionManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (mgr != NULL) {
		new CMission(mgr, eACTID_MISSION, (eACTFLAG)0, chapter, idDigits34, alwaysFalse);
		mgr->missionActID = eACTID_MISSION;
	}
}

// Address: 0x0004E9B0
// MissionCreate for the next mission (action 0xA)
void __cdecl createMission(UINT chapter, UINT mssnDigits34, BOOL alwaysFalse) {
	CMissionManager * mgr = (CMissionManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (mgr != NULL) {
		new CMission(mgr, eACTID_NEXTMISSION, (eACTFLAG)0, chapter, mssnDigits34, alwaysFalse);
		mgr->missionActID = eACTID_NEXTMISSION;
	}
}

// Address: 0x0004EA30
// Whether the first two setup steps are done
BOOL IsMissionSetUp() {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0004EA50
void FillPauseSummary(MissionStats * out) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL) {
		mission->FillMissionStats(out);
	}
}

// Address: 0x0004EA70
// The mission's fifth flag word inverted, or all ones without a mission
UINT getMissionFlags5Inverted() {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	UINT flags = 0xFFFFFFFF;
	if (mission != NULL) {
		flags = ~mission->layout->missionFlags[4];
	}
	return flags;
}

// Address: 0x0004EAA0
// Texture stage key for a draw kind: 0x100 for 0, 0x101 for 1, else -1.
int TextureKeyForKind(int kind) {
	switch (kind) {
	case 0:
		return 0x100;
	case 1:
		return 0x101;
	}
	return -1;
}

// Address: 0x0004EAC0
void getSmthFromInactiveMssnStg(int animGroup) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->stageFile != NULL) {
		((StageBin *)mission->stageFile)->SetAnimGroup(animGroup);
	}
}

// Address: 0x0004EAF0
// Resets the per-controller and per-player globals, the stamina globals and the saved can count
void __cdecl resetSomeGlobals() {
	for (UINT i = 0; i < 0x20; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SPAWNPOSINDEX_BASE + i), i);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + i), (DWORD)-1);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + 0x40 + i), (DWORD)-1);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + 0x60 + i), 0);
	}
	for (UINT i = 0; i < 0x20; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SOMESTAMINA_BASE + i), (DWORD)-1);
	}
	g_lpActMan->SetGlobal(eGLOBAL_SAVEDCANCOUNT, 0);
}

// Address: 0x0004EB80
// Whether any bit of mask is set in profKModeSettings[byteIndex] (a dword index). FALSE during a transmission.
BOOL testProfKMode(UINT byteIndex, UINT mask) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->transmissionActive == 0 && (mission->profKModeSettings[byteIndex] & mask)) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0004EBC0
// Finds the first player in the default state who pressed button 1 on a connected pad, and stores its controller
// index
BOOL FindPressedController(UINT * out) {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL && state->controller != -1 && state->state == 0
			&& (g_inputs[state->controller].pressedButtonMask & 1) && g_inputs[state->controller].connected != 0) {
			*out = state->controller;
			if (*out == 4) {
				*out = g_activeController_MAYBE;
			}
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0004EC30
// Finds the first player whose pad is disconnected in a state the mission can wait in (0, 7, or 0xB if the bin allows
// several controllers), and stores its controller index
BOOL __cdecl getSomeController_MAYBE(UINT * out) {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL && state->controller != -1) {
			CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
			if (mission != NULL
				&& (state->state == 0 || state->state == 7 || (state->state == 0xB && mission->layout->multipleControllers != 0))
				&& g_inputs[state->controller].connected == 0) {
				*out = state->controller;
				if (*out == 4) {
					*out = g_activeController_MAYBE;
				}
				return TRUE;
			}
		}
	}
	return FALSE;
}

// The key editor's fields, at offset 0x44 in the manager
struct MissionKeyEditorFields {
	UINT   execSwitchValue;       // 0x44
	BOOL   titleFileLoaded;       // 0x48, the destructor frees the title file
	BOOL   needsToResetSomeGlobals; // 0x4C
	DWORD  missionActID;
	UINT   highlightedPlayer;     // 0x54
	UINT   decrementHeldFrames;   // 0x58, frames the left/right key has been held
	UINT   incrementHeldFrames;   // 0x5C
	UINT   keyStringIndices[4];   // 0x60
	UINT   keyIntIndices[4];      // 0x70
	DWORD  keyEditable[4];
	void * playerBlocks[4];           // per-player allocations
	UINT   keyDataEnd_MAYBE[4];
};

// Pad input of the key editor (steps 0xB and 0x11): left and right (0x1000, 0x2000) pick the player, 0x4000 and
// 0x8000 step the key number down and up (0..99), repeating every frame after 15 frames
static inline void MoveKeyHighlight(CMissionManager * mgr) {
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x1000) != 0 && mgr->highlightedPlayer > 0) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer = mgr->highlightedPlayer - 1;
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x2000) != 0 && mgr->highlightedPlayer < 3) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer = mgr->highlightedPlayer + 1;
	}
}

static inline void MoveKeyHighlight(MissionKeyEditorFields * mgr) {
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x1000) != 0 && mgr->highlightedPlayer > 0) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer = mgr->highlightedPlayer - 1;
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x2000) != 0 && mgr->highlightedPlayer < 3) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer = mgr->highlightedPlayer + 1;
	}
}

static __forceinline void EditKeyNumber(CMissionManager * mgr, UINT player, BOOL active) {
	if (active && mgr->highlightedPlayer == player) {
		if ((g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) != 0) {
			if ((mgr->decrementHeldFrames > 0xF || (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) != 0)
				&& mgr->keyIntIndices[player] > 0) {
				mgr->keyIntIndices[player] = mgr->keyIntIndices[player] - 1;
			}
			mgr->decrementHeldFrames = mgr->decrementHeldFrames + 1;
		} else {
			mgr->decrementHeldFrames = 0;
		}
		if ((g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) != 0) {
			if ((mgr->incrementHeldFrames > 0xF || (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) != 0)
				&& mgr->keyIntIndices[player] < 99) {
				mgr->keyIntIndices[player] = mgr->keyIntIndices[player] + 1;
			}
			mgr->incrementHeldFrames = mgr->incrementHeldFrames + 1;
		} else {
			mgr->incrementHeldFrames = 0;
		}
	}
}

static __forceinline void EditKeyNumber(MissionKeyEditorFields * mgr, UINT player, BOOL active) {
	if (active && mgr->highlightedPlayer == player) {
		if ((g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) != 0) {
			if ((mgr->decrementHeldFrames > 0xF || (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) != 0)
				&& mgr->keyIntIndices[player] > 0) {
				mgr->keyIntIndices[player] = mgr->keyIntIndices[player] - 1;
			}
			mgr->decrementHeldFrames = mgr->decrementHeldFrames + 1;
		} else {
			mgr->decrementHeldFrames = 0;
		}
		if ((g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) != 0) {
			if ((mgr->incrementHeldFrames > 0xF || (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) != 0)
				&& mgr->keyIntIndices[player] < 99) {
				mgr->keyIntIndices[player] = mgr->keyIntIndices[player] + 1;
			}
			mgr->incrementHeldFrames = mgr->incrementHeldFrames + 1;
		} else {
			mgr->incrementHeldFrames = 0;
		}
	}
}

// Deletes the mission manager and its children. NULL is fine.
static inline void DeleteManager(CMissionManager * self) {
	if (self != NULL) {
		self->SetDelete(self);
		self->SetDeleteChild(self->m_lpChild);
	}
}

// Address: 0x0004ECD0
// Makes the manager's eight children, picks the first step from global 0xB (0 loading, 1 title demo, 2 debug key
// editor) and clears the per-player allocations
CMissionManager::CMissionManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag)
	: CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x20000);
	this->needsToResetSomeGlobals = 0;
	new CPlayerSlots(this, eACTID_MISSIONMANAGERCHILD_0xB, eFLAGLIST_MISSION);
	new CLightingAction(this, eACTID_MISSIONMANAGERCHILD_0xE7, (eACTFLAG)0);
	new CEffectManager(this, eACTID_EFFECTMANAGER, (eACTFLAG)0x20, 1);
	new CMessageWindowManager(this, eACTID_MISSIONMANAGERCHILD_0x1165,
		(eACTFLAG)(eACTFLAG_NODRAWPHASE2 | eACTFLAG_SKIPDRAWINGSOMETHING | eACTFLAG_CAMERA));
	new CMissionOverlay(this, eACTID_MISSIONOVERLAY,
		(eACTFLAG)(eACTFLAG_NODRAWPHASE2 | eACTFLAG_SKIPDRAWINGSOMETHING | eACTFLAG_CAMERA));
	new CMissionObjectManager(this, eACTID_MISSIONOBJECTMANAGER, (eACTFLAG)0);
	new CVoiceQueue(this, eACTID_MISSIONMANAGERCHILD_0xE9, (eACTFLAG)0);
	new CSoundSources(this, eACTID_MISSIONMANAGERCHILD_0xEA, (eACTFLAG)0);
	this->missionActID = 9;
	switch (g_lpActMan->GetGlobal((eGLOBAL)0xB)) {
	case 0:
		this->execSwitchValue = 0;
		break;
	case 1:
		this->execSwitchValue = 0x12;
		break;
	case 2:
		this->execSwitchValue = 10;
		break;
	}
	this->titleFileLoaded = 0;
	for (UINT i = 0; i < 4; i++) {
		this->playerBlocks[i] = NULL;
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SETBYMSSNMGR_BASE + i), 0);
	}
}

// Address: 0x0004EF00
// Frees the per-player allocations and the title file.
CMissionManager::~CMissionManager() {
	for (UINT i = 0; i < 4; i++) {
		if (this->playerBlocks[i] != NULL) {
			VirtualFree(this->playerBlocks[i], 0, 0x8000);
		}
	}
	if (this->titleFileLoaded != 0) {
		FileFree(eFILETYPE_TITLE, 0);
	}
}

// The manager's 21 steps, by execSwitchValue
extern void (__fastcall * stepTable[21])(CMissionManager *);

// Address: 0x0004EF90
// Runs the current step
void CMissionManager::Exec0Default() {
	UINT step = execSwitchValue;
	if (step < 0x15) {
		stepTable[step](this);
	}
}

// Address: 0x0004EFA0
// Step 0: starts loading the first mission.
void __fastcall missionSteps::loadFirstMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
	if (g_lpActMan->GetGlobal(eGLOBAL_ISENDING) != 0) {
		g_lpProgress->Show(1, 0);
		mgr->execSwitchValue = 1;
		return;
	}
	g_lpProgress->Show(0, 1);
	mgr->execSwitchValue = 1;
}

// Address: 0x00055590
// Step 1: once the mission has loaded, finishes the setup and removes the loading screen
void __fastcall missionSteps::finishMissionLoad(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		if (mgr->needsToResetSomeGlobals != 0) {
			resetSomeGlobals();
			mgr->needsToResetSomeGlobals = 0;
		}
		mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		if (mission != NULL && mission->setupProgress >= 2) {
			mission->setupFromBin(0);
			mgr->missionActID = 9;
			mgr->execSwitchValue = 7;
			g_lpProgress->Hide();
			return;
		}
	}
}

// Address: 0x0004F010
// Step 2: loads the next mission, the old one is gone
void __fastcall missionSteps::loadNextMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_NEXTMISSIONDIGITS34), FALSE);
	g_lpProgress->Show(0, 1);
	mgr->execSwitchValue = 3;
}

// Address: 0x0004F060
// Step 4: once the old mission is gone, shows the loading screen.
void __fastcall missionSteps::waitOldMissionGone(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	if (g_lpActMan->GetAction(eACTID_MISSION) == NULL) {
		if (g_lpActMan->GetGlobal((eGLOBAL)10) != 0) {
			g_lpProgress->Show(1, 0);
			mgr->execSwitchValue = 5;
			return;
		}
		g_lpProgress->Show(0, 1);
		mgr->execSwitchValue = 5;
	}
}

// Address: 0x0004F0B0
// Step 5: waits for the new mission to finish loading.
void __fastcall missionSteps::waitNextMissionLoad(CMissionManager * manager) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_NEXTMISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		manager->execSwitchValue = 6;
	}
}

// Address: 0x00055600
// Step 6: replaces the old mission with the next one
void __fastcall missionSteps::swapInNextMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	g_lpActMan->SwapActID(eACTID_MISSION, eACTID_NEXTMISSION);
	if (mgr->needsToResetSomeGlobals != 0) {
		resetSomeGlobals();
		mgr->needsToResetSomeGlobals = 0;
	}
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		mission->setupFromBin(0);
		mgr->missionActID = 9;
		mgr->execSwitchValue = 7;
		g_lpProgress->Hide();
		return;
	}
}

// Address: 0x0004F0E0
// Step 7: the mission runs. Once it's gone, ends the manager if there is no next mission, or loads the next one
// (0x60, the chapter intro, reloads the shared textures first). If a replacement exists, waits for the old one to go.
void __fastcall missionSteps::runMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	CMission * next = (CMission *)g_lpActMan->GetAction(eACTID_NEXTMISSION);
	if (mission != NULL) {
		if (next != NULL) {
			mgr->execSwitchValue = 4;
		}
		return;
	}
	DWORD digits = g_lpActMan->GetGlobal(eGLOBAL_NEXTMISSIONDIGITS34);
	if (digits == 0xFFFFFFFF) {
		if (manager != NULL) {
			manager->SetDelete(manager);
			manager->SetDeleteChild(manager->m_lpChild);
		}
		return;
	}
	if (digits == 0x60) {
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
		g_ResourceManager.FreeAllResources();
		mgr->execSwitchValue = 8;
		return;
	}
	mgr->execSwitchValue = 2;
}

// Address: 0x0004F180
// Step 8: queues the pressor texture file once nothing is being read
void __fastcall missionSteps::queuePressorTexture(CMissionManager * manager) {
	if (!IsReadPending()) {
		if (FileQueue(eFILETYPE_MARKPRESSORTEX, 2)) {
			manager->execSwitchValue = 9;
			g_lpProgress->Show(0, 1);
		}
	}
}

// Address: 0x0004F1C0
// Step 9: waits for the pressor texture file.
void __fastcall missionSteps::waitPressorTexture(CMissionManager * manager) {
	if (FileCheck(eFILETYPE_MARKPRESSORTEX, 2)) {
		manager->execSwitchValue = 2;
	}
}

// Address: 0x0004F1E0
// Step 0xA (debug key editor, apparently unused): starts on the four players' characters
void __fastcall missionSteps::startDebugKeyEditor_MAYBE(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	mgr->keyStringIndices[0] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1) + 1;
	mgr->keyStringIndices[1] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P2) + 1;
	mgr->keyStringIndices[2] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P3) + 1;
	mgr->keyStringIndices[3] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P4) + 1;
	mgr->keyIntIndices[0] = 0;
	mgr->keyIntIndices[1] = 0;
	mgr->keyIntIndices[2] = 0;
	mgr->keyIntIndices[3] = 0;
	mgr->highlightedPlayer = 0;
	mgr->decrementHeldFrames = 0;
	mgr->incrementHeldFrames = 0;
	mgr->execSwitchValue = 0xB;
}

// Address: 0x0004F250
// Step 0xB (debug key editor, apparently unused): the pad picks a player and the number of its key file
// (D:\KeyNN.dat). The third button loads the four files into the globals and goes to step 0xC. If one is missing,
// frees them all and stays here.
void __fastcall missionSteps::runDebugKeyEditor_MAYBE(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	MoveKeyHighlight(mgr);
	EditKeyNumber(mgr, 0, mgr->keyStringIndices[0] > 0);
	EditKeyNumber(mgr, 1, mgr->keyStringIndices[1] > 0);
	EditKeyNumber(mgr, 2, mgr->keyStringIndices[2] > 0);
	EditKeyNumber(mgr, 3, mgr->keyStringIndices[3] > 0);
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 4) != 0) {
		BOOL failed = FALSE;
		for (UINT i = 0; i < 4; i++) {
			if (mgr->keyStringIndices[i] > 0) {
				if (mgr->keyIntIndices[i] > 0) {
					char path[260];
					wsprintf(path, "D:\\Key%02d.dat", mgr->keyIntIndices[i]);
					HANDLE file = CreateFile(path, 0x80000000, 0, NULL, 3, 0x80, NULL);
					if (file != (HANDLE)0xFFFFFFFF) {
						DWORD sizeHigh;
						DWORD size = GetFileSize(file, &sizeHigh);
						// The file is a PlayerRecordDisc followed by its input stream. In memory the stream follows
						// the converted record.
						UINT streamSize = size > sizeof(PlayerRecordDisc) ? size - sizeof(PlayerRecordDisc) : 0;
						SomePerPlayerObjMember * block = (SomePerPlayerObjMember *)VirtualAlloc(NULL, sizeof(SomePerPlayerObjMember) + streamSize, 0x3000, 4);
						mgr->playerBlocks[i] = block;
						PlayerRecordDisc disc;
						memset(&disc, 0, sizeof(disc));
						DWORD bytesRead = 0;
						ReadFile(file, &disc, sizeof(disc), &bytesRead, NULL);
						ReadFile(file, PlayerRecordStream(block), streamSize, &bytesRead, NULL);
						FlushFileBuffers(file);
						CloseHandle(file);
						WidePlayerRecord(block, &disc, PlayerRecordStream(block));
					} else {
						failed = TRUE;
					}
					g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SETBYMSSNMGR_BASE + i), mgr->playerBlocks[i]);
				} else {
					g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SETBYMSSNMGR_BASE + i), 0);
				}
			}
		}
		if (failed) {
			for (UINT i = 0; i < 4; i++) {
				if (mgr->playerBlocks[i] != NULL) {
					VirtualFree(mgr->playerBlocks[i], 0, 0x8000);
					mgr->playerBlocks[i] = NULL;
				}
			}
			return;
		}
		mgr->execSwitchValue = 0xC;
	}
}

// Address: 0x0004F570
// Step 0xC: creates the mission once the key files are in.
void __fastcall missionSteps::createKeyEditorMission_MAYBE(CMissionManager * manager) {
	MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
	manager->execSwitchValue = 0xD;
}

// Address: 0x00055670
// Step 0xD
void __fastcall missionSteps::finishKeyEditorMission_MAYBE(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		if (mgr->needsToResetSomeGlobals != 0) {
			resetSomeGlobals();
			mgr->needsToResetSomeGlobals = 0;
		}
		mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		if (mission != NULL && mission->setupProgress >= 2) {
			mission->setupFromBin(0);
			mgr->missionActID = 9;
			mgr->execSwitchValue = 0xE;
		}
	}
}

// Address: 0x000556D0
// Step 0xE: if no mission exists, copies each active player's block into the globals and creates the mission
void __fastcall missionSteps::startKeyEditorMission_MAYBE(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	if (g_lpActMan->GetAction(eACTID_MISSION) == NULL) {
		for (UINT i = 0; i < 4; i++) {
			g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SPAWNPOSINDEX_BASE + i), 0xFFFFFFFF);
		}
		CPlayerSlots * child =
			(CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		for (UINT i = 0; i < 4; i++) {
			if (mgr->keyStringIndices[i] > 0) {
				if (mgr->keyIntIndices[i] == 0) {
					SomePerPlayerObjMember * block =
						(SomePerPlayerObjMember *)VirtualAlloc(NULL, sizeof(SomePerPlayerObjMember) + 0x20000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
					mgr->playerBlocks[i] = block;
					*block = child->perPlayer[i];
					block->state = 2;
					block->recordOffset = 0;
					block->inputRecord = PlayerRecordStream(block);
					block->path = NULL;
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SETBYMSSNMGR_BASE + i), mgr->playerBlocks[i]);
			}
		}
		g_lpActMan->SetGlobal((eGLOBAL)11, 3);
		MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
		CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		if (mission != NULL) {
			mission->setupFromBin(1);
		}
		mgr->execSwitchValue = 0xF;
	}
}

// Address: 0x0004F5B0
// Step 0xF: waits for the mission to end.
void __fastcall missionSteps::waitKeyEditorMissionEnd_MAYBE(CMissionManager * manager) {
	if (g_lpActMan->GetAction(eACTID_MISSION) == NULL) {
		manager->execSwitchValue = 0x10;
	}
}

// Address: 0x0004F5D0
// Step 0x10: once the mission is gone, marks the players that can be saved (a character set and no key file loaded),
// points their saved range at child 0xB's block, restarts the block (state 1, offset 0x34) and removes the manager's
// first child
void __fastcall missionSteps::prepareKeySave_MAYBE(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	for (UINT i = 0; i < 4; i++) {
		if (mgr->keyStringIndices[i] <= 0 || mgr->keyIntIndices[i] != 0) {
			mgr->keyEditable[i] = 0;
		} else {
			mgr->keyEditable[i] = 1;
		}
	}
	CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
	for (UINT i = 0; i < 4; i++) {
		if (mgr->keyEditable[i] != 0) {
			mgr->keyDataEnd_MAYBE[i] = child->perPlayer[i].recordOffset + 0x10;
			SomePerPlayerObjMember * block = (SomePerPlayerObjMember *)mgr->playerBlocks[i];
			block->state = 1;
			block->recordOffset = 0;
			block->inputRecord = NULL;
		} else {
			mgr->keyDataEnd_MAYBE[i] = 0;
		}
	}
	CActBase * first = mgr->m_lpChild;
	first->SetDeleteChild(first);
	mgr->highlightedPlayer = 0;
	mgr->decrementHeldFrames = 0;
	mgr->incrementHeldFrames = 0;
	mgr->execSwitchValue = 0x11;
}

// Address: 0x0004F670
// Step 0x11: the key editor again, for the players marked in step 0x10. The third button writes each one's data to
// D:\KeyNN.dat and ends the manager.
void __fastcall missionSteps::runKeySave_MAYBE(CMissionManager * manager) {
	MissionKeyEditorFields * mgr = (MissionKeyEditorFields *)((BYTE *)manager + sizeof(CActBase));
	MoveKeyHighlight(mgr);
	EditKeyNumber(mgr, 0, mgr->keyEditable[0] != 0);
	EditKeyNumber(mgr, 1, mgr->keyEditable[1] != 0);
	EditKeyNumber(mgr, 2, mgr->keyEditable[2] != 0);
	EditKeyNumber(mgr, 3, mgr->keyEditable[3] != 0);
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 4) != 0) {
		for (UINT i = 0; i < 4; i++) {
			if (mgr->keyEditable[i] != 0 && mgr->keyIntIndices[i] > 0) {
				char path[260];
				wsprintf(path, "D:\\Key%02d.dat", mgr->keyIntIndices[i]);
				HANDLE file = CreateFile(path, 0x40000000, 0, NULL, 2, 0x80, NULL);
				if (file != (HANDLE)0xFFFFFFFF) {
					DWORD bytesWritten;
					// The file is a PlayerRecordDisc, then the stream
					PlayerRecordDisc disc;
					WidePlayerRecordDisc(&disc, (SomePerPlayerObjMember *)mgr->playerBlocks[i]);
					WriteFile(file, &disc, sizeof(disc), &bytesWritten, NULL);
					WriteFile(file, PlayerRecordStream((SomePerPlayerObjMember *)mgr->playerBlocks[i]), mgr->keyDataEnd_MAYBE[i], &bytesWritten, NULL);
					CloseHandle(file);
				}
			}
		}
		DeleteManager(manager);
	}
}

// Address: 0x0004F8E0
// Step 0x12 (title demo): queues the title file once nothing is being read
void __fastcall missionSteps::queueTitleFile(CMissionManager * manager) {
	if (!IsReadPending()) {
		FileQueue(eFILETYPE_TITLE, 0);
		manager->execSwitchValue = 0x13;
	}
}

// Address: 0x0004F900
// Step 0x13: when the title file has loaded, starts the demo.
void __fastcall missionSteps::startTitleDemo(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	if (FileCheck(eFILETYPE_TITLE, 0)) {
		mgr->titleFileLoaded = 1;
		new DemoInitializer(manager, eACTID_DEMOINITIALIZER, (eACTFLAG)0, 0);
		mgr->execSwitchValue = 0x14;
	}
}

// Address: 0x0004F970
// Step 0x14: ends the manager when the demo is over.
void __fastcall missionSteps::endTitleDemo(CMissionManager * manager) {
	if (g_lpActMan->GetAction(eACTID_DEMOINITIALIZER) == NULL && manager != NULL) {
		manager->SetDelete(manager);
		manager->SetDeleteChild(manager->m_lpChild);
	}
}

// Address: 0x0004F9A0
// Key editor display (steps 0xB and 0x11): each player's key data and key number
void CMissionManager::DrawListDefault(unsigned phase) {
	CMissionManager * mgr = this;
	char buf[1024];
	switch (mgr->execSwitchValue) {
	case 0x11: {
		UINT player = 0;
		UINT y = 0x78;
		do {
			g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFFFF);
			wsprintf(buf, "Player %d", player);
			g_lpTimesNewRoman->drawFormat(0xA0, y, buf);
			if (mgr->highlightedPlayer == player) {
				g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFF00);
			} else {
				g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFFFF);
			}
			if (mgr->keyEditable[player] != 0) {
				if (mgr->keyIntIndices[player] != 0) {
					wsprintf(buf, "Key%02d", mgr->keyIntIndices[player]);
				} else {
					wsprintf(buf, "Cancel");
				}
			} else {
				wsprintf(buf, "Disable");
			}
			g_lpTimesNewRoman->drawFormat(400, y, buf);
			y += 0x14;
			player++;
		} while (y < 200);
		g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFFFF);
		break;
	}
	case 0xB: {
		UINT player = 0;
		UINT y = 0x78;
		do {
			g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFFFF);
			wsprintf(buf, "Player %d", player);
			g_lpTimesNewRoman->drawFormat(0xA0, y, buf);
			if (mgr->highlightedPlayer == player) {
				g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFF00);
			} else {
				g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFFFF);
			}
			if (mgr->keyStringIndices[player] > 0) {
				if (mgr->keyIntIndices[player] != 0) {
					wsprintf(buf, "Key Data(%s) %d", keyStrings[mgr->keyStringIndices[player]], mgr->keyIntIndices[player]);
				} else {
					wsprintf(buf, "Get Key Data(%s)", keyStrings[mgr->keyStringIndices[player]]);
				}
			} else {
				wsprintf(buf, "Nothing");
			}
			g_lpTimesNewRoman->drawFormat(400, y, buf);
			y += 0x14;
			player++;
		} while (y < 200);
		g_lpTimesNewRoman->setSomeThings(0x14, 0xFFFFFFFF);
		break;
	}
	}
}

// Address: 0x00058240
// Counts the unlocked characters in the list, makes their tables and selects player 1's character (global 0xD), or
// slot 0
inline CCharacterSelect::CCharacterSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, OffCnt * charPreviewList, Coordinates * coords, void * playerPaths1, void * playerPaths2, void * playerPaths3)
	: CActBase(lpParent, ActID, ActFlag) {
	charPreviews = charPreviewList;
	this->coords = coords;
	playerPaths[0] = playerPaths1;
	playerPaths[1] = playerPaths2;
	playerPaths[2] = playerPaths3;
	charCount = 0;
	UINT i;
	for (i = 0; i < charPreviews->count; i++) {
		if (g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)((CharPreview *)charPreviews->offset.p)[i].charId)) {
			charCount++;
		}
	}
	someIndices = (UINT *)operator new(charCount * sizeof(UINT));
	UINT n = 0;
	for (i = 0; i < charPreviews->count; i++) {
		if (g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)((CharPreview *)charPreviews->offset.p)[i].charId)) {
			someIndices[n++] = i;
		}
	}
	initializedToAllNegOne1 = (int *)operator new(charCount * sizeof(int));
	for (i = 0; i < charCount; i++) {
		initializedToAllNegOne1[i] = -1;
	}
	initializedToAllNegOne2 = (int *)operator new(charCount * sizeof(int));
	initializedToAllNegOne3 = (int *)operator new(charCount * sizeof(int));
	for (i = 0; i < charCount; i++) {
		initializedToAllNegOne2[i] = -1;
		initializedToAllNegOne3[i] = -1;
	}
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
	for (someCounter = 0; someCounter < charCount; someCounter++) {
		if (((CharPreview *)charPreviews->offset.p)[someIndices[someCounter]].charId == charId) {
			break;
		}
	}
	if (someCounter >= charCount) {
		someCounter = 0;
	}
	RebuildSlotTables(someCounter);
	g_lpActMan->SetGlobal((eGLOBAL)0x1AD, 0);
	loadStep = 0;
}

// Address: 0x0004FBC0
// Frees the selection tables.
CCharacterSelect::~CCharacterSelect() {
	delete someIndices;
	delete initializedToAllNegOne2;
	delete initializedToAllNegOne3;
	delete initializedToAllNegOne1;
}

// Address: 0x00058480
// Steps 0 to 3: follows the highlighted character and loads the missing character files one at a time. Global 0x1AD
// is 1 while the new previews load.
void CCharacterSelect::Exec0Default() {
	switch (loadStep) {
	case 0: {
		UINT selected = FindSelectedSlot();
		if (someCounter != selected) {
			someCounter = selected;
			RebuildSlotTables(selected);
			if (!IsCharResourcesLoaded(someCounter)) {
				loadStep = 1;
				g_lpActMan->SetGlobal((eGLOBAL)0x1AD, 1);
			}
		}
		break;
	}
	case 1:
		FreeCharsOutsideWindow(someCounter);
		pendingCount = CollectPendingChars(someCounter);
		pendingIndex = 0;
		loadStep = 2;
		break;
	case 2:
		if (pendingIndex < pendingCount) {
			if (!IsReadPending() && FileQueue(eFILETYPE_PLAYER, pendingChars[pendingIndex])) {
				loadStep = 3;
			}
		} else {
			g_lpActMan->SetGlobal((eGLOBAL)0x1AD, 0);
			loadStep = 0;
		}
		break;
	case 3:
		if (FileCheck(eFILETYPE_PLAYER, pendingChars[pendingIndex])) {
			g_ResourceManager.CreateResource(eRESTYPE_CHARACTER, pendingChars[pendingIndex]);
			pendingIndex++;
			loadStep = 2;
		}
		break;
	}
}

// Address: 0x00055820
// Rebuilds the slot tables around a slot: gives it and its two neighbours (wrapping) an entry in
// initializedToAllNegOne1/3 and deletes the players of the others
void CCharacterSelect::RebuildSlotTables(int slot) {
	UINT i;
	int value;
	for (i = 0; i < charCount; i++) {
		initializedToAllNegOne3[i] = -1;
	}
	value = initializedToAllNegOne1[slot];
	if (value < 0) {
		value = 0;
		initializedToAllNegOne1[slot] = 0;
	}
	if (slot == (int)charCount - 1) {
		if (initializedToAllNegOne1[0] < 0) {
			initializedToAllNegOne1[0] = (value + 4) % 3;
		}
	} else if (initializedToAllNegOne1[slot + 1] < 0) {
		initializedToAllNegOne1[slot + 1] = (value + 4) % 3;
	}
	if (slot == 0) {
		if (initializedToAllNegOne1[charCount - 1] < 0) {
			initializedToAllNegOne1[charCount - 1] = (value + 2) % 3;
		}
	} else if (initializedToAllNegOne1[slot - 1] < 0) {
		initializedToAllNegOne1[slot - 1] = (value + 2) % 3;
	}
	if (initializedToAllNegOne2[slot] < 0) {
		value = AssignFreeSlot(slot);
		initializedToAllNegOne3[slot] = value;
	} else {
		initializedToAllNegOne3[slot] = initializedToAllNegOne2[slot];
	}
	if (slot == (int)charCount - 1) {
		if (initializedToAllNegOne2[0] < 0 && initializedToAllNegOne3[0] < 0) {
			value = AssignFreeSlot(0);
			initializedToAllNegOne3[0] = value;
		} else {
			initializedToAllNegOne3[0] = initializedToAllNegOne2[0];
		}
	} else if (initializedToAllNegOne2[slot + 1] < 0 && initializedToAllNegOne3[slot + 1] < 0) {
		value = AssignFreeSlot(slot + 1);
		initializedToAllNegOne3[slot + 1] = value;
	} else {
		initializedToAllNegOne3[slot + 1] = initializedToAllNegOne2[slot + 1];
	}
	if (slot == 0) {
		i = charCount;
		if (initializedToAllNegOne2[i - 1] < 0 && initializedToAllNegOne3[i - 1] < 0) {
			value = AssignFreeSlot(i - 1);
			initializedToAllNegOne3[charCount - 1] = value;
		} else {
			initializedToAllNegOne3[i - 1] = initializedToAllNegOne2[i - 1];
		}
	} else if (initializedToAllNegOne2[slot - 1] < 0 && initializedToAllNegOne3[slot - 1] < 0) {
		value = AssignFreeSlot(slot - 1);
		initializedToAllNegOne3[slot - 1] = value;
	} else {
		initializedToAllNegOne3[slot - 1] = initializedToAllNegOne2[slot - 1];
	}
	for (i = 0; i < charCount; i++) {
		if (initializedToAllNegOne2[i] >= 0 && initializedToAllNegOne3[i] < 0) {
			CActBase * player = g_lpActMan->GetAction((eACTID)(initializedToAllNegOne2[i] + eACTID_SOMEPLAYERSTATE_MIN));
			if (player != NULL) {
				player->SetDelete(player);
				player->SetDeleteChild(player->m_lpChild);
			}
			initializedToAllNegOne2[i] = -1;
			initializedToAllNegOne1[i] = -1;
		}
		initializedToAllNegOne2[i] = initializedToAllNegOne3[i];
	}
}

// Address: 0x00055A80
// Deletes the players in the other slots, copies the start and end positions of bin entry entry into the selected
// player's block and globals, and creates the selection screen's draw child
void CCharacterSelect::PlaceSelectedPlayer(int entry) {
	UINT i;
	UINT selected = FindSelectedSlot();
	for (i = 0; i < charCount; i++) {
		if (initializedToAllNegOne2[i] < 0) {
			continue;
		}
		CActBase * player = g_lpActMan->GetAction((eACTID)(initializedToAllNegOne2[i] + eACTID_SOMEPLAYERSTATE_MIN));
		if (player == NULL) {
			continue;
		}
		if (i == selected) {
			int slot = initializedToAllNegOne2[i];
			CPlayerSlots * child =
				(CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
			SomePerPlayerObjMember * member = &perPlayer[slot];
			*member = child->perPlayer[slot];
			member->state = 0xA;
			member->startFlags_MAYBE = 0;
			member->startSpeed = 0;
			Coordinates * coord = &coords[entry];
			D3DVECTOR * endPos = NULL;
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosMaybe, &coord->startPos);
				vCopy(&member->startAngleX, coord->startAngles);
				break;
			}
			}
			UINT type = coord->type;
			if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
				endPos = &this->endPos[slot];
				*endPos = coord->endPos;
			}
			member->inputRecord = NULL;
			member->path = NULL;
			g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER + slot), member);
			g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_ENDPOS + slot), endPos);
			CActBase * linked = g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
			if (linked != NULL) {
				((CPlayer *)linked)->PlaySelectVoice();
			}
		} else {
			player->SetDelete(player);
			player->SetDeleteChild(player->m_lpChild);
		}
	}
	new CCharacterSelect_child(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
}

// Address: 0x0004FC40
// Index in the selection list of the character in global SOMECHARID, or 0 if it's not there
inline UINT CCharacterSelect::FindSelectedSlot() {
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SOMECHARID);
	for (UINT i = 0; i < charCount; i++) {
		if (someIndices[i] == charId) {
			return i;
		}
	}
	return 0;
}

// Address: 0x0004FC80
// Gives a preview the first free player slot (4 to 31): fills child 0xB's block with the start, end and path of the
// preview's bin entry, and sets the slot's globals. Returns the slot, or 0 if none is free.
int CCharacterSelect::AssignFreeSlot(int preview) {
	for (int slot = 4; slot < 0x20; slot++) {
		if (!g_lpActMan->ActionIDAvail((eACTID)(slot + eACTID_SOMEPLAYERSTATE_MIN))) {
			continue;
		}
		if (g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER)) != 0) {
			continue;
		}
		UINT index = someIndices[preview];
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_ALSO_MAYBE), ((CharPreview *)charPreviews->offset.p)[index].charId);
		CPlayerSlots * child =
			(CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		int coordIndex = ((CharPreview *)charPreviews->offset.p)[index].coordIndex;
		D3DVECTOR * endPosition = NULL;
		member->state = 4;
		member->startFlags_MAYBE = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &coords[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosMaybe, &coord->startPos);
				vCopy(&member->startAngleX, coord->startAngles);
				break;
			}
			}
			UINT type = coord->type;
			if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
				endPosition = &endPos[slot];
				*endPosition = coord->endPos;
			}
		}
		void * path = playerPaths[initializedToAllNegOne1[preview]];
		member->movementState = 0;
		member->inputRecord = NULL;
		member->path = path;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xED), 0xFFFFFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x10D), 0);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xCD), 1);
		return slot;
	}
	return 0;
}

// Address: 0x0004FE50
// TRUE when the characters of the slot and the four on each side (wrapping) are loaded
BOOL CCharacterSelect::IsCharResourcesLoaded(int slot) {
	UINT i;
	for (i = 0; i < 5; i++) {
		DWORD resId = ((CharPreview *)charPreviews->offset.p)[someIndices[(slot + i) % charCount]].charId;
		ResourceNode * node;
		for (node = g_ResourceManager.m_lpFront; node != NULL; node = node->lpNext) {
			if (node->resType == eRESTYPE_CHARACTER && node->dwResId == resId) {
				break;
			}
		}
		if (node == NULL) {
			return FALSE;
		}
	}
	for (i = 1; i < 5; i++) {
		DWORD resId = ((CharPreview *)charPreviews->offset.p)[someIndices[(charCount * 9 - i + slot) % charCount]].charId;
		ResourceNode * node;
		for (node = g_ResourceManager.m_lpFront; node != NULL; node = node->lpNext) {
			if (node->resType == eRESTYPE_CHARACTER && node->dwResId == resId) {
				break;
			}
		}
		if (node == NULL) {
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x0004FF00
// Collects the characters of the slot and the four on each side (wrapping) that aren't loaded into pendingChars,
// without duplicates. Returns how many.
UINT CCharacterSelect::CollectPendingChars(int slot) {
	UINT n = 0;
	UINT i = 0;
	UINT * out = pendingChars;
	for (; i < 5; i++) {
		DWORD resId = ((CharPreview *)charPreviews->offset.p)[someIndices[(slot + i) % charCount]].charId;
		UINT k;
		for (k = 0; k < n; k++) {
			if (pendingChars[k] == resId) {
				break;
			}
		}
		if (k < n) {
			continue;
		}
		ResourceNode * node;
		for (node = g_ResourceManager.m_lpFront; node != NULL; node = node->lpNext) {
			if (node->resType == eRESTYPE_CHARACTER && node->dwResId == resId) {
				break;
			}
		}
		if (node != NULL) {
			continue;
		}
		*out = resId;
		n++;
		out++;
	}
	for (i = 1, out = &pendingChars[n]; i < 5; i++) {
		DWORD resId = ((CharPreview *)charPreviews->offset.p)[someIndices[(charCount * 9 - i + slot) % charCount]].charId;
		UINT k;
		for (k = 0; k < n; k++) {
			if (pendingChars[k] == resId) {
				break;
			}
		}
		if (k < n) {
			continue;
		}
		ResourceNode * node;
		for (node = g_ResourceManager.m_lpFront; node != NULL; node = node->lpNext) {
			if (node->resType == eRESTYPE_CHARACTER && node->dwResId == resId) {
				break;
			}
		}
		if (node != NULL) {
			continue;
		}
		*out = resId;
		n++;
		out++;
	}
	return n;
}

// Address: 0x00050010
// Lists the characters of the slot and the four on each side (wrapping) in pendingChars and frees the other loaded
// ones
void CCharacterSelect::FreeCharsOutsideWindow(int slot) {
	UINT n = 0;
	UINT i = 0;
	UINT * out = pendingChars;
	for (; i < 5; i++) {
		DWORD resId = ((CharPreview *)charPreviews->offset.p)[someIndices[(slot + i) % charCount]].charId;
		UINT k;
		for (k = 0; k < n; k++) {
			if (pendingChars[k] == resId) {
				break;
			}
		}
		if (k < n) {
			continue;
		}
		*out = resId;
		n++;
		out++;
	}
	for (i = 1, out = &pendingChars[n]; i < 5; i++) {
		DWORD resId = ((CharPreview *)charPreviews->offset.p)[someIndices[(charCount * 9 - i + slot) % charCount]].charId;
		UINT k;
		for (k = 0; k < n; k++) {
			if (pendingChars[k] == resId) {
				break;
			}
		}
		if (k < n) {
			continue;
		}
		*out = resId;
		n++;
		out++;
	}
	g_ResourceManager.FreeCharacter_MAYBE(pendingChars, n);
}

// Address: 0x000500F0
// Whether the selected character's player has finished its animation. 0 if there is none.
int CCharacterSelect::IsSelectedAnimationDone() {
	UINT selected = FindSelectedSlot();
	if (initializedToAllNegOne2[selected] >= 0) {
		CActBase * player = g_lpActMan->GetAction((eACTID)(initializedToAllNegOne2[selected] + eACTID_SOMEPLAYERSTATE_MIN));
		if (player != NULL) {
			CPlayer * linked = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
			if (linked != NULL) {
				return linked->HasAnimationFinished();
			}
		}
	}
	return 0;
}

// Address: 0x00055CA0
CharPreviewTexture::CharPreviewTexture(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	fromActMan = g_lpActMan->m_depthBufferKey0_MAYBE;
	lpMiscFile = FileGet(eFILETYPE_MISC, 0, 5, 3);
	cameraFrame = 0;
	cameraActive = 0;
	m_Viewport.x1 = 0;
	m_Viewport.y1 = 0;
	m_Viewport.x2 = 0x100;
	m_Viewport.y2 = 0x100;
	// runs every tick, like the character it follows
	TickRateConvert(*(const void * const *)this);
}

// Address: 0x00050170
CharPreviewTexture::~CharPreviewTexture() {
}

// Address: 0x00050180
// Pass 0x13, if the preview is shown: clears the render target of texture fromActMan and draws the children from the
// camera
void CharPreviewTexture::DrawListDefault(unsigned phase) {
	if (cameraActive != 0 && phase == 0x13) {
		if (g_texIndex != g_textureSlots.getTexIndex(fromActMan)) {
			g_texIndex = g_textureSlots.getTexIndex(fromActMan);
			g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(fromActMan));
		}
		g_lpActMan->ClearScreen();
		g_pMGameGLInterface->setViewport(&m_Viewport);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(cameraPosition, cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x00050270
CharPreviewView::CharPreviewView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	lpMiscFile = FileGet(eFILETYPE_MISC, 0, 5, 2);
	cameraFrame = 0;
	cameraActive = 1;
	m_Viewport.x1 = 0x34;
	m_Viewport.y1 = 0x28;
	m_Viewport.x2 = 0x15E;
	m_Viewport.y2 = 0x15C;
	TickRateConvert(*(const void * const *)this);
}

// Address: 0x00050320
CharPreviewView::~CharPreviewView() {
}

// Address: 0x00050330
// Places the preview camera relative to the selected character's player: on the misc file's camera path (1.0 per 60
// Hz frame), or looking down +z if there is no file
void CharPreviewTexture::Exec0Default() {
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SOMECHARID);
	cameraActive = 0;
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->someIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->initializedToAllNegOne2[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_SOMEPLAYERSTATE_MIN));
		if (player == NULL) {
			continue;
		}
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject == NULL) {
			continue;
		}
		cameraActive = 1;
		CameraBlock in;
		CameraBlock out;
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&subject->position.x);
		in.position.x  = 0.0f;
		in.position.y  = 0.0f;
		in.position.z  = 0.0f;
		in.direction.x = 0.0f;
		in.direction.y = 0.0f;
		in.direction.z = 1.0f;
		in.roll    = 0x3555;
		in.fov    = 0;
		if (lpMiscFile != NULL) {
			SampleCameraAnim(&in, (CameraAnim *)lpMiscFile, cameraFrame, &out);
			AdvanceFrame((CameraAnim *)lpMiscFile, &cameraFrame, g_tickStep, 0);
		} else {
			out = in;
		}
		PopMatrix();
		cameraPosition[0] = out.position.x;
		cameraPosition[1] = out.position.y;
		cameraPosition[2] = out.position.z;
		cameraTarget[0] = out.direction.x;
		cameraTarget[1] = out.direction.y;
		cameraTarget[2] = out.direction.z;
		cameraFov    = out.fov;
		cameraRoll    = out.roll;
	}
}

// Same as CharPreviewTexture::Exec0Default
void CharPreviewView::Exec0Default() {
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SOMECHARID);
	cameraActive = 0;
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->someIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->initializedToAllNegOne2[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_SOMEPLAYERSTATE_MIN));
		if (player == NULL) {
			continue;
		}
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject == NULL) {
			continue;
		}
		cameraActive = 1;
		CameraBlock in;
		CameraBlock out;
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&subject->position.x);
		in.position.x  = 0.0f;
		in.position.y  = 0.0f;
		in.position.z  = 0.0f;
		in.direction.x = 0.0f;
		in.direction.y = 0.0f;
		in.direction.z = 1.0f;
		in.roll    = 0x3555;
		in.fov    = 0;
		if (lpMiscFile != NULL) {
			SampleCameraAnim(&in, (CameraAnim *)lpMiscFile, cameraFrame, &out);
			AdvanceFrame((CameraAnim *)lpMiscFile, &cameraFrame, g_tickStep, 0);
		} else {
			out = in;
		}
		PopMatrix();
		cameraPosition[0] = out.position.x;
		cameraPosition[1] = out.position.y;
		cameraPosition[2] = out.position.z;
		cameraTarget[0] = out.direction.x;
		cameraTarget[1] = out.direction.y;
		cameraTarget[2] = out.direction.z;
		cameraFov    = out.fov;
		cameraRoll    = out.roll;
	}
}

// Places the preview camera. The target is 14.0 above the player. cameraRegionMode picks the position: 0 the
// region's, 1 the target's foot on the region's plane, 2 the player's plus an offset. Original bug kept: any other
// mode leaves the position uninitialized. Use CPlayer here, not CMissionChild1Subject, whose padding has the Xbox's
// 32-bit offsets.
__forceinline void PosePreviewCamera(CPlayer * subject, float * eyeOut, float * targetOut) {
	D3DVECTOR * subjectPos = &subject->position;
	D3DVECTOR target = *subjectPos;
	D3DVECTOR eye;
	switch (subject->cameraRegionMode) {
	case 0:
		eye = subject->cameraRegionPosition;
		target.y += 14.0f;
		break;
	case 1:
		target.y += 14.0f;
		DistanceToPlane((float *)&eye, (float *)&target, (float *)subject->cameraRegionSettings);
		break;
	case 2:
		eye = *subjectPos;
		target.y += 14.0f;
		vAdd(&eye, &subject->cameraRegionPosition);
		break;
	}
	eyeOut[0] = eye.x;
	eyeOut[1] = eye.y;
	eyeOut[2] = eye.z;
	targetOut[0] = target.x;
	targetOut[1] = target.y;
	targetOut[2] = target.z;
}

// Address: 0x000504E0
// Places the preview camera from the selected character's camera region, if it has one
void CharPreviewView::Exec1Default() {
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SOMECHARID);
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->someIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->initializedToAllNegOne2[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_SOMEPLAYERSTATE_MIN));
		if (player == NULL) {
			continue;
		}
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject == NULL || subject->cameraRegionActive == 0) {
			continue;
		}
		PosePreviewCamera(subject, cameraPosition, cameraTarget);
		cameraFov    = 0x3555;
		cameraRoll    = 0;
	}
}

// Address: 0x00050690
// Pass 0x14 draws CharPreviewTexture's texture on the screen, pass 0x13 draws the children from the camera
void CharPreviewView::DrawListDefault(unsigned phase) {
	// Address: 0x001FA080
	// Corners of the preview on the screen
	static __declspec(align(32)) MenuVertex previewQuad[4] = {
		{ 350.0f, 40.0f, 0xFFFFFFFF, 0, 0.0f, 0.0f },
		{ 585.0f, 40.0f, 0xFFFFFFFF, 0, 256.0f, 0.0f },
		{ 330.0f, 216.0f, 0xFFFFFFFF, 0, 20.992f, 256.0f },
		{ 585.0f, 196.0f, 0xFFFFFFFF, 0, 256.0f, 226.816f }
	};
	if (cameraActive == 0) {
		return;
	}
	switch (phase) {
	case 0x14: {
		g_pMGameGLInterface->setViewport(NULL);
		CharPreviewTexture * preview = (CharPreviewTexture *)g_lpActMan->GetAction(eACTID_CHARPREVIEWTEXTURE);
		if (preview != NULL) {
			g_pMGameGLInterface->SetAddressMode(0, FALSE);
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(preview->fromActMan)) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(preview->fromActMan);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(preview->fromActMan));
			}
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			g_quadBatch->DrawQuad(previewQuad, 0);
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_pMGameGLInterface->SetAddressMode(0, TRUE);
		}
		break;
	}
	case 0x13:
		if (g_texIndex != -1) {
			g_texIndex = -1;
			g_pMGameGLInterface->setRenderTargetFromArray(-1);
		}
		g_lpActMan->ClearScreen();
		g_pMGameGLInterface->setViewport(&m_Viewport);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(cameraPosition, cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
		break;
	}
}

inline CCharacterSelect_child::CCharacterSelect_child(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	cameraFrame = 0;
	cameraActive = 0;
}

// Address: 0x00050850
CCharacterSelect_child::~CCharacterSelect_child() {
}

// Address: 0x00050860
// Like CharPreviewTexture::Exec0Default, but on the player's own camera path (alsoCurrentPlayerFiles[0]), clamped at
// its end. Runs every tick.
void CCharacterSelect_child::Exec0Default() {
	TICK_EVERY(this);
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SOMECHARID);
	cameraActive = 0;
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->someIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->initializedToAllNegOne2[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_SOMEPLAYERSTATE_MIN));
		if (player == NULL) {
			continue;
		}
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject == NULL) {
			continue;
		}
		cameraActive = 1;
		CameraBlock in;
		CameraBlock out;
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&subject->position.x);
		RotateX(subject->someAngleYZ);
		RotateZ(subject->someAngleXY);
		RotateY(subject->someAngleXZ + 0x8000);
		void * path = subject->alsoCurrentPlayerFiles[0];
		in.position.x  = 0.0f;
		in.position.y  = 0.0f;
		in.position.z  = 0.0f;
		in.direction.x = 0.0f;
		in.direction.y = 0.0f;
		in.direction.z = 1.0f;
		in.roll    = 0x3555;
		in.fov    = 0;
		if (path != NULL) {
			SampleCameraAnimSmooth(&in, (CameraAnim *)path, cameraFrame, &out);
			AdvanceFrame((CameraAnim *)path, &cameraFrame, 1.0f * g_step, 1);
		} else {
			out = in;
		}
		PopMatrix();
		cameraPosition[0] = out.position.x;
		cameraPosition[1] = out.position.y;
		cameraPosition[2] = out.position.z;
		cameraTarget[0] = out.direction.x;
		cameraTarget[1] = out.direction.y;
		cameraTarget[2] = out.direction.z;
		cameraFov    = out.fov;
		cameraRoll    = out.roll;
	}
}

// Address: 0x00050A30
void CCharacterSelect_child::DrawListDefault(unsigned phase) {
	if (cameraActive != 0 && phase == 0x13) {
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(cameraPosition, cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x00050AB0
CMissionChild1::CMissionChild1(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, D3DVECTOR * pos, int * rotation)
	: CActBase(lpParent, ActID, (eACTFLAG)Flags) {
	state = 0;
	this->pos = pos;
	this->rotation = rotation;
	childActID = (eACTID)-1;
	standIn = new CPlayerHolder(g_lpActMan->GetGlobal((eGLOBAL)0xD), this->pos, this->rotation, 0);
}

// Address: 0x00050B70
CMissionChild1::~CMissionChild1() {
	delete standIn;
}

// Address: 0x00055DD0
// State 0 starts the effect and creates the draw child, 1 waits for the stand-in's animation and spawns
// CMissionChild1Child1 at the player, 2 waits for the next animation and deletes itself
void CMissionChild1::Exec0Event() {
	switch (state) {
	case 0:
		standIn->PlayAnimation(0xBF);
		standIn->SetPartModels(1, 5, 0xC);
		new CMissionChild1Child2(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
		break;
	case 1:
		if (standIn->IsAnimationDone()) {
			childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
			float position[3];
			*(D3DVECTOR *)position = *pos;
			float direction[3] = { 0.0f, 1.0f, 1.0f };
			float forward[3]   = { 0.0f, 1.3888888f, 0.0f };
			CActBase * owner = g_lpActMan->GetAction(standIn->stateID);
			if (owner != NULL) {
				CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)owner)->childActID);
				if (subject != NULL) {
					position[0] = subject->attachPointsWorld[3].x;
					position[1] = subject->attachPointsWorld[3].y;
					position[2] = subject->attachPointsWorld[3].z;
					PushIdentityMatrix();
					SetTranslateTransformedCoord(&subject->position.x);
					RotateX(subject->someAngleYZ);
					RotateZ(subject->someAngleXY);
					RotateY(subject->someAngleXZ + 0x8000);
					TransformNormal(direction, forward);
					PopMatrix();
					new CMissionChild1Child1(this, childActID, eACTFLAG_NONE, (D3DVECTOR *)position, direction, &subject->someAngleYZ);   // YZ, XZ and XY angles
				}
			}
			standIn->PlayAnimation(0xC0);
			standIn->SetPartModels(1, 5, 9);
			break;
		}
		standIn->PlayAnimation(0xBF);
		return;
	case 2:
		if (standIn->IsAnimationDone()) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
		standIn->PlayAnimation(0xC0);
		return;
	default:
		return;
	}
	state++;
}

// Address: 0x00050BD0
CMissionChild1Child1::CMissionChild1Child1(CActBase * lpParent, eACTID ActID, eACTFLAG Flags,
                                           D3DVECTOR * startPos, float * startDir, int * startAngles)
	: CActBase(lpParent, ActID, Flags) {
	m_ActFlag = (eACTFLAG)(m_ActFlag | 4);
	position = *startPos;
	*(D3DVECTOR *)direction = *(D3DVECTOR *)startDir;
	spin[0] = 0;
	spin[1] = 0;
	spin[2] = 0;
	angles[0] = startAngles[0];
	angles[1] = startAngles[1];
	angles[2] = startAngles[2];
	effect = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0);
}

// Address: 0x00050C90
CMissionChild1Child1::~CMissionChild1Child1() {
}

// Address: 0x00050CA0
// Runs every tick and carries fractions of an angle unit over
void CMissionChild1Child1::Exec0Event() {
	TICK_EVERY(this);
	position.x += direction[0] * g_step;
	position.y += direction[1] * g_step;
	position.z += direction[2] * g_step;
	spin[0] += TickWhole(TickRest(this, 0), 0xE38);
}

// Address: 0x00050CC0
void CMissionChild1Child1::DrawListEvent(unsigned phase) {
	if (phase == 0) {
		PushMatrix();
		SetTranslateTransformedCoord((float *)&position);
		RotateX(angles[0]);
		RotateZ(angles[2]);
		RotateY(angles[1]);
		RotateCoord(spin, 0);
		TranslateY(-3.0f);
		effect->Draw(NULL, 0.0f);
		PopMatrix();
	}
}

inline CMissionChild1Child2::CMissionChild1Child2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	cameraActive = 0;
}

// Address: 0x00050D20
CMissionChild1Child2::~CMissionChild1Child2() {
}

// Address: 0x00050D30
// The effect's camera: 18.0 above and 40.0 in front of the linked object, looking at the projectile if there is one,
// else at the object
void CMissionChild1Child2::DrawListEvent(unsigned phase) {
	cameraActive = 0;
	CMissionChild1 * parent = (CMissionChild1 *)getParentAction();
	CActBase * player = g_lpActMan->GetAction(parent->standIn->stateID);
	if (player != NULL) {
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject != NULL) {
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&subject->position.x);
			RotateX(subject->someAngleYZ);
			RotateZ(subject->someAngleXY);
			RotateY(subject->someAngleXZ + 0x8000);
			float offset[3] = { 0.0f, 18.0f, 40.0f };
			TransformVertex(cameraPosition, offset);
			cameraTarget[0] = subject->attachPointsWorld[3].x;
			cameraTarget[1] = subject->attachPointsWorld[3].y;
			cameraTarget[2] = subject->attachPointsWorld[3].z;
			cameraFov = 0x2000;
			cameraRoll = 0xAAA;
			PopMatrix();
			CMissionChild1Child1 * projectile = (CMissionChild1Child1 *)g_lpActMan->GetAction(parent->childActID);
			if (projectile != NULL) {
				cameraTarget[0] = projectile->position.x;
				cameraTarget[1] = projectile->position.y;
				cameraTarget[2] = projectile->position.z;
			}
			cameraActive = 1;
		}
	}
	if (cameraActive != 0 && phase == 0x13) {
		g_pMGameGLInterface->setViewport(NULL);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(cameraPosition, cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x00056080
// Places the effect 50.0 above pos, rotated by angles, and starts its camera (CMissionChild2Child)
CMissionChild2::CMissionChild2(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, D3DVECTOR * pos, int * angles)
	: CActBase(lpParent, ActID, (eACTFLAG)Flags) {
	m_ActFlag = (eACTFLAG)(m_ActFlag | 4);
	PushIdentityMatrix();
	SetTranslateTransformedCoord((float *)pos);
	RotateX(angles[0]);
	RotateY(angles[1]);
	RotateZ(angles[2]);
	TranslateY(50.0f);
	TransformVertex((float *)&position, NULL);
	PopMatrix();
	height = 0.0f;
	speed = 0.23148148f;
	this->angles[0] = angles[0];
	this->angles[1] = angles[1];
	this->angles[2] = angles[2];
	spin[0] = 0;
	spin[1] = 0;
	spin[2] = 0;
	effect = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0);
	new CMissionChild2Child(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
}

// Address: 0x00050EC0
CMissionChild2::~CMissionChild2() {
}

// Address: 0x00050ED0
// Raises the effect by a speed that falls each frame, and spins it. Runs every tick.
void CMissionChild2::Exec0Event() {
	TICK_EVERY(this);
	spin[0] += TickWhole(TickRest(this, 0), 0xE38);
	height += speed * g_step;
	speed -= 0.0038580247f * g_step;
}

// Address: 0x00050F00
void CMissionChild2::DrawListEvent(unsigned phase) {
	if (phase == 0) {
		PushMatrix();
		SetTranslateTransformedCoord((float *)&position);
		RotateCoord(angles, 0);
		TranslateY(height);
		RotateCoord(spin, 0);
		TranslateY(-3.0f);
		effect->Draw(NULL, 0.0f);
		PopMatrix();
	}
}

// Address: 0x00050F60
CMissionChild2Child::CMissionChild2Child(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	miscFile = FileGet(eFILETYPE_MISC, 0, 5, 4);
	frame = 0;
}

// Address: 0x00050FE0
CMissionChild2Child::~CMissionChild2Child() {
}

// Address: 0x00050FF0
// Moves the camera along the misc file's path, looking at the parent's effect. Without a file it looks down +z. Runs
// every tick.
void CMissionChild2Child::Exec1Event() {
	TICK_EVERY(this);
	CMissionChild2 * parent = (CMissionChild2 *)getParentAction();
	PushIdentityMatrix();
	SetTranslateTransformedCoord((float *)&parent->position);
	RotateCoord(parent->angles, 0);
	TranslateY(parent->height);
	RotateCoord(parent->spin, 0);
	float lookAt[3];
	TransformVertex(lookAt, NULL);
	IdentityRotate();
	CameraBlock in;
	CameraBlock out;
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.direction.x = 0.0f;
	in.direction.y = 0.0f;
	in.direction.z = 1.0f;
	in.roll    = 0x3555;
	in.fov    = 0;
	if (miscFile != NULL) {
		SampleCameraAnimSmooth(&in, (CameraAnim *)miscFile, frame, &out);
		AdvanceFrame((CameraAnim *)miscFile, &frame, 1.0f * g_step, 0);
		out.direction.x = lookAt[0];
		out.direction.y = lookAt[1];
		out.direction.z = lookAt[2];
	} else {
		out = in;
	}
	PopMatrix();
	cameraPosition[0] = out.position.x;
	cameraPosition[1] = out.position.y;
	cameraPosition[2] = out.position.z;
	cameraTarget[0] = out.direction.x;
	cameraTarget[1] = out.direction.y;
	cameraTarget[2] = out.direction.z;
	cameraFov    = out.fov;
	cameraRoll    = out.roll;
}

// Address: 0x00051130
void CMissionChild2Child::DrawListEvent(unsigned phase) {
	if (phase == 0x13) {
		g_pMGameGLInterface->setViewport(NULL);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(cameraPosition, cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x000561C0
// Creates the stand-in player and the effect (CMissionChild3Child1) that flies to it from 52.7778 above pos
CMissionChild3::CMissionChild3(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * pos, int * rotation)
	: CActBase(lpParent, ActID, Flags) {
	state = 0;
	this->pos = pos;
	this->rotation = rotation;
	childActID = (eACTID)-1;
	standIn = new CPlayerHolder(g_lpActMan->GetGlobal((eGLOBAL)0xD), this->pos, this->rotation, 0);
	childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
	float flightStart[3] = { 0.0f, 52.77778f, 0.0f };
	D3DVECTOR world;
	PushIdentityMatrix();
	SetTranslateTransformedCoord((float *)this->pos);
	RotateX(rotation[0]);
	RotateY(rotation[1]);
	RotateZ(rotation[2]);
	TransformVertex((float *)&world, flightStart);
	PopMatrix();
	new CMissionChild3Child1(this, childActID, eACTFLAG_NONE, &world, this->pos, rotation);
}

// Address: 0x000511B0
CMissionChild3::~CMissionChild3() {
	delete standIn;
}

// Address: 0x00056340
// State 0 starts the effect and creates the draw child, 1 waits for the effect to end, 2 waits for the stand-in and
// deletes itself
void CMissionChild3::Exec0Event() {
	switch (state) {
	case 0:
		standIn->PlayAnimation(0xC1);
		standIn->SetPartModels(1, 5, 9);
		new CMissionChild3Child2(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
		state++;
		break;
	case 1:
		if (g_lpActMan->GetAction(childActID) == NULL) {
			standIn->PlayAnimation(0xC2);
			standIn->SetPartModels(1, 5, 0xC);
			state++;
		} else {
			standIn->PlayAnimation(0xC1);
		}
		break;
	case 2:
		if (standIn->IsAnimationDone()) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
		standIn->PlayAnimation(0xC2);
		break;
	}
}

// Address: 0x00051210
CMissionChild3Child1::CMissionChild3Child1(CActBase * lpParent, eACTID ActID, eACTFLAG Flags,
                                           D3DVECTOR * startPos, D3DVECTOR * parentPos, int * rotation)
	: CActBase(lpParent, ActID, Flags) {
	m_ActFlag = (eACTFLAG)(m_ActFlag | 4);
	start = *startPos;
	target = *parentPos;
	t = 0.0f;
	duration = 76.0f;
	spin[0] = 0;
	spin[1] = 0;
	spin[2] = 0;
	angles[0] = rotation[0];
	angles[1] = rotation[1];
	angles[2] = rotation[2];
	effect = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0);
}

// Address: 0x000512E0
CMissionChild3Child1::~CMissionChild3Child1() {
}

// Address: 0x000512F0
// Moves the effect over duration frames to a point 0.5 beside and 17.0 above the linked object, or to the stored
// target until the object exists, then deletes itself. Moves every tick but only ends on a 60 Hz frame, so the
// mission waits equally long at every rate.
void CMissionChild3Child1::Exec0Event() {
	TICK_EVERY(this);
	CMissionChild3 * parent = (CMissionChild3 *)getParentAction();
	D3DVECTOR goal = target;
	CActBase * player = g_lpActMan->GetAction(parent->standIn->stateID);
	if (player != NULL) {
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject != NULL) {
			SetTranslateTransformedCoord(&subject->position.x);
			RotateX(subject->someAngleYZ);
			RotateZ(subject->someAngleXY);
			RotateY(subject->someAngleXZ + 0x8000);
			float offset[3] = { 0.5f, 17.0f, 0.0f };
			TransformVertex((float *)&goal, offset);
		}
	}
	float inverse = 1.0f / duration;
	spin[0] += TickWhole(TickRest(this, 0), 0xE38);
	position.x = t * ((goal.x - start.x) * inverse) + start.x;
	position.y = t * ((goal.y - start.y) * inverse) + start.y;
	position.z = t * ((goal.z - start.z) * inverse) + start.z;
	float frameEnd = t + 1.0f;
	t += g_step;
	if (g_frame && frameEnd >= duration) {
		SetDelete(this);
		SetDeleteChild(m_lpChild);
	}
}

// Address: 0x00051420
void CMissionChild3Child1::DrawListEvent(unsigned phase) {
	if (phase == 0) {
		PushMatrix();
		SetTranslateTransformedCoord((float *)&position);
		RotateCoord(angles, 0);
		RotateCoord(spin, 0);
		TranslateY(-3.0f);
		effect->Draw(NULL, 0.0f);
		PopMatrix();
	}
}

inline CMissionChild3Child2::CMissionChild3Child2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	cameraActive = 0;
}

// Address: 0x00051480
CMissionChild3Child2::~CMissionChild3Child2() {
}

// Address: 0x00051490
// Like CMissionChild1Child2::DrawListEvent, but looks at the CMissionChild3Child1 effect. Runs every tick.
void CMissionChild3Child2::Exec1Event() {
	TICK_EVERY(this);
	cameraActive = 0;
	CMissionChild3 * parent = (CMissionChild3 *)getParentAction();
	CActBase * player = g_lpActMan->GetAction(parent->standIn->stateID);
	if (player != NULL) {
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject != NULL) {
			cameraActive = 1;
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&subject->position.x);
			RotateX(subject->someAngleYZ);
			RotateZ(subject->someAngleXY);
			RotateY(subject->someAngleXZ + 0x8000);
			float offset[3] = { 0.0f, 18.0f, 40.0f };
			TransformVertex(cameraPosition, offset);
			cameraTarget[0] = subject->attachPointsWorld[3].x;
			cameraTarget[1] = subject->attachPointsWorld[3].y;
			cameraTarget[2] = subject->attachPointsWorld[3].z;
			cameraFov = 0x2000;
			cameraRoll = 0xAAA;
			PopMatrix();
			CMissionChild3Child1 * projectile = (CMissionChild3Child1 *)g_lpActMan->GetAction(parent->childActID);
			if (projectile != NULL) {
				cameraTarget[0] = projectile->position.x;
				cameraTarget[1] = projectile->position.y;
				cameraTarget[2] = projectile->position.z;
			}
		}
	}
}

// Address: 0x000515B0
void CMissionChild3Child2::DrawListEvent(unsigned phase) {
	if (cameraActive != 0 && phase == 0x13) {
		g_pMGameGLInterface->setViewport(NULL);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(cameraPosition, cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)cameraPosition);
		g_lightStack.LoadLightSettings((D3DVECTOR *)cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x0018AE10
// Address: 0x0018CA10
CResourceManager g_ResourceManager;

// Address: 0x001F9808
ePLAYERCHARID charIds[32] = {
	(ePLAYERCHARID)6,
	(ePLAYERCHARID)2,
	(ePLAYERCHARID)1,
	(ePLAYERCHARID)0,
	(ePLAYERCHARID)3,
	(ePLAYERCHARID)8,
	(ePLAYERCHARID)5,
	(ePLAYERCHARID)9,
	(ePLAYERCHARID)4,
	(ePLAYERCHARID)0xa,
	(ePLAYERCHARID)0x14,
	(ePLAYERCHARID)0x15,
	(ePLAYERCHARID)0xc,
	(ePLAYERCHARID)0x10,
	(ePLAYERCHARID)0xe,
	(ePLAYERCHARID)0xd,
	(ePLAYERCHARID)0xf,
	(ePLAYERCHARID)0xb,
	(ePLAYERCHARID)0x11,
	(ePLAYERCHARID)0x13,
	(ePLAYERCHARID)7,
	(ePLAYERCHARID)0x17,
	(ePLAYERCHARID)0x12,
	(ePLAYERCHARID)0x16,
	(ePLAYERCHARID)0x18,
	(ePLAYERCHARID)0x18,
	(ePLAYERCHARID)0x18,
	(ePLAYERCHARID)0x18,
	(ePLAYERCHARID)0x18,
	(ePLAYERCHARID)0x18,
	(ePLAYERCHARID)0x18,
	(ePLAYERCHARID)0x18
};

// Address: 0x001F9888
CMission::SwitcherMethod CMission::fMissionDefaultMethods[119] = {
	&CMission::InitMssnBin, &CMission::WaitMssnBin, &CMission::Nop0Arg,
	&CMission::InitMssnDat, &CMission::WaitMssnDat, &CMission::InitMark,
	&CMission::WaitMark, &CMission::ReadResourceList, &CMission::LoadResources,
	&CMission::InitStage1, &CMission::WaitStage1, &CMission::InitStage2,
	&CMission::WaitStage2, &CMission::Nop0Arg, &CMission::RunImmediateCmds,
	&CMission::RunCmds, &CMission::blockingCmd0xE2_1, &CMission::blockingCmd0xE2_2,
	&CMission::playEvent_1, &CMission::playEvent_2, &CMission::gameOverIfDeadOrLost_1,
	&CMission::gameOverIfDeadOrLost_2, &CMission::gameOverIfDeadOrLost_3, &CMission::gameOverIfDeadOrLost_4,
	&CMission::victoryDance_1, &CMission::victoryDance_2, &CMission::victoryDance_3,
	&CMission::victoryDance_4, &CMission::victoryDance_5, &CMission::victoryDance_6,
	&CMission::playTalkEvent_1, &CMission::playTalkEvent_2, &CMission::PauseForReconnect,
	&CMission::EndReconnectPause, &CMission::ShowCommandText, &CMission::UpdateCommandText,
	&CMission::StartYesNoChoice1, &CMission::FinishYesNoChoice1, &CMission::ShowTextWindow0,
	&CMission::WaitTextWindow0, &CMission::StartYesNoChoice0, &CMission::FinishYesNoChoice0,
	&CMission::ShowTextWindow2, &CMission::WaitTextWindow2, &CMission::StartYesNoChoice2,
	&CMission::FinishYesNoChoice2, &CMission::GoToState2F, &CMission::GoToState30,
	&CMission::EndEffects, &CMission::Nop0Arg, &CMission::StartCountdown,
	&CMission::WaitCountdown, &CMission::StartMusic, &CMission::WaitForMusic,
	&CMission::ResultsStep1, &CMission::WaitForOverlayAnswer, &CMission::MakeCopSpawnView,
	&CMission::WaitForAction, &CMission::FadeToBlack, &CMission::LeaveAfterFade,
	&CMission::setPauseOpts_1, &CMission::setPauseOpts_2, &CMission::EndCharacterSelect,
	&CMission::WaitCharacterSelect, &CMission::ShowRoboyMenu, &CMission::LeaveByRoboyExit,
	&CMission::RankByFlags, &CMission::WaitCountdown2, &CMission::StartMusic2,
	&CMission::WaitForMusic2, &CMission::ResultsStep2, &CMission::WaitForOverlayAnswer,
	&CMission::SendPlayersAlongPath, &CMission::WaitCountdown3, &CMission::StartMusic3,
	&CMission::WaitForMusic3, &CMission::PlaceResultPlayers, &CMission::WaitForOverlayAnswer,
	&CMission::StartMusic4, &CMission::WaitForMusic4, &CMission::ResultsStep3,
	&CMission::WaitForOverlayAnswer, &CMission::RankByTags, &CMission::WaitCountdown4,
	&CMission::StartMusic5, &CMission::WaitForMusic5, &CMission::ResultsStep4,
	&CMission::WaitForOverlayAnswer, &CMission::endTestRun_1, &CMission::endTestRun_2,
	&CMission::endTestRun_3, &CMission::endTestRun_4, &CMission::waitForSomePlayerState,
	&CMission::exitInstant_1, &CMission::exitInstant_2, &CMission::exitFadeToLoad_1,
	&CMission::exitFadeToLoad_2, &CMission::exitCutToLoad_1, &CMission::exitCutToLoad_2,
	&CMission::exitNoNewMission_1, &CMission::exitNoNewMission_2, &CMission::exitNextChapter,
	&CMission::exitNextChapter_chap9, &CMission::exitToMenuSelectedMission_1, &CMission::exitFadeToLoad_2,
	&CMission::OpenUncoveredPause, &CMission::WaitUncoveredPauseClosed, &CMission::CreateNextMission,
	&CMission::WaitNextMission, &CMission::RunCmdsNoBlocking, &CMission::RunTransition,
	&CMission::MakeSpawnChild, &CMission::WaitDestructChild1, &CMission::SpawnWhenLoaded,
	&CMission::RegisterPlayerFile, &CMission::SpawnPlayer, &CMission::WaitDestructChild3,
	&CMission::CreateEventCoveredPause, &CMission::DeleteWhenNextMssnReady,
};

// Address: 0x001F9A68
CMission::SwitcherMethod CMission::fMissionUncoveredPauseMethods[119] = {
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, &CMission::blockingCmd0xE2_1, &CMission::blockingCmd0xE2_2,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, &CMission::PauseForReconnect,
	&CMission::EndReconnectPause, &CMission::ShowCommandText, &CMission::UpdateCommandText,
	&CMission::StartYesNoChoice1, &CMission::FinishYesNoChoice1, &CMission::ShowTextWindow0,
	&CMission::WaitTextWindow0, &CMission::StartYesNoChoice0, &CMission::FinishYesNoChoice0,
	&CMission::ShowTextWindow2, &CMission::WaitTextWindow2, &CMission::StartYesNoChoice2,
	&CMission::FinishYesNoChoice2, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, &CMission::MakeCopSpawnView,
	&CMission::WaitForAction, &CMission::FadeToBlack, &CMission::LeaveAfterFade,
	&CMission::setPauseOpts_1, &CMission::setPauseOpts_2, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL,
};

// Address: 0x001F9C48
CMission::SwitcherMethod CMission::fMissionCoveredPauseMethods[119] = {
	&CMission::InitMssnBin, &CMission::WaitMssnBin, &CMission::Nop0Arg,
	&CMission::InitMssnDat, &CMission::WaitMssnDat, &CMission::InitMark,
	&CMission::WaitMark, &CMission::ReadResourceList, &CMission::LoadResources,
	&CMission::InitStage1, &CMission::WaitStage1, &CMission::InitStage2,
	&CMission::WaitStage2, &CMission::Nop0Arg, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, &CMission::ShowRoboyMenu, &CMission::LeaveByRoboyExit,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, &CMission::exitCutToLoad_1, &CMission::exitCutToLoad_2,
	&CMission::exitNoNewMission_1, &CMission::exitNoNewMission_2, &CMission::exitNextChapter,
	&CMission::exitNextChapter_chap9, NULL, NULL,
	&CMission::OpenUncoveredPause, &CMission::WaitUncoveredPauseClosed, &CMission::CreateNextMission,
	&CMission::WaitNextMission, NULL, NULL,
	&CMission::MakeSpawnChild, &CMission::WaitDestructChild1, &CMission::SpawnWhenLoaded,
	&CMission::RegisterPlayerFile, &CMission::SpawnPlayer, &CMission::WaitDestructChild3,
	&CMission::CreateEventCoveredPause, &CMission::DeleteWhenNextMssnReady,
};

// Address: 0x001F9E28
CMission::SwitcherMethod CMission::fMissionEventMethods[119] = {
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	&CMission::MakeSpawnChild, &CMission::WaitDestructChild1, &CMission::SpawnWhenLoaded,
	&CMission::RegisterPlayerFile, &CMission::SpawnPlayer, &CMission::WaitDestructChild3,
	&CMission::CreateEventCoveredPause, &CMission::DeleteWhenNextMssnReady,
};

// Address: 0x001FA008
// The manager's steps by execSwitchValue. Step 3 is the same as step 1.
void (__fastcall * stepTable[21])(CMissionManager *) = {
	missionSteps::loadFirstMission, missionSteps::finishMissionLoad, missionSteps::loadNextMission, missionSteps::finishMissionLoad,
	missionSteps::waitOldMissionGone, missionSteps::waitNextMissionLoad, missionSteps::swapInNextMission, missionSteps::runMission,
	missionSteps::queuePressorTexture, missionSteps::waitPressorTexture, missionSteps::startDebugKeyEditor_MAYBE, missionSteps::runDebugKeyEditor_MAYBE,
	missionSteps::createKeyEditorMission_MAYBE, missionSteps::finishKeyEditorMission_MAYBE, missionSteps::startKeyEditorMission_MAYBE, missionSteps::waitKeyEditorMissionEnd_MAYBE,
	missionSteps::prepareKeySave_MAYBE, missionSteps::runKeySave_MAYBE, missionSteps::queueTitleFile, missionSteps::startTitleDemo,
	missionSteps::endTitleDemo
};

// Used by runNonblockingCmd
eACTID spawnPickupList(CActBase * parent, OffCnt * pickupList);
int  newTalkCharLive(CMission * mssn, TalkCharacter * talkChar, UINT talkCharIndex, UINT talkEvent);
int  SpawnMysteryTape(CActBase * parent, MysteryTapePlacement * param);
int  SpawnSoul(CActBase * mssn, GraffitiSoul * soul);
void SpawnGraffitiSoulView(CActBase * mssn, GraffitiSoul * soul);
void SpawnFlags(CActBase * mssn, struct OffCnt * lpFlagList);
void DeleteFlagList();
void showOverlay1(CmdArg * args);
void showOverlay2(CmdArg * args);

// Address: 0x000585E0
// Runs a nonblocking command if its flag conditions hold. Immediate commands that don't block use it too.
//
// Loader commands (0x2C to 0x39) queue their file when nothing is being read and become the pending loader command.
// runNonblockingCmds creates the resource once the file is in. Commands that make regions, warps, teleporters or
// objects keep them in a list indexed by the first argument and free the previous one first.
//
// Almost every command then writes its state flags. Those that return early (slot in use, soul already spawned,
// unusable opcode) write none, and 0x4D writes them twice.
//
// A spawn sets the player slot's globals: 0x2D character, 0x4D start coordinates, 0x6D block, 0x8D end position, 0xAD
// controller, and 0xCD, 0xED, 0x10D and 0x12D for the command's extras. Argument 5 of the player spawns holds two
// 16-bit values.
void CMission::runNonblockingCmd(Cmd * calls, UINT index) {
	Cmd * cmd = calls + index;
	int slot;
	CPlayerSlots * child;
	if (!g_SaveData.CheckFlagConditions((DWORD *)cmd->header.conditions.offset.p, calls[index].header.conditions.count)) {
		return;
	}
	if (hasPendingLoaderCmd == 0) {
		switch (cmd->header.opcode) {
		case CMD_LOADCURRENTPLAYER:
			if (!IsReadPending() && FileQueue(eFILETYPE_CURRENT_PLAYER, 0)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADCHARACTER:
			if (!IsReadPending() && FileQueue(eFILETYPE_PLAYER, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADENEMY:
			if (!IsReadPending() && FileQueue(eFILETYPE_ENEMY, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADSTAGEOBJ:
			if (!IsReadPending() && FileQueue(eFILETYPE_STAGEOBJ, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADCAROBJ:
			if (!IsReadPending() && FileQueue(eFILETYPE_CAROBJ, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADTALKEVENT:
			if (!IsReadPending() && FileQueue(eFILETYPE_TALKEVENT, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADEVENT:
			if (!IsReadPending() && FileQueue(eFILETYPE_EVENT, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADSPRNORM:
			if (!IsReadPending() && FileQueue(eFILETYPE_SPRNORM, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADMISC:
			if (!IsReadPending() && FileQueue(eFILETYPE_MISC, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADPEOPLE:
			if (!IsReadPending() && FileQueue(eFILETYPE_PEOPLE, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADCHARICON:
			if (!IsReadPending() && FileQueue(eFILETYPE_CHARICON, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADEFFECT:
			if (!IsReadPending() && FileQueue(eFILETYPE_EFFECT, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADMAP:
			if (!IsReadPending() && FileQueue(eFILETYPE_MAP, cmd->args[0].i)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		case CMD_LOADCURRENTCHARICON_MAYBE:
			if (!IsReadPending() && FileQueue(eFILETYPE_CURRENT_CHARICON_MAYBE, 0)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		}
	}
	switch (cmd->header.opcode) {
	case CMD_FREECURRENTPLAYER:
		g_ResourceManager.FreeResource(eRESTYPE_CURRENTPLAYER, 0);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECHARACTER:
		g_ResourceManager.FreeResource(eRESTYPE_CHARACTER, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEENEMY:
		g_ResourceManager.FreeResource(eRESTYPE_ENEMY_MAYBE, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREESTAGEOBJ:
		g_ResourceManager.FreeResource(eRESTYPE_STAGEOBJECT, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECAROBJ:
		g_ResourceManager.FreeResource((eRESTYPE)7, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREETALKEVENT:
		g_ResourceManager.FreeResource(eRESTYPE_TALKEVENT, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEEVENT:
		g_ResourceManager.FreeResource(eRESTYPE_EVENT, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREESPRNORM:
		g_ResourceManager.FreeResource(eRESTYPE_DISPSPRNORM1, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEMISC:
		g_ResourceManager.FreeResource(eRESTYPE_MISC, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEPEOPLE:
		g_ResourceManager.FreeResource(eRESTYPE_PEOPLE, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECHARICON:
		g_ResourceManager.FreeResource(eRESTYPE_CHARICON, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEEFFECT:
		g_ResourceManager.FreeResource(eRESTYPE_PARTICLEANDSOUNDFX, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEMAP:
		g_ResourceManager.FreeResource(eRESTYPE_MAP, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECURRENTCHARICON_MAYBE:
		g_ResourceManager.FreeResource((eRESTYPE)0x10, 0);
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNPLAYER: {
		UINT mode = g_lpActMan->GetGlobal((eGLOBAL)0xB);
		slot = cmd->args[0].i;
		int charId;
		SomePerPlayerObjMember * preset = (SomePerPlayerObjMember *)g_lpActMan->GetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SETBYMSSNMGR_BASE));
		child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		charId = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_P1));
		if (charId == -1) {
			return;
		}
		switch (mode) {
		case 1:
			g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE));
			member->startFlags_MAYBE = 0;
			if (preset != NULL) {
				member = preset;
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_ALSO_MAYBE), charId);
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), preset);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_ENDPOS), 0);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xCD), (UINT)cmd->args[5].i >> 16);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x10D), cmd->args[3].i);
			}
			break;
		case 0:
		case 2:
		case 3: {
			int spawnIndex = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE));
			D3DVECTOR * endPosition = NULL;
			member->startFlags_MAYBE = 0;
			if (preset != NULL) {
				member = preset;
				preset->path = NULL;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), preset);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_ENDPOS), 0);
				if (preset->state == 2) {
					if (layout->multipleControllers != 0) {
						g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
					} else if (cmd->args[1].i < 0) {
						g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
					} else {
						g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i + 4);
					}
				} else {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
				}
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_ALSO_MAYBE), charId);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x10D), cmd->args[3].i);
			} else {
				member->state = 0;
				member->startSpeed = 0;
				if (spawnIndex >= 0) {
					Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[spawnIndex];
					switch (coord->type) {
					case COORDTYPE_START:
					case COORDTYPE_STARTDEST: {
						vCopy(&member->startPosMaybe, &coord->startPos);
						vCopy(&member->startAngleX, coord->startAngles);
						break;
					}
					}
					UINT type = coord->type;
					if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
						endPosition = &endPositions[slot];
						*endPosition = coord->endPos;
					}
				}
				member->movementState = 0;
				member->inputRecord = NULL;
				member->path = NULL;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
				if (layout->multipleControllers != 0) {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
				} else if (cmd->args[1].i < 0) {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
				} else {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i + 4);
				}
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_ALSO_MAYBE), charId);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xED), cmd->args[2].i - 1);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x10D), cmd->args[3].i);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x12D), (UINT)cmd->args[5].i & 0xFFFF);
			}
			g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xCD), (UINT)cmd->args[5].i >> 16);
			break;
		}
		}
		child->perPlayer[slot] = *member;
		if ((UINT)cmd->args[4].i > 0) {
			OffCnt * list = &((OffCnt *)layout->characterPreviewLists.offset.p)[cmd->args[4].i - 1];
			for (UINT i = 0; i < list->count; i++) {
				CharPreview * preview = &((CharPreview *)list->offset.p)[i];
				if (!g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)preview->charId)) {
					continue;
				}
				if (g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1) == preview->charId) {
					continue;
				}
				switch (preview->kind) {
				case 1:
					for (UINT freeSlot = 4; freeSlot < 0x20; freeSlot++) {
						if (!g_lpActMan->ActionIDAvail((eACTID)(freeSlot + eACTID_SOMEPLAYERSTATE_MIN))) {
							continue;
						}
						if (g_lpActMan->GetGlobal((eGLOBAL)(freeSlot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER)) != 0) {
							continue;
						}
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + eGLOBAL_CHARID_ALSO_MAYBE), preview->charId);
						CPlayerSlots * freeChild = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
						SomePerPlayerObjMember * freeMember = &perPlayer[freeSlot];
						*freeMember = freeChild->perPlayer[freeSlot];
						int coordIndex = preview->coordIndex;
						D3DVECTOR * freeEndPosition = NULL;
						freeMember->state = 4;
						freeMember->startFlags_MAYBE = 0;
						freeMember->startSpeed = 0;
						if (coordIndex >= 0) {
							Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
							switch (coord->type) {
							case COORDTYPE_START:
							case COORDTYPE_STARTDEST: {
								vCopy(&freeMember->startPosMaybe, &coord->startPos);
								vCopy(&freeMember->startAngleX, coord->startAngles);
								break;
							}
							}
							UINT type = coord->type;
							if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
								freeEndPosition = &endPositions[freeSlot];
								*freeEndPosition = coord->endPos;
							}
						}
						freeMember->movementState = 0;
						freeMember->inputRecord = NULL;
						freeMember->path = &((BinPlayerPath *)layout->playerPaths.offset.p)[preview->pathIndex];
						freeChild->perPlayer[freeSlot] = *freeMember;
						g_lpActMan->SetGlobalPointer((eGLOBAL)(freeSlot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), freeMember);
						g_lpActMan->SetGlobalPointer((eGLOBAL)(freeSlot + eGLOBAL_ENDPOS), freeEndPosition);
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + 0xCD), 1);
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + 0x10D), 0);
						break;
					}
					break;
				case 0: {
					if (talkCharactersAllocated[preview->talkCharIndex] > 0) {
						CActBase * talk = g_lpActMan->GetAction(talkCharactersAllocated[preview->talkCharIndex]);
						if (talk != NULL) {
							talk->SetDelete(talk);
							talk->SetDeleteChild(talk->m_lpChild);
						}
						talkCharactersAllocated[preview->talkCharIndex] = (eACTID)0;
					}
					talkCharactersAllocated[preview->talkCharIndex] = (eACTID)newTalkCharLive(this,
						&((TalkCharacter *)layout->talkCharacters.offset.p)[preview->talkCharIndex], preview->talkCharIndex, preview->talkEvent);
					break;
				}
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SPAWNPOVPLAYER: {
		slot = cmd->args[0].i;
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_ALSO_MAYBE), cmd->args[1].i);
		child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		int coordIndex = cmd->args[2].i;
		D3DVECTOR * endPosition = NULL;
		member->state = 0;
		member->startFlags_MAYBE = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosMaybe, &coord->startPos);
				vCopy(&member->startAngleX, coord->startAngles);
				break;
			}
			}
			UINT type = coord->type;
			if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
				endPosition = &endPositions[slot];
				*endPosition = coord->endPos;
			}
		}
		member->movementState = 0;
		member->inputRecord = NULL;
		member->path = NULL;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		if (layout->multipleControllers != 0) {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[3].i);
		} else if (cmd->args[3].i < 0) {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[3].i);
		} else {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[3].i + 4);
		}
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xED), cmd->args[4].i - 1);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x10D), (UINT)cmd->args[5].i & 0xFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x12D), 0);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xCD), (UINT)cmd->args[5].i >> 16);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SPAWNCHARACTER: {
		UINT slot = cmd->args[0].i;
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_ALSO_MAYBE), cmd->args[1].i);
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		int coordIndex = cmd->args[2].i;
		D3DVECTOR * endPosition = NULL;
		member->state = 0;
		member->startFlags_MAYBE = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosMaybe, &coord->startPos);
				vCopy(&member->startAngleX, coord->startAngles);
				break;
			}
			}
			UINT type = coord->type;
			if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
				endPosition = &endPositions[slot];
				*endPosition = coord->endPos;
			}
		}
		member->movementState = 0;
		member->inputRecord = NULL;
		member->path = NULL;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x10D), cmd->args[3].i);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x12D), cmd->args[4].i);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xCD), cmd->args[5].i);
		WriteListenerFlags(cmd);
		break;
	}
	case 90: {
		UINT slot = cmd->args[0].i;
		DWORD charId = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_P1));
		if (charId != 0xFFFFFFFF) {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_ALSO_MAYBE), charId);
			CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
			SomePerPlayerObjMember * member = &perPlayer[slot];
			*member = child->perPlayer[slot];
			int coordIndex = cmd->args[1].i;
			D3DVECTOR * endPosition = NULL;
			member->state = 0;
			member->startFlags_MAYBE = 0;
			member->startSpeed = 0;
			if (coordIndex >= 0) {
				Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
				switch (coord->type) {
				case COORDTYPE_START:
				case COORDTYPE_STARTDEST: {
					vCopy(&member->startPosMaybe, &coord->startPos);
					vCopy(&member->startAngleX, coord->startAngles);
					break;
				}
				}
				UINT type = coord->type;
				if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
					endPosition = &endPositions[slot];
					*endPosition = coord->endPos;
				}
			}
			member->movementState = 0;
			member->inputRecord = NULL;
			member->path = NULL;
			child->perPlayer[slot] = *member;
			g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
			g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xED), 0xFFFFFFFF);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x10D), cmd->args[2].i);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + 0x12D), cmd->args[3].i);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + 0xCD), cmd->args[4].i);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_MOVEPLAYER: {
		UINT slot = cmd->args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE), cmd->args[1].i);
		int coordIndex = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE));
		D3DVECTOR * endPosition = NULL;
		member->state = 0;
		member->startFlags_MAYBE = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &((Coordinates *)layout->coordinates.offset.p)[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosMaybe, &coord->startPos);
				vCopy(&member->startAngleX, coord->startAngles);
				break;
			}
			}
			UINT type = coord->type;
			if (type > COORDTYPE_START && type <= COORDTYPE_STARTDEST) {
				endPosition = &endPositions[slot];
				*endPosition = coord->endPos;
			}
		}
		member->movementState = 0;
		member->inputRecord = NULL;
		member->path = NULL;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		if (cmd->args[2].i != 0 && IsPlayerSettingOn(1, 0x200) != 0) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					if ((Random() & 0x10) != 0) {
						playProfKClip(0x31, player->charID, 0);
					} else {
						playProfKClip(0x32, player->charID, 0);
					}
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SETPLAYERPATH: {
		UINT slot = calls[index].args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		void * path = &((BinPlayerPath *)layout->playerPaths.offset.p)[calls[index].args[1].i];
		member->state = 4;
		member->inputRecord = NULL;
		member->path = path;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SETPLAYERRECORDING: {
		UINT slot = calls[index].args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xB);
		SomePerPlayerObjMember * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		SomePerPlayerObjMember * recording = ((SomePerPlayerObjMember * *)layout->recordings.offset.p)[calls[index].args[1].i];
		*member = *recording;
		child->perPlayer[slot] = *recording;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER), member);
		WriteListenerFlags(cmd);
		break;
	}
	case 77: {
		// Removes a player's state action. Writes the flags twice, like the original.
		CActBase * stateAct = g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
		if (stateAct != NULL) {
			stateAct->SetDelete(stateAct);
			stateAct->SetDeleteChild(stateAct->m_lpChild);
		}
		WriteListenerFlags(cmd);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_GAMEOVER: {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			switch (cmd->args[1].i) {
			case 1:
				state->state = 0xC;
				break;
			case 2:
				state->state = 0xC;
				break;
			case 0:
				state->state = 0xB;
				break;
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_RESETACTIONCOUNTERS: {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				player->resetActionCounters();
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SETPLAYERQUANTITIES: {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				player->setQuantities(cmd->args[1].i, cmd->args[2].i, cmd->args[3].i);
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SHOWCHARSELECT_MAYBE: {
		new CCharacterSelect(this, eACTID_CHARACTERSELECT, (eACTFLAG)0,
			&((OffCnt *)layout->characterPreviewLists.offset.p)[cmd->args[0].i],
			(Coordinates *)layout->coordinates.offset.p,
			&((BinPlayerPath *)layout->playerPaths.offset.p)[cmd->args[1].i], &((BinPlayerPath *)layout->playerPaths.offset.p)[cmd->args[2].i], &((BinPlayerPath *)layout->playerPaths.offset.p)[cmd->args[3].i]);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SETONSCREENTIMER:
		m_dwOnscreenTimerFrames = cmd->args[0].i * 60;
		WriteListenerFlags(cmd);
		break;
	case CMD_DECREASEONSCREENTIMER:
		if (m_dwOnscreenTimerFrames > 0) {
			m_dwOnscreenTimerFrames--;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_INCREASEOFFSCREENTIMER:
		g_SaveData.IncreaseTimer((eTIMER)cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_INCREASEONSCREENTIMER:
		m_dwOnscreenTimerFrames++;
		WriteListenerFlags(cmd);
		break;
	case CMD_WAIT:
		// Starts the wait. Its flags are written when pendingWaitFrames runs out.
		if (pendingWaitCmd == NULL) {
			pendingWaitCmd = cmd;
			pendingWaitFrames = cmd->args[0].i * 60;
		}
		return;
	case CMD_SETOFFSCREENTIMER:
		g_SaveData.SetTimer((eTIMER)cmd->args[0].i, cmd->args[1].i * 60);
		WriteListenerFlags(cmd);
		break;
	case CMD_CREATEPLANEREGION:
		if (planeRegionsAllocated[cmd->args[0].i] != 0) {
			g_PlaneRegionManager.freePlaneRegion(planeRegionsAllocated[cmd->args[0].i]);
		}
		planeRegionsAllocated[cmd->args[0].i] = g_PlaneRegionManager.AddPlaneRegion(
			&((PlaneRegionSource *)layout->planeRegions.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 93:
		if (planeRegionsAllocated[cmd->args[0].i] != 0) {
			g_PlaneRegionManager.freePlaneRegion(planeRegionsAllocated[cmd->args[0].i]);
			planeRegionsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNPICKUPS: {
		if ((int)pickupListsAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)pickupListsAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
		}
		pickupListsAllocated[cmd->args[0].i] = spawnPickupList(this, &((OffCnt *)layout->pickupLists.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	}
	case 95: {
		if ((int)pickupListsAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)pickupListsAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			pickupListsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 96: {
		CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
		if (manager != NULL) {
			if (stationaryCarsListsAllocated[cmd->args[0].i].items != NULL) {
				for (UINT i = 0; i < stationaryCarsListsAllocated[cmd->args[0].i].count; i++) {
					CActBase * act = g_lpActMan->GetAction(stationaryCarsListsAllocated[cmd->args[0].i].items[i]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
			} else {
				stationaryCarsListsAllocated[cmd->args[0].i].count = ((ActIdList *)layout->stationaryCarsLists.offset.p)[cmd->args[0].i].count;
				stationaryCarsListsAllocated[cmd->args[0].i].items = (eACTID *)operator new(stationaryCarsListsAllocated[cmd->args[0].i].count * sizeof(eACTID));
			}
			StageObjectSpawn * records = (StageObjectSpawn *)((OffCnt *)layout->stationaryCarsLists.offset.p)[cmd->args[0].i].offset.p;
			for (UINT i = 0; i < stationaryCarsListsAllocated[cmd->args[0].i].count; i++, records++) {
				stationaryCarsListsAllocated[cmd->args[0].i].items[i] = manager->SpawnFromRecord(records, 0, 0xFFFFFFFF, -1);
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 97: {
		CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
		if (manager != NULL) {
			if (stationaryCarsListsAllocated[cmd->args[0].i].items != NULL) {
				for (UINT i = 0; i < stationaryCarsListsAllocated[cmd->args[0].i].count; i++) {
					CActBase * act = g_lpActMan->GetAction(stationaryCarsListsAllocated[cmd->args[0].i].items[i]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete stationaryCarsListsAllocated[cmd->args[0].i].items;
				stationaryCarsListsAllocated[cmd->args[0].i].items = NULL;
				stationaryCarsListsAllocated[cmd->args[0].i].count = 0;
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SPAWNOBJECTS: {
		CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
		if (manager != NULL) {
			ActIdList * list = &objectListsAllocated[cmd->args[0].i];
			if (list->items != NULL) {
				for (UINT i = 0; i < objectListsAllocated[cmd->args[0].i].count; i++) {
					CActBase * act = g_lpActMan->GetAction(objectListsAllocated[cmd->args[0].i].items[i]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
			} else {
				list->count = 1;
				objectListsAllocated[cmd->args[0].i].items = (eACTID *)operator new(objectListsAllocated[cmd->args[0].i].count * sizeof(eACTID));
			}
			StageObjectSpawn * spawns = (StageObjectSpawn *)((OffCnt *)layout->objectLists.offset.p)[cmd->args[0].i].offset.p;
			for (UINT i = 0; i < objectListsAllocated[cmd->args[0].i].count; i++) {
				objectListsAllocated[cmd->args[0].i].items[i] = manager->MakeSpawnAction(spawns, ((OffCnt *)layout->objectLists.offset.p)[cmd->args[0].i].count);
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 99: {
		CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
		if (manager != NULL) {
			if (objectListsAllocated[cmd->args[0].i].items != NULL) {
				for (UINT i = 0; i < objectListsAllocated[cmd->args[0].i].count; i++) {
					CActBase * act = g_lpActMan->GetAction(objectListsAllocated[cmd->args[0].i].items[i]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete objectListsAllocated[cmd->args[0].i].items;
				objectListsAllocated[cmd->args[0].i].items = NULL;
				objectListsAllocated[cmd->args[0].i].count = 0;
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_PLACETALKCHARACTER:
		if (talkCharactersAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction(talkCharactersAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			talkCharactersAllocated[cmd->args[0].i] = (eACTID)0;
		}
		talkCharactersAllocated[cmd->args[0].i] = (eACTID)newTalkCharLive(this,
			&((TalkCharacter *)layout->talkCharacters.offset.p)[cmd->args[0].i], cmd->args[0].i, cmd->args[1].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVETALKCHARACTER:
		if (talkCharactersAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction(talkCharactersAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			talkCharactersAllocated[cmd->args[0].i] = (eACTID)0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNPEDESTRIANS: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			if (pedestrianListsAllocated[cmd->args[0].i] != 0) {
				CActBase * act = g_lpActMan->GetAction((eACTID)pedestrianListsAllocated[cmd->args[0].i]);
				if (act != NULL) {
					act->SetDelete(act);
					act->SetDeleteChild(act->m_lpChild);
				}
			}
			pedestrianListsAllocated[cmd->args[0].i] = manager->CreateEffectList(this, (BYTE *)((OffCnt *)layout->pedestrianLists.offset.p)[cmd->args[0].i].offset.p);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 103:
		if (pedestrianListsAllocated[cmd->args[0].i] != 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)pedestrianListsAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			pedestrianListsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_CREATECAMERAREGION:
		if (cameraRegionsAllocated[cmd->args[0].i] != 0) {
			g_CameraRegionManager.freeCameraRegion(cameraRegionsAllocated[cmd->args[0].i]);
		}
		cameraRegionsAllocated[cmd->args[0].i] = g_CameraRegionManager.AddCameraRegion(
			&((CameraRegionSource *)layout->cameraRegions.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 105:
		if (cameraRegionsAllocated[cmd->args[0].i] != 0) {
			g_CameraRegionManager.freeCameraRegion(cameraRegionsAllocated[cmd->args[0].i]);
			cameraRegionsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case 106:
		if (challengeRegionListsAllocated[cmd->args[0].i] != 0) {
			g_ChallengeRegionManager.freeChallengeRegion(challengeRegionListsAllocated[cmd->args[0].i]);
		}
		challengeRegionListsAllocated[cmd->args[0].i] = g_ChallengeRegionManager.AddRegion(
			&((ChallengeSteps *)layout->challengeRegionLists.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 107:
		if (challengeRegionListsAllocated[cmd->args[0].i] != 0) {
			g_ChallengeRegionManager.freeChallengeRegion(challengeRegionListsAllocated[cmd->args[0].i]);
			challengeRegionListsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_CREATEDEATHWARP:
		if (deathWarpsAllocated[cmd->args[0].i] != 0) {
			g_DeathWarpManager.freeDeathWarp(deathWarpsAllocated[cmd->args[0].i]);
		}
		deathWarpsAllocated[cmd->args[0].i] = g_DeathWarpManager.AddDeathWarp(
			&((DeathWarpSource *)layout->deathWarps.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 109:
		if (deathWarpsAllocated[cmd->args[0].i] != 0) {
			g_DeathWarpManager.freeDeathWarp(deathWarpsAllocated[cmd->args[0].i]);
			deathWarpsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case 110:
		if ((int)graffitiSoulsAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)graffitiSoulsAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
		}
		graffitiSoulsAllocated[cmd->args[0].i] = SpawnSoul(this, &((GraffitiSoul *)layout->graffitiSouls.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 111:
		if ((int)graffitiSoulsAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)graffitiSoulsAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			graffitiSoulsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case 112:
		if (boxRegionListsAllocated[cmd->args[0].i] != 0) {
			g_BoxRegionManager.freeBoxRegion((unsigned *)boxRegionListsAllocated[cmd->args[0].i]);
		}
		boxRegionListsAllocated[cmd->args[0].i] = g_BoxRegionManager.AddBoxRegion(
			&((AreaSource *)layout->boxRegionLists.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 113:
		if (boxRegionListsAllocated[cmd->args[0].i] != 0) {
			g_BoxRegionManager.freeBoxRegion((unsigned *)boxRegionListsAllocated[cmd->args[0].i]);
			boxRegionListsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_CREATEEXITNAMEREGION:
		if (exitNameRegionsAllocated[cmd->args[0].i] != 0) {
			g_ExitNameRegionManager.freeExitNameRegion(exitNameRegionsAllocated[cmd->args[0].i]);
		}
		exitNameRegionsAllocated[cmd->args[0].i] = g_ExitNameRegionManager.AddRegion(
			&((ExitNameRegionSource *)layout->exitNameRegions.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 115:
		if (exitNameRegionsAllocated[cmd->args[0].i] != 0) {
			g_ExitNameRegionManager.freeExitNameRegion(exitNameRegionsAllocated[cmd->args[0].i]);
			exitNameRegionsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case 116:
		if (racePathListsAllocated[cmd->args[0].i] != 0) {
			g_RacePathManager.freeRacePath(racePathListsAllocated[cmd->args[0].i]);
		}
		racePathListsAllocated[cmd->args[0].i] = g_RacePathManager.AddRacePath(
			&((RacePathSource *)layout->racePathLists.offset.p)[cmd->args[0].i], cmd->args[1].i);
		WriteListenerFlags(cmd);
		break;
	case 117:
		if (racePathListsAllocated[cmd->args[0].i] != 0) {
			g_RacePathManager.freeRacePath(racePathListsAllocated[cmd->args[0].i]);
			racePathListsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case 118:
		if ((int)mysteryTapesAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)mysteryTapesAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
		}
		mysteryTapesAllocated[cmd->args[0].i] = SpawnMysteryTape(this, &((MysteryTapePlacement *)layout->mysteryTapes.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 119:
		if ((int)mysteryTapesAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)mysteryTapesAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			mysteryTapesAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNFLAGS:
		SpawnFlags(this, &((OffCnt *)layout->flagLists.offset.p)[calls[index].args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 121:
		DeleteFlagList();
		WriteListenerFlags(cmd);
		break;
	case 122:
		g_CarriedBall.Activate();
		g_CarriedBall.SetPosition(&((BinDeathBall *)layout->deathBalls.offset.p)[calls[index].args[0].i].position);
		WriteListenerFlags(cmd);
		break;
	case 124:
		if (teleportersAllocated[cmd->args[0].i] != 0) {
			g_TeleporterManager.freeTeleporter(teleportersAllocated[cmd->args[0].i]);
		}
		teleportersAllocated[cmd->args[0].i] = g_TeleporterManager.AddTeleporter(
			&((TeleporterSource *)layout->teleporters.offset.p)[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case 125:
		if (teleportersAllocated[cmd->args[0].i] != 0) {
			g_TeleporterManager.freeTeleporter(teleportersAllocated[cmd->args[0].i]);
			teleportersAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNTAGS:
		if (tagListActIDs[cmd->args[0].i] <= 0 || g_lpActMan->GetAction(tagListActIDs[cmd->args[0].i]) == NULL) {
			tagListActIDs[cmd->args[0].i] = spawnTags(this, missionId, stageId,
				&((OffCnt *)layout->tagLists.offset.p)[cmd->args[0].i]);
		}
		setFieldForAllTagsInList(tagListActIDs[cmd->args[0].i], 1);
		WriteListenerFlags(cmd);
		break;
	case 133:
		if (tagListActIDs[cmd->args[0].i] <= 0 || g_lpActMan->GetAction(tagListActIDs[cmd->args[0].i]) == NULL) {
			tagListActIDs[cmd->args[0].i] = spawnTags(this, missionId, stageId,
				&((OffCnt *)layout->tagLists.offset.p)[cmd->args[0].i]);
		}
		setFieldForAllTagsInList(tagListActIDs[cmd->args[0].i], 0);
		WriteListenerFlags(cmd);
		break;
	case 134:
		if (tagListActIDs[cmd->args[0].i] <= 0 || g_lpActMan->GetAction(tagListActIDs[cmd->args[0].i]) == NULL) {
			tagListActIDs[cmd->args[0].i] = spawnTags(this, missionId, stageId,
				&((OffCnt *)layout->tagLists.offset.p)[cmd->args[0].i]);
		}
		setFieldForAllTagsInList(tagListActIDs[cmd->args[0].i], 2);
		WriteListenerFlags(cmd);
		break;
	case 135:
		if (tagListActIDs[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction(tagListActIDs[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			tagListActIDs[cmd->args[0].i] = (eACTID)0;
		}
		WriteListenerFlags(cmd);
		break;
	case 136: {
		for (UINT i = 0; i < ((BinTagList *)layout->tagLists.offset.p)[cmd->args[0].i].count; i++) {
			g_SaveData.SetTagCovered(stageId, ((BinTagList *)layout->tagLists.offset.p)[cmd->args[0].i].entries[i].tagID_MAYBE, cmd->args[1].i, 7);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 137: {
		for (UINT i = 0; i < ((BinTagList *)layout->tagLists.offset.p)[cmd->args[0].i].count; i++) {
			g_SaveData.SetTagCovered(stageId, ((BinTagList *)layout->tagLists.offset.p)[cmd->args[0].i].entries[i].tagID_MAYBE, cmd->args[1].i, cmd->args[2].i);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 138:
		g_SaveData.ClearHeldSouls();
		WriteListenerFlags(cmd);
		break;
	case 139:
		g_SaveData.RestoreHeldSouls();
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNGRAFFITISOUL:
		// Spawns the soul once. Writes no flags if it was already spawned.
		if (!g_SaveData.GetSoulSpawned(((GraffitiSoul *)layout->graffitiSouls.offset.p)[cmd->args[0].i].soulId_MAYBE)) {
			g_SaveData.SetSoulSpawned(((GraffitiSoul *)layout->graffitiSouls.offset.p)[cmd->args[0].i].soulId_MAYBE);
			WriteListenerFlags(cmd);
			SpawnGraffitiSoulView(this, &((GraffitiSoul *)layout->graffitiSouls.offset.p)[cmd->args[0].i]);
		}
		return;
	case 160: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			manager->SetGraph(&((BoxGraph *)layout->enemyPaths_MAYBE.offset.p)[calls[index].args[0].i]);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 161: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			manager->SetGraph(NULL);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SPAWNENEMYGROUP: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			ActIdList * list = &enemyGroupListsAllocated[cmd->args[0].i];
			if (list->items != NULL) {
				for (UINT i = 0; i < enemyGroupListsAllocated[cmd->args[0].i].count; i++) {
					CActBase * act = g_lpActMan->GetAction(enemyGroupListsAllocated[cmd->args[0].i].items[i]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
			} else {
				list->count = ((ActIdList *)layout->enemyGroupLists_MAYBE.offset.p)[cmd->args[0].i].count;
				enemyGroupListsAllocated[cmd->args[0].i].items = (eACTID *)operator new(enemyGroupListsAllocated[cmd->args[0].i].count * sizeof(eACTID));
			}
			OffCnt * group = &((OffCnt *)layout->enemyGroupLists_MAYBE.offset.p)[cmd->args[0].i];
			for (UINT i = 0; i < enemyGroupListsAllocated[cmd->args[0].i].count; i++) {
				if (cmd->args[1].i != 0) {
					enemyGroupListsAllocated[cmd->args[0].i].items[i] = (eACTID)manager->SpawnMissionObject(this,
						&((MissionRecord *)layout->enemies.offset.p)[((int *)group->offset.p)[i]], 1);
				} else {
					enemyGroupListsAllocated[cmd->args[0].i].items[i] = (eACTID)manager->SpawnMissionObject(this,
						&((MissionRecord *)layout->enemies.offset.p)[((int *)group->offset.p)[i]], 0);
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 163: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			if (enemyGroupListsAllocated[cmd->args[0].i].items != NULL) {
				for (UINT i = 0; i < enemyGroupListsAllocated[cmd->args[0].i].count; i++) {
					manager->ForcePlayerInRegion(enemyGroupListsAllocated[cmd->args[0].i].items[i]);
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case 170: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			if (enemyGroupListsAllocated[cmd->args[0].i].items != NULL) {
				for (UINT i = 0; i < enemyGroupListsAllocated[cmd->args[0].i].count; i++) {
					manager->StopRoute_MAYBE(enemyGroupListsAllocated[cmd->args[0].i].items[i]);
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_DESPAWNENEMYGROUP:
		if (enemyGroupListsAllocated[cmd->args[0].i].items != NULL) {
			for (UINT i = 0; i < enemyGroupListsAllocated[cmd->args[0].i].count; i++) {
				CActBase * act = g_lpActMan->GetAction(enemyGroupListsAllocated[cmd->args[0].i].items[i]);
				if (act != NULL) {
					act->SetDelete(act);
					act->SetDeleteChild(act->m_lpChild);
				}
			}
			delete enemyGroupListsAllocated[cmd->args[0].i].items;
			enemyGroupListsAllocated[cmd->args[0].i].items = NULL;
			enemyGroupListsAllocated[cmd->args[0].i].count = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case 165:
		for (UINT group = 0; group < layout->enemyGroupLists_MAYBE.count; group++) {
			if (enemyGroupListsAllocated[group].items != NULL) {
				for (UINT i = 0; i < enemyGroupListsAllocated[group].count; i++) {
					CActBase * act = g_lpActMan->GetAction(enemyGroupListsAllocated[group].items[i]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete enemyGroupListsAllocated[group].items;
				enemyGroupListsAllocated[group].items = NULL;
				enemyGroupListsAllocated[group].count = 0;
			}
		}
		WriteListenerFlags(cmd);
		break;
	case 166:
		SetListEntry(cmd->args[0].i, 0, cmd->args[3].i, cmd->args[2].i, cmd->args[1].i);
		WriteListenerFlags(cmd);
		break;
	case 167:
		RemoveListEntry((eACTID)cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case 190:
		if ((UINT)cmd->args[11].i > 1) {
			return;
		}
		if (g_Language.Get() == eLANGUAGE_JA) {
			setShowText(1, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		} else {
			setShowText(1, cmd->args[7].i, cmd->args[10].i, calls[index].args[g_Language.Get()].s, 0);
		}
		showText1Active = 1;
		showText1Ended = 0;
		showText1PageCountdown = showText1PageFrames = cmd->args[9].i;
		showText1Sequencing = cmd->args[11].i;
		currentShowText1 = cmd;
		showText1Delay = cmd->args[12].i;
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWTRANSMISSION:
		if ((UINT)cmd->args[11].i > 1) {
			return;
		}
		if (g_Language.Get() == eLANGUAGE_JA) {
			setShowText(0, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		} else {
			setShowText(0, cmd->args[7].i, cmd->args[10].i, calls[index].args[g_Language.Get()].s, 0);
		}
		transmissionActive = 1;
		transmissionPageCountdown = transmissionPageFrames = cmd->args[9].i;
		currentShowTransmission = cmd;
		transmissionSequencing = cmd->args[11].i;
		transmissionDelay = cmd->args[12].i;
		if (cmd->args[13].i > 0) {
			playVoiceLine(cmd->args[13].i);
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWTEXT:
		if ((UINT)cmd->args[10].i > 1) {
			return;
		}
		if (g_Language.Get() == eLANGUAGE_JA) {
			setShowText(2, 0, cmd->args[7].i, calls[index].args[g_Language.Get()].s, 0);
		} else {
			setShowText(2, 0, cmd->args[9].i, calls[index].args[g_Language.Get()].s, 0);
		}
		showTextActive = 1;
		showTextPageCountdown = showTextPageFrames = cmd->args[8].i;
		currentShowText = cmd;
		sequencingMode = cmd->args[10].i;
		showTextSequencingDelay = cmd->args[11].i;
		WriteListenerFlags(cmd);
		break;
	case 193:
		setShowText(1, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		showText1Active = 1;
		showText1Ended = 0;
		showText1PageCountdown = showText1PageFrames = cmd->args[9].i;
		showText1Sequencing = 0;
		showText1Delay = 0;
		WriteListenerFlags(cmd);
		break;
	case 194:
		setShowText(0, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		transmissionActive = 1;
		transmissionEnded = 0;
		transmissionPageCountdown = transmissionPageFrames = cmd->args[9].i;
		transmissionSequencing = 0;
		transmissionDelay = 0;
		WriteListenerFlags(cmd);
		break;
	case 195:
		setShowText(2, 0, cmd->args[7].i, calls[index].args[g_Language.Get()].s, 0);
		showTextActive = 1;
		showTextEnded = 0;
		showTextPageCountdown = showTextPageFrames = cmd->args[8].i;
		sequencingMode = 0;
		showTextSequencingDelay = 0;
		WriteListenerFlags(cmd);
		break;
	case CMD_PLAYVOICELINE:
		playVoiceLine(cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_PLAYMUSIC:
		setMusic(cmd->args[0].i, 0);
		WriteListenerFlags(cmd);
		break;
	case CMD_PLAYGARAGEMUSIC:
		setGarageMusic((int)g_SaveData.GetGarageMusic());
		WriteListenerFlags(cmd);
		break;
	case 200:
		g_SaveData.SetUnusedBitfield(cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWOVERLAY1:
		showOverlay1(cmd->args);
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWOVERLAY2:
		showOverlay2(cmd->args);
		WriteListenerFlags(cmd);
		break;
	case 204:
		SetOverlay0Flag(cmd);
		WriteListenerFlags(cmd);
		break;
	case 205:
		ClearOverlay0Flag(cmd);
		WriteListenerFlags(cmd);
		break;
	case 206:
		ScriptFadeOn(cmd);
		WriteListenerFlags(cmd);
		break;
	case 207:
		ScriptFadeOff(cmd);
		WriteListenerFlags(cmd);
		break;
	case 208:
		setPauseOptions(cmd);
		WriteListenerFlags(cmd);
		break;
	case 209:
		new CharPreviewTexture(this, eACTID_CHARPREVIEWTEXTURE, eACTFLAG_CAMERA);
		new CharPreviewView(this, eACTID_CHARPREVIEWVIEW, eACTFLAG_CAMERA);
		WriteListenerFlags(cmd);
		break;
	case 210:
		g_SaveData.SetEventSeen(cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case 211:
		if (IsPlayerSettingOn(0, 0x200) != 0) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					if ((Random() & 0x10) != 0) {
						playProfKClip(0x33, player->charID, 0);
					} else {
						playProfKClip(0x34, player->charID, 0);
					}
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_UNLOCKCHARACTER:
		g_SaveData.UnlockCharacter((ePLAYERCHARID)cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_LOCKCHARACTER:
		g_SaveData.LockCharacter((ePLAYERCHARID)cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	}
}

// Address: 0x0005B3F0
// Runs the immediate commands from nextImmediateCmdIndex whose conditions hold. One that blocks (0x7E, 0x7F, 0xE2,
// 0xE3, 0xE8, 0xE9, 0xEA, 0xED, and 0xEF if argument 7 is set) becomes the current one, and its opcode is returned
// with the index past it. Returns -1 when the list is done.
int CMission::RunImmediateCmdsSub() {
	Cmd * calls = (Cmd *)layout->immediateCmds.offset.p;
	while (nextImmediateCmdIndex < layout->immediateCmds.count) {
		if (g_SaveData.CheckFlagConditions((DWORD *)calls[nextImmediateCmdIndex].header.conditions.offset.p,
				calls[nextImmediateCmdIndex].header.conditions.count)) {
			UINT index = nextImmediateCmdIndex;
			int opcode = calls[index].header.opcode;
			switch (opcode) {
			case 0x7E: case 0x7F: case 0xE2: case 0xE3: case 0xE8: case 0xE9: case 0xEA: case 0xED:
				currentBlockingCmd = calls + nextImmediateCmdIndex++;
				return opcode;
			case 0xEF:
				setPauseOptions(&calls[index]);
				if (calls[nextImmediateCmdIndex].args[7].i != 0) {
					currentBlockingCmd = calls + nextImmediateCmdIndex++;
					return opcode;
				}
				break;
			default:
				runNonblockingCmd(calls, index);
				break;
			}
		}
		nextImmediateCmdIndex++;
	}
	return -1;
}

// Address: 0x0005B570
// Finishes the pending loader command (0x2C to 0x39) once its file is read: writes its flags and creates its
// resource. Then runs the first count commands.
void CMission::runNonblockingCmds(Cmd * calls, UINT count) {
	if (hasPendingLoaderCmd != 0) {
		switch (calls[pendingNonblockingCmdIndex].header.opcode) {
		case 0x2C:
			if (FileCheck(eFILETYPE_CURRENT_PLAYER, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_CURRENTPLAYER, 0);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x2D:
			if (FileCheck(eFILETYPE_PLAYER, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_CHARACTER, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x2E:
			if (FileCheck(eFILETYPE_ENEMY, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_ENEMY_MAYBE, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x2F:
			if (FileCheck(eFILETYPE_STAGEOBJ, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_STAGEOBJECT, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x30:
			if (FileCheck(eFILETYPE_CAROBJ, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource((eRESTYPE)7, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x31:
			if (FileCheck(eFILETYPE_TALKEVENT, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_TALKEVENT, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x32:
			if (FileCheck(eFILETYPE_EVENT, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_EVENT, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x33:
			if (FileCheck(eFILETYPE_SPRNORM, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_DISPSPRNORM1, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x34:
			if (FileCheck(eFILETYPE_MISC, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_MISC, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x35:
			if (FileCheck(eFILETYPE_PEOPLE, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_PEOPLE, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x36:
			if (FileCheck(eFILETYPE_CHARICON, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_CHARICON, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x37:
			if (FileCheck(eFILETYPE_EFFECT, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_PARTICLEANDSOUNDFX, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x38:
			if (FileCheck(eFILETYPE_MAP, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource(eRESTYPE_MAP, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case 0x39:
			if (FileCheck(eFILETYPE_CURRENT_CHARICON_MAYBE, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags((DWORD *)calls[pendingNonblockingCmdIndex].header.writes.offset.p, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.CreateResource((eRESTYPE)0x10, 0);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		}
	}
	for (UINT i = 0; i < count; i++) {
		runNonblockingCmd(calls, i);
	}
}

// Address: 0x0005BA00
// Runs the immediate commands. A blocking one starts its state with return state 0xE. When the list is done, goes to
// state 0xF, and marks the players if the last command was 0xE3.
void CMission::RunImmediateCmds() {
	UINT index = nextImmediateCmdIndex;
	int opcode = RunImmediateCmdsSub();
	if (opcode >= 0) {
		returnSwitcherFunction = 0xE;
		setNextSwitchFuncFromCmdID(opcode);
		return;
	}
	if (index > 0 && ((Cmd *)layout->immediateCmds.offset.p)[index - 1].header.opcode == 0xE3) {
		setManyPlayerStateFieldsToOne();
	}
	nextSwitcherFunction = 0xF;
}

// Address: 0x0005BA60
// Counts down the pending wait and writes its flags when it's over, then runs the nonblocking commands
void CMission::runNonblockingCmdsWithWait() {
	Cmd * wait = pendingWaitCmd;
	if (wait != NULL) {
		if (pendingWaitFrames > 0) {
			pendingWaitFrames--;
		}
		if (pendingWaitFrames <= 0) {
			g_SaveData.WriteStateFlags((DWORD *)wait->header.writes.offset.p, wait->header.writes.count);
			pendingWaitCmd = NULL;
		}
	}
	runNonblockingCmds((Cmd *)layout->nonblockingCmds.offset.p, layout->nonblockingCmds.count);
}

// Address: 0x0005BAD0
// The default state. Leaves if global 0x19B (exit) is set. Otherwise runs the listener and nonblocking commands and
// starts the next blocking one (return state 0xF). Goes to state 0x6D when a pad is missing and the bin asks to pause
// then.
void CMission::RunCmds() {
	if (g_lpActMan->GetGlobal(eGLOBAL_EXITMISSION_MAYBE) != 0) {
		nextSwitcherFunction = 0x6B;
		return;
	}
	runListenerCmds((Cmd *)layout->listenerCmds.offset.p, layout->listenerCmds.count);
	runNonblockingCmdsWithWait();
	// For tests: JSRF_BLOCKING=N starts blocking command N as soon as the mission can, whatever its conditions. Logs
	// all of the mission's blocking commands to choose from.
	static int s_forcedBlocking = getenv("JSRF_BLOCKING") ? atoi(getenv("JSRF_BLOCKING")) : -1;
	static bool s_listed;
	if (s_forcedBlocking >= 0) {
		Cmd * calls = (Cmd *)layout->blockingCmds.offset.p;
		if (!s_listed)
			for (UINT i = 0; i < layout->blockingCmds.count; i++)
				HostLog("blocking command %u: opcode %x, args %d %d %d", i, calls[i].header.opcode, calls[i].args[0].i,
				        calls[i].args[1].i, calls[i].args[2].i);
		s_listed = true;
		UINT forced = (UINT)s_forcedBlocking;
		s_forcedBlocking = -1;
		// First load every talk event (E7) the mission names, one at a time. A talk whose file was never loaded makes
		// FileManager::checkTalkEvent read through NULL. A file only gets an entry when its read begins, so queue the
		// next one after the last has been read.
		static UINT s_talkNext;
		static bool s_talkQueued;
		bool ready = true;
		while (s_talkNext < layout->blockingCmds.count && calls[s_talkNext].header.opcode != 0xE7) s_talkNext++;
		if (s_talkNext < layout->blockingCmds.count) {
			int id = calls[s_talkNext].args[0].i;
			ready = false;
			if (!s_talkQueued) {
				s_talkQueued = !IsReadPending() && FileQueue(eFILETYPE_TALKEVENT, id);
			} else if (!IsReadPending() && FileGet(eFILETYPE_TALKEVENT, id, 0, 0) != NULL) {
				s_talkQueued = false;
				s_talkNext++;
			}
		}
		// Then wait for the mission's own due loads, or a scene (E3) starts before its event file is read (5,13). At
		// most 600 frames, in case a load never turns its conditions off.
		static int s_loadWait;
		if (ready && s_loadWait < 600) {
			bool loading = hasPendingLoaderCmd != 0 || IsReadPending();
			Cmd * nb = (Cmd *)layout->nonblockingCmds.offset.p;
			for (UINT i = 0; i < layout->nonblockingCmds.count && !loading; i++)
				loading = nb[i].header.opcode >= CMD_LOADCURRENTPLAYER && nb[i].header.opcode <= CMD_LOADCURRENTCHARICON_MAYBE &&
				          g_SaveData.CheckFlagConditions((DWORD *)nb[i].header.conditions.offset.p, nb[i].header.conditions.count);
			if (loading) {
				s_loadWait++;
				ready = false;
			}
		}
		// Don't force an ending (E6) to a mission that isn't on the disc (2,10 to 2,25 and 6,35 to 6,50). Reading it
		// fails until the game stops.
		if (ready && forced < layout->blockingCmds.count && calls[forced].header.opcode == 0xE6) {
			MissionExit * exit = &((MissionExit *)layout->missionExits.offset.p)[calls[forced].args[0].i];
			if (exit->opcode >= 251 && exit->opcode <= 253) {
					char path[64];
				// The name FileManager::readMissionBin makes, one digit each: 925 is mission 25
				UINT c = g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), m = (UINT)exit->args[0].i;
				sprintf(path, "D:\\Media\\Mission\\mssn%u%u%u%u.bin", c / 10 % 10, c % 10, m / 10 % 10, m % 10);
				if (!HostDiscFileExists(path)) {
					HostLog("blocking command %u not forced: its ending goes to %s, which the disc does not have", forced, path);
					forced = (UINT)-1;
				}
			}
		}
		if (!ready) s_forcedBlocking = (int)forced;
		else if (forced < layout->blockingCmds.count && calls[forced].header.opcode != 0xF6 && calls[forced].header.opcode != 0xF9) {
			HostLog("blocking command %u forced (JSRF_BLOCKING)", forced);
			// Clear the overlay, as CMissionWindow does when a scene opens (case 16). A race's markers would keep
			// drawing opponents the scene has freed.
			if (CMissionOverlay * overlay = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONOVERLAY))
				overlay->SetObjects(0xFFF80001, 0, 0);
			currentBlockingCmd = calls + forced;
			returnSwitcherFunction = 0xF;
			setNextSwitchFuncFromCmdID(calls[forced].header.opcode);
			return;
		}
	}
	int opcode = startBlockingCall();
	if (opcode >= 0) {
		returnSwitcherFunction = 0xF;
		setNextSwitchFuncFromCmdID(opcode);
		return;
	}
	if (getSomeController_MAYBE(&activeController) || FindPressedController(&activeController)) {
		if ((layout->missionFlags[1] & 0x38000000) && playerFieldsSet == 0) {
			if (g_lpActMan->GetAction(eACTID_PAUSESCREEN) == NULL) {
				nextSwitcherFunction = 0x6D;
			}
		}
	}
	UpdateProfKCommentary();
}

// Address: 0x0005BB90
// Runs the listener and nonblocking commands without the blocking ones. If the spawn menu opens, saves the return
// mission and spawn position and goes to state 0x6E, else to 0xF.
void CMission::RunCmdsNoBlocking() {
	runListenerCmds((Cmd *)layout->listenerCmds.offset.p, layout->listenerCmds.count);
	runNonblockingCmdsWithWait();
	if (SpawnMenuFromFlags(this, missionId)) {
		g_SaveData.SetReturnMissionNo(idDigits34);
		s_menuSpawn = g_lpActMan->GetGlobal(eGLOBAL_SPAWNPOSINDEXALSO_MAYBE);   // for MenuSpawn
		g_SaveData.SetSpawnPosIndex(s_menuSpawn);
		g_lpTagManager.updateSaveDataTagState();
		g_activeController_MAYBE = activeController;
		nextSwitcherFunction = 0x6E;
		return;
	}
	nextSwitcherFunction = 0xF;
}

// Address: 0x0005BC20
// Runs the listener and nonblocking commands during a transition (global 0x1A1). Global 0x1AE goes to state 0x6F,
// 0x19C to director function 0x38 through state 0x63. Otherwise ends in state 0x6B if global 0x19B (exit) is set, or
// 0xF.
void CMission::RunTransition() {
	runListenerCmds((Cmd *)layout->listenerCmds.offset.p, layout->listenerCmds.count);
	runNonblockingCmdsWithWait();
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1A1) != 0) {
		if (g_lpActMan->GetGlobal((eGLOBAL)0x1AE) != 0) {
			nextSwitcherFunction = 0x6F;
			return;
		}
		// Return to Title in the pause screen (Input/PauseScreenInput.cpp). Like the versus menu's
		// (WaitUncoveredPauseClosed), it ends the mission and goes to sequence step 10, PrepareTitle.
		if (g_lpActMan->GetGlobal((eGLOBAL)0x19D) != 0) {
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			g_lpActMan->SetGlobal((eGLOBAL)0x199, 10);
			nextSwitcherFunction = 0x63;
			return;
		}
		if (g_lpActMan->GetGlobal((eGLOBAL)0x19C) != 0) {
			g_lpActMan->SetGlobal((eGLOBAL)0x199, 0x38);
			nextSwitcherFunction = 0x63;
			return;
		}
		if (g_lpActMan->GetGlobal(eGLOBAL_EXITMISSION_MAYBE) != 0) {
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			nextSwitcherFunction = 0x6B;
			return;
		}
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		nextSwitcherFunction = 0xF;
	}
}

extern UINT g_activeController_MAYBE;

extern CProgress * g_lpProgress;
