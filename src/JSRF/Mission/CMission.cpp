/* The mission and its script commands, the resource manager, the mission manager and its steps, the character select
with its previews, and the mission effects (CCanThrow/2/3). */

#include <stdio.h>
#include <string.h>
#include "../Stage/CSysTagManager.hpp"
#include "CMission.hpp"
#include "../Event/EventPlayerTypes.hpp"  // CopSpawnData
#include "../Event/PlayerCameraModes.hpp"  // Route
#include "../Actor/CFireKaijin.hpp"  // RoutePoint
#include "../Actor/CSearchLight.hpp"  // PathRecord
#include "../Files/CFlagList.hpp"  // SpawnFlags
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
#include "../Stage/CTumblingStageObjects.hpp"  // StageObjectSpawn
#include "../Hud/CMessageWindowManager.hpp"  // CMessageWindowManager
#include "CMissionOverlay.hpp"  // eOVERLAY
#include "../../MUSASHI/MMatrix.hpp"
#include "../Sound/CStageSoundQueue.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
#include "../Menu/MissionStartWindow.hpp"
#include "../Menu/CMissionEndMenu.hpp"
#include "../Menu/CharacterGridMenu.hpp"  // MenuVertex
#include "CGizaModel.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Files/FileTypeReaders.hpp"
#include "../Graffiti/GraffitiSoulViews.hpp"
#include "../Hud/CSpriteChild.hpp"
#include "CProgressObject.hpp"

void __cdecl MissionCreate(UINT chapter, UINT idDigits34, BOOL loadOnly);

// Defined behind the members that use them
void __cdecl ClearGameFlags();
void __cdecl createNextMission(UINT chapter, UINT mssnDigits34, BOOL loadOnly);
inline CMission * nextMission();
inline CStageObjectManager * stageObjectManager();

#include "../../MUSASHI/CMGameGLFont.hpp"
#include "KeyNames.hpp"

#include "../Sound/CSoundSources.hpp"

// The event that plays a cut scene
#include "../Event/ActSequence.hpp"
void setGarageMusic(int id);   // custom music may replace it (Sound/CTrtADXStreamManagerXbox.cpp)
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
void  ShowWindowClearScreen(UINT ActID, UINT clearType);
void  SetFadeEndColour(DWORD packed, float fSpeed);
void  SetFadeStartColour(DWORD packed);
void __cdecl MakeWindowCounter(UINT ActID, int part, int count, int total, int unused);
int   IsFadeOver();
void  CreateUncoveredPause(CActBase * lpParent);
BOOL  IsReadPending();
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
		used += snprintf(out + used, size - used, "mission %x state %x return %x spawn %lx", (unsigned)mission->missionId, mission->nextState,
		                 mission->returnState, (unsigned long)g_lpActMan->GetGlobal(eGLOBAL_TAGSPAWNPOSINDEX));
	CPlayer * p = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (p != NULL && used < size)
		used += snprintf(out + used, size - used, "%splayer %.3f %.3f %.3f speed %.4f %.4f angles %d %d %d move %x ground %d cans %d tag %x/%d/%d rnd %08lX",
		                 used ? "; " : "", p->position.x, p->position.y, p->position.z, p->speedForwards, p->verticalSpeed, p->angles[0], p->angles[1],
		                 p->angles[2], (unsigned)p->movementState, (int)p->inWater, (int)p->cans, (unsigned)p->tagQuery.tagID, (int)p->tagQuery.atGraffitiStop,
		                 (int)p->tagMenuShown, (unsigned long)g_dwRandom);
	return used;
}
void  __cdecl SetPlayerDisc(CmdArg * args, int flag);
void  __cdecl SetScreenElement(CmdArg * args, int flag);
void  EndWindow(int kind);
void  playVoiceLine(UINT voiceLineId);
BOOL  VoiceLinePlaying();
void  playProfKClip(UINT clipID, UINT character, UINT flagsLeft);
extern ePLAYERCHARID charIds[32];

// Resource::dwResId of a player's file, beside the number of the character
enum {
	RESOURCE_IF_UNLOCKED = 0x80000000,
	RESOURCE_NEARBY      = 0xFFFFFFFF // the characters nearby
};

// Writes the flags of a command once its condition holds.
#define WriteListenerFlags(cmd) g_SaveData.WriteStateFlags((cmd)->header.writes.flags, (cmd)->header.writes.count)
BOOL __cdecl FindUnpluggedController(UINT * out);
BOOL FindPressedController(UINT * out);

// Address: 0x0004A910
// Starts a mission: stores its chapter, digits and id, and clears the per-player globals and the mission's state
// flags
CMission::CMission(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT chapter, UINT idDigits34, BOOL loadOnly)
	: CActBase(lpParent, ActID, ActFlag) {
	this->loadOnly = loadOnly;
	this->chapter = chapter & 0xFFFF;
	setupProgress = 0;
	this->idDigits34 = idDigits34 & 0xFFFF;
	missionId = (this->chapter << 16) | this->idDigits34;
	nextState = STATE_QUEUE_MISSION_BIN;
	m_dwOnscreenTimerFrames = 0;
	g_lpActMan->SetGlobal(eGLOBAL_NEXTMISSIONDIGITS34, 0xFFFFFFFF);
	UINT i;
	for (i = eGLOBAL_PLAYERSTART_BASE; i <= eGLOBAL_PLAYERSTART_MAX; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)i, 0);
	}
	for (i = eGLOBAL_ENDPOS; i <= eGLOBAL_ENDPOS_MAX; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)i, 0);
	}
	for (i = eGLOBAL_VICTORYDANCE_BASE; i <= eGLOBAL_VICTORYDANCE_MAX; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)i, 0);
	}
	for (UINT i = 0; i < 4; i++) {
		profKModeSettings[i] = 0;
		profKClipsPlayed[i] = 0;
	}
	carSets = NULL;
	carSetsTail = &carSets;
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
	showText1Sequencing = SEQUENCE_END;
	showText1Delay = 0;
	transmissionActive = 0;
	transmissionEnded = 0;
	transmissionPageFrames = 0;
	transmissionPageCountdown = 0;
	currentShowTransmission = NULL;
	transmissionSequencing = SEQUENCE_END;
	transmissionDelay = 0;
	showTextActive = 0;
	showTextEnded = 0;
	showTextPageFrames = 0;
	showTextPageCountdown = 0;
	currentShowText = NULL;
	showTextSequencing = SEQUENCE_END;
	showTextDelay = 0;
	nextImmediateCmdIndex = 0;
	pendingWaitFrames = 0;
	pendingWaitCmd = 0;
	memset(&pauseOptions, 0, sizeof(pauseOptions));
	keepStage = 0;
	for (UINT i = 0; i < 32; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CHARID_BASE + i), 0xFFFFFFFF);
	}
	lastFlagsLeft = -1;
	lastBallTeam = -1;
	ballState = 0;
	deadCount = 0;
	musicIs10 = FALSE;
	inputsSkipped = 0;
	inputSkipFrames = 0;
	g_SaveData.ClearStateFlags(0);
	activeController = 0;
}

// Address: 0x0004ABA0
// Queues the mission bin read and goes to state 1
void CMission::QueueMssnBin() {
	if (!IsReadPending() && FileQueue(eFILETYPE_MISSIONBIN, missionId)) {
		nextState = STATE_WAIT_MISSION_BIN;
	}
}

// Address: 0x0004ABD0
// Queues the mission data read and goes to state 4
void CMission::QueueMssnDat() {
	if (!IsReadPending() && FileQueue(eFILETYPE_MISSIONDAT, missionId)) {
		nextState = STATE_WAIT_MISSION_DAT;
	}
}

// Address: 0x0004AC00
// Queues the mark file, or goes on if it's loaded
void CMission::QueueMark() {
	if (FileCheck(eFILETYPE_MARKDEFAULT, bin->multipleControllers)) {
		nextState = STATE_READ_RESOURCE_LIST;
		return;
	}
	if (!IsReadPending() && FileQueue(eFILETYPE_MARKDEFAULT, bin->multipleControllers)) {
		nextState = STATE_WAIT_MARK;
	}
}

// Address: 0x0004AC50
void CMission::WaitMark() {
	if (FileCheck(eFILETYPE_MARKDEFAULT, bin->multipleControllers)) {
		nextState = STATE_READ_RESOURCE_LIST;
	}
}

// Address: 0x0004AC80
void CMission::QueueStage1() {
	if (!IsReadPending() && FileQueue(eFILETYPE_STAGE1, bin->stageId)) {
		nextState = STATE_WAIT_STAGE1;
	}
}

// Address: 0x0004ACB0
void CMission::QueueStage2() {
	if (!IsReadPending() && FileQueue(eFILETYPE_STAGE2, bin->stageId)) {
		nextState = STATE_WAIT_STAGE2;
	}
}

// Address: 0x0004ACE0
void CMission::WaitStage2() {
	if (FileCheck(eFILETYPE_STAGE2, bin->stageId)) {
		setupProgress = 2;
		nextState = STATE_WAIT_FOR_SETUP;
	}
}

// Address: 0x0004AD10
// Blocking command 0xE2, part 1: shows the menu overlay on the player's camera and pauses uncovered
void CMission::OpenWindowMenu() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			ShowWindowMenu(camera->windowID, eENDMENU_DISCCHOICE);
		}
	}
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextState = STATE_WAIT_WINDOW_MENU_CHOICE;
}

// Address: 0x0004AD70
// Blocking command 0xE2, part 2: stores the menu choice in the command's response slot, writes its flags and resumes
void CMission::WaitWindowMenuChoice() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			int choice = WindowMenuSelection(camera->windowID);
			if (choice >= 0) {
				yesNoResponses[currentBlockingCmd->args[0].i] = choice;
				nextState = returnState;
				Cmd * cmd = currentBlockingCmd;
				g_SaveData.WriteStateFlags(cmd->header.writes.flags, cmd->header.writes.count);
				g_lpActMan->setUncoveredPauseNextFrame(FALSE);
			}
		}
	}
}

// Address: 0x0004AE00
// Game over when the player is dead or lost (movement state 0x15 or 0x16), part 1: starts the music
void CMission::StartGameOverMusic() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			if (player->movementState == MOVESTATE_DEAD || player->movementState == MOVESTATE_LOSE) {
				setMusic(currentBlockingCmd->args[3].i, 20);
				nextState = STATE_WAIT_GAME_OVER_MUSIC;
			}
		}
	}
}

// Address: 0x0004AE70
void CMission::WaitGameOverMusic() {
	if (GetMusicState() == eSTREAMSTATE_PLAYS) {
		nextState = STATE_SHOW_GAME_OVER_MENU;
	}
}

// Address: 0x0004AE90
// Reads the game over menu choice: 0 retries (state 0x63), 1 leaves (0x6B)
void CMission::WaitGameOverChoice() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			int choice = WindowMenuSelection(camera->windowID);
			if (choice >= 0) {
				StopJingle();
				g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags,
					currentBlockingCmd->header.writes.count);
				switch (choice) {
				case CMissionEndMenu::ENTRY_RESTART:
					nextState = STATE_RESTART_MISSION;
					break;
				case CMissionEndMenu::ENTRY_RETURN:
					g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_PrepareTitle);
					nextState = STATE_START_QUIT_EXIT;
					break;
				}
			}
		}
	}
}

// Address: 0x0004AF30
// Victory dance, part 1: sends the player to the command's end position, if it has one, and tells it to dance
void CMission::SendToVictoryPlace() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		Cmd * cmd = currentBlockingCmd;
		int player = cmd->args[0].i;
		int index = cmd->args[1].i;
		if (index >= 0) {
			Coordinates * coord = &bin->coordinates[index];
			UINT type = coord->type;
			BOOL hasEnd = type > COORDTYPE_START && type <= COORDTYPE_STARTDEST;
			if (hasEnd) {
				D3DVECTOR * dst = &endPositions[player];
				*dst = coord->endPos;
				state->setAutoskate(dst);
				state->setWillPlayVictoryDance(TRUE);
			}
		}
		state->RequestVictoryAnimation();
	}
	nextState = STATE_WAIT_VICTORY_PLACE;
}

// Address: 0x0004AFC0
void CMission::WaitVictoryPlace() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		if ((state->state == ePLAYERINPUT_PAD || state->state == ePLAYERINPUT_REPLAYOVER) && state->cutsceneActive == 0) {
			nextState = STATE_START_VICTORY_MUSIC;
		}
	}
}

// Address: 0x0004B010
// Starts the victory music. musicIs10 records whether it's stream 10.
void CMission::StartVictoryMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[4].i == 10);
	setMusic(cmd->args[4].i, 0);
	nextState = STATE_WAIT_VICTORY_MUSIC;
}

// Address: 0x0004B050
void CMission::WaitVictoryMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == eSTREAMSTATE_PLAYS) {
		nextState = STATE_START_VICTORY_DANCE;
	}
}

// Address: 0x0004B080
void CMission::PauseForReconnect() {
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	showReconnectNMessage(g_activeController);
	nextState = STATE_END_RECONNECT_PAUSE;
}

// Address: 0x0004B0B0
void CMission::EndReconnectPause() {
	if (IsMessageBoxAbsent()) {
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextState = STATE_WAIT_TALK_EVENT;
	}
}

// Address: 0x0004B0E0
// Shows the command's text in the current language (text slot 1)
void CMission::ShowTextWindow1() {
	Cmd * cmd = currentBlockingCmd;
	ShowTextMessage(eMESSAGEWINDOW_BOARD, cmd->args[7].i, cmd->args[8].i, cmd->args[g_Language.Get()].s, 0);
	showText1PageCountdown = showText1PageFrames = 60;
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextState = STATE_WAIT_TEXT_WINDOW1;
}

// Address: 0x0004B140
void CMission::WaitTextWindow1() {
	switch (GetWindowState(eMESSAGEWINDOW_BOARD)) {
	case eWINDOWSTATE_WAITSLAST:
		if (showText1PageFrames > 0) {
			showText1PageFrames--;
			return;
		}
	case eWINDOWSTATE_NONE:
		nextState = STATE_START_YES_NO_CHOICE1;
		break;
	case eWINDOWSTATE_WAITS:
		if (showText1PageCountdown > 0) {
			showText1PageCountdown--;
			return;
		}
		TurnPage(eMESSAGEWINDOW_BOARD);
		showText1PageCountdown = showText1PageFrames;
		break;
	}
}

// Address: 0x0004B1B0
void CMission::StartYesNoChoice1() {
	choiceMade = 0;
	yesNoResponses[0] = -1;
	MakeChoiceBox(&choiceMade, &yesNoResponses[0]);
	nextState = STATE_FINISH_YES_NO_CHOICE1;
}

// Address: 0x0004B1E0
void CMission::FinishYesNoChoice1() {
	if (choiceMade != 0) {
		TurnPage(eMESSAGEWINDOW_BOARD);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextState = returnState;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags(cmd->header.writes.flags, cmd->header.writes.count);
	}
}

// Address: 0x0004B230
void CMission::ShowTextWindow0() {
	Cmd * cmd = currentBlockingCmd;
	yesNoResponses[0] = -1;
	ShowTextMessage(eMESSAGEWINDOW_BALLOON, cmd->args[7].i, cmd->args[8].i, cmd->args[g_Language.Get()].s, 0);
	transmissionPageCountdown = transmissionPageFrames = 60;
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextState = STATE_WAIT_TEXT_WINDOW0;
}

// Address: 0x0004B290
void CMission::WaitTextWindow0() {
	switch (GetWindowState(eMESSAGEWINDOW_BALLOON)) {
	case eWINDOWSTATE_WAITSLAST:
		if (transmissionPageFrames > 0) {
			transmissionPageFrames--;
			return;
		}
	case eWINDOWSTATE_NONE:
		nextState = STATE_START_YES_NO_CHOICE0;
		break;
	case eWINDOWSTATE_WAITS:
		if (transmissionPageCountdown > 0) {
			transmissionPageCountdown--;
			return;
		}
		TurnPage(eMESSAGEWINDOW_BALLOON);
		transmissionPageCountdown = transmissionPageFrames;
		break;
	}
}

// Address: 0x0004B300
void CMission::StartYesNoChoice0() {
	choiceMade = 0;
	yesNoResponses[0] = -1;
	MakeChoiceBox(&choiceMade, &yesNoResponses[0]);
	nextState = STATE_FINISH_YES_NO_CHOICE0;
}

// Address: 0x0004B330
void CMission::FinishYesNoChoice0() {
	if (choiceMade != 0) {
		TurnPage(eMESSAGEWINDOW_BALLOON);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextState = returnState;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags(cmd->header.writes.flags, cmd->header.writes.count);
	}
}

// Address: 0x0004B380
void CMission::ShowTextWindow2() {
	Cmd * cmd = currentBlockingCmd;
	yesNoResponses[0] = -1;
	ShowTextMessage(eMESSAGEWINDOW_CENTRE, 0, cmd->args[7].i, cmd->args[g_Language.Get()].s, 0);
	showTextPageCountdown = showTextPageFrames = 60;
	g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	nextState = STATE_WAIT_TEXT_WINDOW2;
}

// Address: 0x0004B3E0
void CMission::WaitTextWindow2() {
	switch (GetWindowState(eMESSAGEWINDOW_CENTRE)) {
	case eWINDOWSTATE_WAITSLAST:
		if (showTextPageFrames > 0) {
			showTextPageFrames--;
			return;
		}
	case eWINDOWSTATE_NONE:
		nextState = STATE_START_YES_NO_CHOICE2;
		break;
	case eWINDOWSTATE_WAITS:
		if (showTextPageCountdown > 0) {
			showTextPageCountdown--;
			return;
		}
		TurnPage(eMESSAGEWINDOW_CENTRE);
		showTextPageCountdown = showTextPageFrames;
		break;
	}
}

// Address: 0x0004B450
void CMission::StartYesNoChoice2() {
	choiceMade = 0;
	yesNoResponses[0] = -1;
	MakeChoiceBox(&choiceMade, &yesNoResponses[0]);
	nextState = STATE_FINISH_YES_NO_CHOICE2;
}

// Address: 0x0004B480
void CMission::FinishYesNoChoice2() {
	if (choiceMade != 0) {
		TurnPage(eMESSAGEWINDOW_CENTRE);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		nextState = returnState;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags(cmd->header.writes.flags, cmd->header.writes.count);
	}
}

// Address: 0x0004B4D0
void CMission::EndEffectsStep1() {
	nextState = STATE_END_EFFECTS_STEP2;
}

// Address: 0x0004B4E0
void CMission::EndEffectsStep2() {
	nextState = STATE_END_EFFECTS;
}

// Address: 0x0004B4F0
void CMission::EndEffects() {
	EndAllEffects();
	nextState = STATE_EFFECTS_ENDED;
}

// Address: 0x0004B510
void CMission::StartRaceResultsDelay() {
	frameCountdown = 180;
	nextState = STATE_WAIT_RACE_RESULTS_DELAY;
}

// Address: 0x0004B530
void CMission::WaitRaceResultsDelay() {
	if (--frameCountdown == 0) {
		nextState = STATE_START_RACE_RESULTS_MUSIC;
	}
}

// Address: 0x0004B540
void CMission::StartRaceResultsMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 20);
	nextState = STATE_WAIT_RACE_RESULTS_MUSIC;
}

// Address: 0x0004B580
void CMission::WaitRaceResultsMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == eSTREAMSTATE_PLAYS) {
		nextState = STATE_SHOW_RACE_RESULTS;
	}
}

// Address: 0x0004B5B0
// Creates the cop spawn view for the command's cop spawn camera (0x40 bytes each in the bin)
void CMission::MakeCopSpawnView() {
	copSpawnViewActID = createCopSpawnView(this,
		&bin->copSpawnCameras[currentBlockingCmd->args[0].i]);
	nextState = STATE_WAIT_COP_SPAWN_VIEW;
}

// Address: 0x0004B5F0
void CMission::FadeToBlack() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	nextState = STATE_LEAVE_AFTER_FADE;
}

// Address: 0x0004B610
void CMission::WaitMissionStartWindow() {
	if (IsMissionStartWindowClosed()) {
		nextState = returnState;
		Cmd * cmd = currentBlockingCmd;
		g_SaveData.WriteStateFlags(cmd->header.writes.flags, cmd->header.writes.count);
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
	}
}

// Address: 0x0004B650
void CMission::ShowRoboyMenu() {
	g_SaveData.SetReturnMissionNo(0);
	g_SaveData.SetSpawnPosIndex(0);
	g_lpTagManager.updateSaveDataTagState();
	CmdArg overlay;
	overlay.i = eOVERLAY_ROBOYMENU;
	ScriptShowOverlay(&overlay);
	nextState = STATE_LEAVE_BY_ROBOY_EXIT;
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
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_PLAYERINPUT_MIN + i));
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
					scores[teamCount] = j;   // the index, not the team: right only if the teams come in the order 0, 1, 2, 3
					teamCount++;
				}
			}
		}
	}
	for (i = 0; i < 4; i++) {
		scores[i] = 0;
	}
	for (i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_PLAYERINPUT_MIN + i));
		if (state) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player && player->movementState != MOVESTATE_DEAD) {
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
			for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != MOVESTATE_DEAD) {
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
			for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != MOVESTATE_DEAD) {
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
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state && state->state == ePLAYERINPUT_PAD) {
			if (g_lpActMan->GetAction(state->childActID)) {
				UINT index = state->controllerIndex;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
				PlayerStart * member = &perPlayer[index];
				*member = child->perPlayer[index];
				Route * path = &bin->playerPaths[currentBlockingCmd->args[2].i];
				member->state = ePLAYERINPUT_ROUTE;
				member->inputRecord = NULL;
				member->path = path;
				child->perPlayer[index] = *member;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + index), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_VICTORYDANCE_BASE + index), 1);
			}
		}
	}
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera) {
				ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_FLAGCOUNTS);
				break;
			}
		}
	}
	frameCountdown = 180;
	nextState = STATE_WAIT_FLAG_RESULTS_DELAY;
}

// Address: 0x0004B9D0
void CMission::WaitFlagResultsDelay() {
	if (--frameCountdown == 0) {
		nextState = STATE_START_FLAG_RESULTS_MUSIC;
	}
}

// Address: 0x0004B9E0
void CMission::StartFlagResultsMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 20);
	nextState = STATE_WAIT_FLAG_RESULTS_MUSIC;
}

// Address: 0x0004BA20
void CMission::WaitFlagResultsMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == eSTREAMSTATE_PLAYS) {
		nextState = STATE_SHOW_FLAG_RESULTS;
	}
}

// Address: 0x0004BA50
void CMission::WaitBallResultsDelay() {
	if (--frameCountdown == 0) {
		nextState = STATE_START_BALL_RESULTS_MUSIC;
	}
}

// Address: 0x0004BA60
void CMission::StartBallResultsMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 20);
	nextState = STATE_WAIT_BALL_RESULTS_MUSIC;
}

// Address: 0x0004BAA0
void CMission::WaitBallResultsMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == eSTREAMSTATE_PLAYS) {
		nextState = STATE_SHOW_BALL_RESULTS;
	}
}

// Address: 0x0004BAD0
void CMission::StartBackTagResultsMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[2].i == 10);
	setMusic(cmd->args[2].i, 20);
	nextState = STATE_WAIT_BACK_TAG_RESULTS_MUSIC;
}

// Address: 0x0004BB10
void CMission::WaitBackTagResultsMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == eSTREAMSTATE_PLAYS) {
		nextState = STATE_SHOW_BACK_TAG_RESULTS;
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
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_PLAYERINPUT_MIN + i));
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
					scores[teamCount] = j;   // as in RankByFlags: the index, not the team
					teamCount++;
				}
			}
		}
	}
	for (i = 0; i < 4; i++) {
		scores[i] = 0;
	}
	for (i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_PLAYERINPUT_MIN + i));
		if (state) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player && player->movementState != MOVESTATE_DEAD) {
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
			for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != MOVESTATE_DEAD) {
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
			for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
				if (state) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
					if (player && player->movementState != MOVESTATE_DEAD) {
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
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state && state->state == ePLAYERINPUT_PAD) {
			if (g_lpActMan->GetAction(state->childActID)) {
				UINT index = state->controllerIndex;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
				PlayerStart * member = &perPlayer[index];
				*member = child->perPlayer[index];
				Route * path = &bin->playerPaths[currentBlockingCmd->args[2].i];
				member->state = ePLAYERINPUT_ROUTE;
				member->inputRecord = NULL;
				member->path = path;
				child->perPlayer[index] = *member;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + index), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_VICTORYDANCE_BASE + index), 1);
			}
		}
	}
	if (m_dwOnscreenTimerFrames == 0) {
		for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
			if (state) {
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera) {
					ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_TAGCOUNTS);
					break;
				}
			}
		}
	}
	frameCountdown = 180;
	nextState = STATE_WAIT_TAG_RESULTS_DELAY;
}

// Address: 0x0004BE80
void CMission::WaitTagResultsDelay() {
	if (--frameCountdown == 0) {
		nextState = STATE_START_TAG_RESULTS_MUSIC;
	}
}

// Address: 0x0004BE90
void CMission::StartTagResultsMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[3].i == 10);
	setMusic(cmd->args[3].i, 20);
	nextState = STATE_WAIT_TAG_RESULTS_MUSIC;
}

// Address: 0x0004BED0
void CMission::WaitTagResultsMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == eSTREAMSTATE_PLAYS) {
		nextState = STATE_SHOW_TAG_RESULTS;
	}
}

// Address: 0x0004BF00
void CMission::StartTestRunMusic() {
	Cmd * cmd = currentBlockingCmd;
	musicIs10 = (cmd->args[2].i == 10);
	setMusic(cmd->args[2].i, 20);
	nextState = STATE_WAIT_TEST_RUN_MUSIC;
}

// Address: 0x0004BF40
void CMission::WaitTestRunMusic() {
	int playing;
	if (musicIs10) {
		playing = GetJingleState();
	} else {
		playing = GetMusicState();
	}
	if (playing == eSTREAMSTATE_PLAYS) {
		nextState = STATE_SHOW_TEST_RUN_CLEAR;
	}
}

// Address: 0x0004BF70
// End of a test run: copies player 0's block into victoryStarts with state 0xA and the command's end position,
// publishes it as global 0x6D and hands the onscreen timer to player 0
void CMission::ShowTestRunClear() {
	int coordIndex = currentBlockingCmd->args[0].i;
	CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
	victoryStarts[0] = child->perPlayer[0];
	if (coordIndex >= 0) {
		Coordinates * coord = &bin->coordinates[coordIndex];
		PlayerStart * member = &victoryStarts[0];
		member->state = ePLAYERINPUT_VICTORY;
		vCopy(&member->startPosition, &coord->startPos);
		vCopy(member->startAngles, coord->startAngles);
	}
	g_lpActMan->SetGlobalPointer(eGLOBAL_PLAYERSTART_BASE, victoryStarts);
	g_lpActMan->SetGlobal(eGLOBAL_ENDPOS, 0);
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->finishTime = m_dwOnscreenTimerFrames;
		}
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			ShowWindowClearScreen(camera->windowID, currentBlockingCmd->args[1].i);
		}
	}
	EndAllEffects();
	nextState = STATE_END_TEST_RUN;
}

// Address: 0x0004C070
void CMission::WaitPlayerFree() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		if ((state->state == ePLAYERINPUT_PAD || state->state == ePLAYERINPUT_REPLAYOVER) && state->cutsceneActive == 0) {
			nextState = returnState;
		}
	}
}

// Address: 0x0004C0C0
void CMission::EndFinalChapterExit() {
	if (IsFadeOver() && this != NULL) {
		SetDelete(this);
		SetDeleteChild(m_lpChild);
	}
}

// Address: 0x0004C0F0
void CMission::OpenUncoveredPause() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	CreateUncoveredPause(this);
	nextState = STATE_WAIT_UNCOVERED_PAUSE_CLOSED;
}

// Address: 0x0004C120
void CMission::WaitUncoveredPauseClosed() {
	if (g_lpActMan->GetGlobal(eGLOBAL_PAUSEMENUCLOSED) != 0) {
		if (g_lpActMan->GetGlobal(eGLOBAL_RETURNTOVERSUSMENU) != 0) {
			g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_PrepareVsMenu);
			nextState = STATE_START_QUIT_EXIT;
		} else if (g_lpActMan->GetGlobal(eGLOBAL_RETURNTOTITLE) != 0) {
			g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_PrepareTitle);
			nextState = STATE_START_QUIT_EXIT;
		} else {
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			nextState = STATE_RESTART_MISSION;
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
	g_stageRegions.SetVisuals(NULL);
	CMissionObjectManager * child = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
	if (child != NULL) {
		child->FreeSingletons();
	}
	EndAllEffects();
	ClearSoundSources();
	if (g_lpActMan->GetGlobal(eGLOBAL_MISSIONMODE) == eMISSIONMODE_GAME) {
		CMission * next = nextMission();
		if (next != NULL) {
			if (next->stageId != stageId) {
				g_ResourceManager.FreeResource(eFILETYPE_STAGE1, stageId);
			}
			if (next->missionId != missionId) {
				g_ResourceManager.FreeResource(eFILETYPE_MISSIONBIN, missionId);
				g_ResourceManager.FreeResource(eFILETYPE_MISSIONDAT, missionId);
			}
			if (next->setupProgress == 1) {
				next->nextState = STATE_QUEUE_MISSION_DAT;
			}
		} else {
			if (keepStage == 0) {
				g_ResourceManager.FreeResource(eFILETYPE_STAGE1, stageId);
			}
			g_ResourceManager.FreeResource(eFILETYPE_MISSIONBIN, missionId);
			g_ResourceManager.FreeResource(eFILETYPE_MISSIONDAT, missionId);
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
		bin = (MissionBin *)FileGet(eFILETYPE_MISSIONBIN, missionId, 0, 0);
		HostMissionFile(this, bin, missionId);
		NetDoorsMission(bin, missionId);
		stageId = bin->stageId;
		stageFile = FileGet(eFILETYPE_STAGE1, bin->stageId, 0, 0);
		NetDoorsStage((StageBin *)stageFile, missionId);
		resources = new Resource[bin->resourceCount + 9];
		resourceCnt = 0;
		for (UINT i = 0; i < bin->resourceCount; i++) {
			Resource * res = &bin->resources[i];
			if (g_SaveData.CheckFlagConditions(res->conditions.flags, bin->resources[i].conditions.count)) {
				res = &bin->resources[i];
				BOOL unlocked = TRUE;
				if (res->resType == eFILETYPE_PLAYER && (res->dwResId & RESOURCE_IF_UNLOCKED) != 0 && res->dwResId != RESOURCE_NEARBY) {
					unlocked = g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)(res->dwResId & 0xFF));
				}
				if (unlocked) {
					if (bin->resources[i].resType == eFILETYPE_PLAYER && bin->resources[i].dwResId == RESOURCE_NEARBY) {
						ePLAYERCHARID chars[9];
						UINT n = CollectNearbyCharacters(chars);
						for (UINT k = 0; k < n; k++) {
							resources[resourceCnt].resType = eFILETYPE_PLAYER;
							resources[resourceCnt].dwResId = chars[k];
							resourceCnt++;
						}
					} else {
						resources[resourceCnt].resType = bin->resources[i].resType;
						resources[resourceCnt].dwResId = bin->resources[i].dwResId & 0xFFFF;
						resourceCnt++;
					}
					Resource * done = &bin->resources[i];
					g_SaveData.WriteStateFlags(done->writes.flags, done->writes.count);
				}
			}
		}
		setupProgress = 2;
	}
	if (setupProgress == 2) {
		setupProgress = 3;
		nextState = STATE_RUN_IMMEDIATE_CMDS;
		SetGameFlags();
		SetOverlayObjectFlags(~bin->missionFlags[1], 0);
		SetOverlayObjectFlags(bin->missionFlags[1], 1);
		if (bin->portalCount > 0) {
			portalsAllocated = new Portal * __ptr32[bin->portalCount];
			memset(portalsAllocated, 0, bin->portalCount * sizeof(*portalsAllocated));
			for (UINT i = 0; i < bin->portalCount; i++) {
				portalsAllocated[i] = g_PortalManager.AddPortal(&bin->portals[i],
					&bin->portals[i].position);
			}
		}
		if (bin->planeRegionCount > 0) {
			planeRegionsAllocated = new PlaneRegion * __ptr32[bin->planeRegionCount];
			memset(planeRegionsAllocated, 0, bin->planeRegionCount * sizeof(*planeRegionsAllocated));
		}
		if (bin->boxRegionListCount > 0) {
			boxRegionListsAllocated = new BoxArea * __ptr32[bin->boxRegionListCount];
			memset(boxRegionListsAllocated, 0, bin->boxRegionListCount * sizeof(*boxRegionListsAllocated));
		}
		if (bin->exitNameRegionCount > 0) {
			exitNameRegionsAllocated = new void * __ptr32[bin->exitNameRegionCount];
			memset(exitNameRegionsAllocated, 0, bin->exitNameRegionCount * sizeof(*exitNameRegionsAllocated));
		}
		if (bin->racePathListCount > 0) {
			racePathListsAllocated = new RacePath * __ptr32[bin->racePathListCount];
			memset(racePathListsAllocated, 0, bin->racePathListCount * sizeof(*racePathListsAllocated));
		}
		if (bin->cameraRegionCount > 0) {
			cameraRegionsAllocated = new CameraRegion * __ptr32[bin->cameraRegionCount];
			memset(cameraRegionsAllocated, 0, bin->cameraRegionCount * sizeof(*cameraRegionsAllocated));
		}
		if (bin->deathWarpCount > 0) {
			deathWarpsAllocated = new DeathWarp * __ptr32[bin->deathWarpCount];
			memset(deathWarpsAllocated, 0, bin->deathWarpCount * sizeof(*deathWarpsAllocated));
		}
		if (bin->teleporterCount > 0) {
			teleportersAllocated = new Teleporter * __ptr32[bin->teleporterCount];
			memset(teleportersAllocated, 0, bin->teleporterCount * sizeof(*teleportersAllocated));
		}
		if (bin->challengeRegionListCount != 0) {
			challengeRegionListsAllocated = new ChallengeRegion * __ptr32[bin->challengeRegionListCount];
			memset(challengeRegionListsAllocated, 0, bin->challengeRegionListCount * sizeof(*challengeRegionListsAllocated));
		}
		if (bin->enemyGroupListCount != 0) {
			enemyGroupListsAllocated = new ActIdList[bin->enemyGroupListCount];
			memset(enemyGroupListsAllocated, 0, bin->enemyGroupListCount * sizeof(ActIdList));
		}
		if (bin->objectListCount != 0) {
			objectListsAllocated = new ActIdList[bin->objectListCount];
			memset(objectListsAllocated, 0, bin->objectListCount * sizeof(ActIdList));
		}
		if (bin->stationaryCarsListCount != 0) {
			stationaryCarsListsAllocated = new ActIdList[bin->stationaryCarsListCount];
			memset(stationaryCarsListsAllocated, 0, bin->stationaryCarsListCount * sizeof(ActIdList));
		}
		if (bin->pickupListCount != 0) {
			pickupListsAllocated = new DWORD[bin->pickupListCount];
			memset(pickupListsAllocated, 0, bin->pickupListCount * sizeof(DWORD));
		}
		if (bin->graffitiSoulCount != 0) {
			graffitiSoulsAllocated = new DWORD[bin->graffitiSoulCount];
			memset(graffitiSoulsAllocated, 0, bin->graffitiSoulCount * sizeof(DWORD));
		}
		if (bin->tagListCount != 0) {
			tagListActIDs = new eACTID[bin->tagListCount];
			memset(tagListActIDs, 0, bin->tagListCount * sizeof(eACTID));
		}
		if (bin->talkCharacterCount != 0) {
			talkCharactersAllocated = new eACTID[bin->talkCharacterCount];
			memset(talkCharactersAllocated, 0, bin->talkCharacterCount * sizeof(eACTID));
		}
		if (bin->pedestrianListCount != 0) {
			pedestrianListsAllocated = new DWORD[bin->pedestrianListCount];
			memset(pedestrianListsAllocated, 0, bin->pedestrianListCount * sizeof(DWORD));
		}
		if (bin->mysteryTapeCount != 0) {
			mysteryTapesAllocated = new DWORD[bin->mysteryTapeCount];
			memset(mysteryTapesAllocated, 0, bin->mysteryTapeCount * sizeof(DWORD));
		}
		g_lpActMan->SetGlobal(eGLOBAL_PICKUPRESPAWNSECONDS, bin->pickupRespawnSeconds);
		g_lpActMan->SetGlobal(eGLOBAL_RESTARTMISSION, 0);
		((StageBin *)stageFile)->SetLightHandles();
		g_CarriedBall.Reset();
		new CStageObjectManager(this, eACTID_STAGEOBJECTMANAGER, eACTFLAG_NONE, -1);
		UINT * dst = profKModeSettings;
		dst[0] = g_profKModeSettings[bin->professorKMode][0];
		dst[1] = g_profKModeSettings[bin->professorKMode][1];
		dst[2] = g_profKModeSettings[bin->professorKMode][2];
		dst[3] = g_profKModeSettings[bin->professorKMode][3];
		winningTeamCount = 0;
		CreateStage();
		SetFadeEndColour(0, (1.0f / 60.0f));
		g_lpActMan->SetGlobal(eGLOBAL_NOLOADINGSCREEN, 0);
	}
	return setupProgress;
}

// Address: 0x00051FC0
// Runs the current state, then draws the texts
void CMission::Exec0Default() {
	inputsSkipped = 0;
	if (inputSkipFrames > 0) {
		SkipPlayerInputs();
		inputSkipFrames--;
	}
	if (nextState < STATE_NUM) {
		StateMethod method = fMissionDefaultMethods[nextState];
		if (method != NULL) {
			(this->*method)();
		}
		UpdateScriptTexts();
	}
}

// Address: 0x00052010
// Runs the current state without drawing the texts
void CMission::Exec0Event() {
	inputsSkipped = 0;
	if (inputSkipFrames > 0) {
		SkipPlayerInputs();
		inputSkipFrames--;
	}
	if (nextState < STATE_NUM) {
		StateMethod method = fMissionEventMethods[nextState];
		if (method != NULL) {
			(this->*method)();
		}
	}
}

// Address: 0x00052050
void CMission::Exec0CoveredPause() {
	inputsSkipped = 0;
	if (inputSkipFrames > 0) {
		SkipPlayerInputs();
		inputSkipFrames--;
	}
	if (nextState < STATE_NUM) {
		StateMethod method = fMissionCoveredPauseMethods[nextState];
		if (method != NULL) {
			(this->*method)();
		}
	}
}

// Address: 0x00052090
void CMission::Exec0UncoveredPause() {
	inputsSkipped = 0;
	if (inputSkipFrames > 0) {
		SkipPlayerInputs();
		inputSkipFrames--;
	}
	if (nextState < STATE_NUM) {
		StateMethod method = fMissionUncoveredPauseMethods[nextState];
		if (method != NULL) {
			(this->*method)();
		}
	}
}

// Address: 0x000520D0
// State 1: once the mission bin is loaded, registers it and goes to state 3, or 2 if loadOnly is set
void CMission::WaitMssnBin() {
	if (FileCheck(eFILETYPE_MISSIONBIN, missionId)) {
		g_ResourceManager.RegisterResource(eFILETYPE_MISSIONBIN, missionId);
		bin = (MissionBin *)FileGet(eFILETYPE_MISSIONBIN, missionId, 0, 0);
		HostMissionFile(this, bin, missionId);
		NetDoorsMission(bin, missionId);
		stageId = bin->stageId;
		setupProgress = 1;
		nextState = (loadOnly != 0) ? STATE_WAIT_FOR_LAST_MISSION : STATE_QUEUE_MISSION_DAT;
	}
}

// Address: 0x00052150
// State 4: registers the mission data once it's loaded
void CMission::WaitMssnDat() {
	if (FileCheck(eFILETYPE_MISSIONDAT, missionId)) {
		g_ResourceManager.RegisterResource(eFILETYPE_MISSIONDAT, missionId);
		nextState = STATE_QUEUE_MARK;
	}
}

// Address: 0x000521B0
// State 7: lists the bin's resources, as setupFromBin does, for the resource manager
void CMission::ReadResourceList() {
	resources = new Resource[bin->resourceCount + 9];
	resourceCnt = 0;
	for (UINT i = 0; i < bin->resourceCount; i++) {
		Resource * res = &bin->resources[i];
		if (g_SaveData.CheckFlagConditions(res->conditions.flags, bin->resources[i].conditions.count)) {
			res = &bin->resources[i];
			BOOL unlocked = TRUE;
			if (res->resType == eFILETYPE_PLAYER && (res->dwResId & RESOURCE_IF_UNLOCKED) != 0 && res->dwResId != RESOURCE_NEARBY) {
				unlocked = g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)(res->dwResId & 0xFF));
			}
			if (unlocked) {
				if (bin->resources[i].resType == eFILETYPE_PLAYER && bin->resources[i].dwResId == RESOURCE_NEARBY) {
					ePLAYERCHARID chars[9];
					UINT n = CollectNearbyCharacters(chars);
					for (UINT k = 0; k < n; k++) {
						resources[resourceCnt].resType = eFILETYPE_PLAYER;
						resources[resourceCnt].dwResId = chars[k];
						resourceCnt++;
					}
				} else {
					resources[resourceCnt].resType = bin->resources[i].resType;
					resources[resourceCnt].dwResId = bin->resources[i].dwResId & 0xFFFF;
					resourceCnt++;
				}
				Resource * done = &bin->resources[i];
				g_SaveData.WriteStateFlags(done->writes.flags, done->writes.count);
			}
		}
	}
	g_ResourceManager.FreeUnusedResources(resources, resourceCnt);
	resourcePendingIndex = 0;
	resourceLoading = 0;
	nextState = STATE_LOAD_RESOURCES;
}

// Address: 0x00052350
// State 8: loads the listed resources one at a time, skipping the ones already loaded. resourceLoading is set while
// one loads.
void CMission::LoadResources() {
	if (resourceLoading != 0) {
		if (FileCheck(resources[resourcePendingIndex].resType, resources[resourcePendingIndex].dwResId)) {
			DWORD id = resources[resourcePendingIndex].dwResId;
			eFILETYPE type = resources[resourcePendingIndex].resType;
			g_ResourceManager.RegisterResource(type, id);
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
		if (!FileQueue(resources[resourcePendingIndex].resType, resources[resourcePendingIndex].dwResId)) {
			return;
		}
		resourceLoading = 1;
		return;
	}
	nextState = STATE_QUEUE_STAGE1;
}

// Address: 0x00052460
// State 10: registers the stage file once it's loaded
void CMission::WaitStage1() {
	if (FileCheck(eFILETYPE_STAGE1, bin->stageId)) {
		g_ResourceManager.RegisterResource(eFILETYPE_STAGE1, bin->stageId);
		stageFile = FileGet(eFILETYPE_STAGE1, bin->stageId, 0, 0);
		NetDoorsStage((StageBin *)stageFile, missionId);
		nextState = STATE_QUEUE_STAGE2;
	}
}

// Address: 0x000524E0
// Plays the command's event (id 0x1DDB) and waits for it in state 0x13
void CMission::StartEvent() {
	new Event(this, eACTID_EVENT, eACTFLAG_AFTERSORTED1, currentBlockingCmd->args[0].i);
	SkipPlayerInputs();
	nextState = STATE_END_EVENT;
}

// Address: 0x00052560
// The event is over: writes the command's flags, frees the event file and returns to the saved state
void CMission::EndEvent() {
	g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags, currentBlockingCmd->header.writes.count);
	g_ResourceManager.FreeResource(eFILETYPE_EVENT, currentBlockingCmd->args[0].i);
	SkipPlayerInputs();
	nextState = returnState;
}

// Address: 0x000525B0
// Game over screen: hands the timer to the player, shows the overlay and drops the mission's actions (state 0x17)
void CMission::ShowGameOverMenu() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->finishTime = m_dwOnscreenTimerFrames;
		}
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			ShowWindowMenu(camera->windowID, currentBlockingCmd->args[1].i);
		}
	}
	FreeBinData();
	EndAllEffects();
	DeleteOtherPlayers();
	nextState = STATE_WAIT_GAME_OVER_CHOICE;
}

// Address: 0x00052640
// Victory dance, last step: gives the player the destination in argument 1 and the onscreen timer, and shows the
// overlay
void CMission::StartVictoryDance() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		int coordIndex = currentBlockingCmd->args[1].i;
		int slot = currentBlockingCmd->args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &victoryStarts[slot];
		*member = child->perPlayer[slot];
		if (coordIndex >= 0) {
			Coordinates * coord = &bin->coordinates[coordIndex];
			member->state = ePLAYERINPUT_VICTORY;
			vCopy(&member->startPosition, &coord->startPos);
			vCopy(member->startAngles, coord->startAngles);
		}
		g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player != NULL) {
			player->finishTime = m_dwOnscreenTimerFrames;
		}
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			ShowWindowClearScreen(camera->windowID, currentBlockingCmd->args[2].i);
		}
	}
	EndAllEffects();
	DeleteOtherPlayers();
	nextState = STATE_END_VICTORY_DANCE;
}

// Address: 0x00052780
// Talk event, step 1: resets globals 0x193-0x197, turns the first player and the talk character to each other and
// starts the event (id 0x1DDE). Waits in state 0x1F.
void CMission::StartTalkEvent() {
	ClearGameFlags();
	SetOverlayObjectFlags(0xFFFFFFFF, 0);
	g_lpActMan->SetGlobal(eGLOBAL_TALKPARTMODEL0, 0xFFFFFFFF);
	g_lpActMan->SetGlobal(eGLOBAL_TALKPARTMODEL1, 0xFFFFFFFF);
	g_lpActMan->SetGlobal(eGLOBAL_TALKPARTMODEL2, 0xFFFFFFFF);
	g_lpActMan->SetGlobal(eGLOBAL_TALKCUE, 0xFFFFFFFF);
	g_lpActMan->SetGlobal(eGLOBAL_HIDETALKINGPLAYER, 0);
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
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
		LoadMatrix(&bin->talkCharacters[currentBlockingCmd->args[1].i].matrix);
		TransformVertex(&translation, NULL);
		PopMatrix();
		state->TurnTowards(&translation, ePLAYERINPUT_TALK, 0);
	}
	new CTalkEvent(this, eACTID_TALKEVENT, eACTFLAG_SORTED1, currentBlockingCmd->args[0].i,
		bin->talkCharacters[currentBlockingCmd->args[1].i].event,
		&bin->talkCharacters[currentBlockingCmd->args[1].i].matrix,
		yesNoResponses);
	OpenBars(0);
	SkipPlayerInputs();
	inputSkipFrames = 2;
	nextState = STATE_WAIT_TALK_EVENT;
}

// Address: 0x00052950
// Talk event, step 2: goes to state 0x20 if a player's pad is gone, or ends the talk once the event is gone
void CMission::WaitTalkEvent() {
	UINT controller;
	if (FindUnpluggedController(&controller) && inputsSkipped == 0) {
		g_activeController = controller;
		nextState = STATE_PAUSE_FOR_RECONNECT;
		return;
	}
	if (g_lpActMan->GetAction(eACTID_TALKEVENT) == NULL) {
		g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags, currentBlockingCmd->header.writes.count);
		nextState = returnState;
		TalkCharLive * talk = (TalkCharLive *)g_lpActMan->GetAction(
			talkCharactersAllocated[currentBlockingCmd->args[1].i]);
		if (talk != NULL) {
			talk->StopTalk();
		}
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
		if (state != NULL) {
			state->ResetState();
		}
		SetGameFlags();
		SetOverlayObjectFlags(~bin->missionFlags[1], 0);
		SetOverlayObjectFlags(bin->missionFlags[1], 1);
		SkipPlayerInputs();
		inputSkipFrames = 1;
		CloseBars(0);
	}
}

// Address: 0x00052A50
// Results, step 1: players whose team is in play get the destination in argument 0 and the win overlay. The others go
// to state 0xC and their overlay is answered.
void CMission::ShowRaceResults() {
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == ePLAYERINPUT_DEAD) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && WindowMenuSelection(camera->windowID) >= 0) {
				ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
			}
		} else {
			if (IsWinningTeam((UINT)player->team)) {
				int coordIndex = currentBlockingCmd->args[0].i;
				int slot = state->controllerIndex;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
				PlayerStart * member = &victoryStarts[slot];
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &bin->coordinates[coordIndex];
					member->state = ePLAYERINPUT_VICTORY;
					vCopy(&member->startPosition, &coord->startPos);
					vCopy(member->startAngles, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_YOUWINANDRANK);
				}
			} else {
				state->state = ePLAYERINPUT_LOST;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowMenu(camera->windowID, eENDMENU_YOULOSEANDRANK);
				}
			}
		}
	}
	EndAllEffects();
	nextState = STATE_WAIT_RACE_RESULTS_ANSWER;
}

// Address: 0x00052C50
// Waits for the action in copSpawnViewActID to end, then ends the command
void CMission::WaitCopSpawnView() {
	if (g_lpActMan->GetAction((eACTID)copSpawnViewActID) == NULL) {
		SkipPlayerInputs();
		g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags, currentBlockingCmd->header.writes.count);
		nextState = returnState;
	}
}

// Address: 0x00052CA0
// Pause options, step 1: argument 8 is the pause type and picks the window colour. Types above 0xC do nothing.
void CMission::OpenMissionStartWindow() {
	switch (currentBlockingCmd->args[8].i) {
	case eMISSIONTYPE_STREETTAG:
	case eMISSIONTYPE_SHOWDOWN:
	case eMISSIONTYPE_CITYRUSH:
	case eMISSIONTYPE_FLAG:
	case eMISSIONTYPE_GRAFFITIWARS:
	case eMISSIONTYPE_TAGGERSTAG:
	case eMISSIONTYPE_BALLHOG:
	case eMISSIONTYPE_URBANBATTLE:
	case eMISSIONTYPE_JETGRAFFITI:
	case eMISSIONTYPE_JETTECH:
	case eMISSIONTYPE_JETDASH:
	case eMISSIONTYPE_JETFLAG:
		MakeMissionStartWindow(0);
		g_lpActMan->setUncoveredPauseNextFrame(1);
		nextState = STATE_WAIT_MISSION_START_WINDOW;
		break;
	case eMISSIONTYPE_STREETCHALLENGE:
		MakeMissionStartWindow(CMissionStartWindow::CONFIRM_ASKS);
		g_lpActMan->setUncoveredPauseNextFrame(1);
		nextState = STATE_WAIT_MISSION_START_WINDOW;
		break;
	}
	SkipPlayerInputs();
}

// Address: 0x00052D10
// Results, step 2: like step 1, but each player in play takes the next coordinates entry from argument 1 on, and the
// overlays depend on whether every player is on a different team. Original bug kept: the list of teams stores
// positions instead of teams.
void CMission::ShowFlagResults() {
	UINT withChild = 0;
	UINT distinct = 0;
	UINT list[4];
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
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
		list[distinct] = k;   // as in RankByFlags: the index, not the team
		distinct++;
	}
	int next = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == ePLAYERINPUT_DEAD) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && WindowMenuSelection(camera->windowID) >= 0) {
				ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
			}
		} else {
			if (IsWinningTeam((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
				PlayerStart * member = &victoryStarts[slot];
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &bin->coordinates[coordIndex];
					member->state = ePLAYERINPUT_VICTORY;
					vCopy(&member->startPosition, &coord->startPos);
					vCopy(member->startAngles, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_YOUWINANDRANK);
					} else {
						ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_YOUWIN);
					}
				}
			} else {
				state->state = ePLAYERINPUT_LOST;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						ShowWindowMenu(camera->windowID, eENDMENU_YOULOSEANDRANK);
					} else {
						ShowWindowMenu(camera->windowID, eENDMENU_YOULOSE);
					}
				}
			}
		}
	}
	EndAllEffects();
	nextState = STATE_WAIT_FLAG_RESULTS_ANSWER;
}

// Address: 0x00052FC0
// Results, wait: once a player's overlay is answered, writes the command's flags and goes to state 0x69
void CMission::WaitResultsAnswer() {
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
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
		if (IsWinningTeam((UINT)player->team)) {
			if (IsWindowClearScreenGone(camera->windowID)) {
				Cmd * cmd = currentBlockingCmd;
				g_SaveData.WriteStateFlags(cmd->header.writes.flags, cmd->header.writes.count);
				nextState = STATE_OPEN_UNCOVERED_PAUSE;
				return;
			}
		} else {
			if (WindowMenuSelection(camera->windowID) >= 0) {
				Cmd * cmd = currentBlockingCmd;
				g_SaveData.WriteStateFlags(cmd->header.writes.flags, cmd->header.writes.count);
				nextState = STATE_OPEN_UNCOVERED_PAUSE;
				return;
			}
		}
	}
}

// Address: 0x000530A0
// Sends each player in state 0 along the command's path (argument 2) and shows the overlay for those in play
void CMission::SendPlayersAlongPath() {
	UINT playerCount = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			if (g_lpActMan->GetAction(state->childActID) != NULL) {
				playerCount++;
			}
		}
	}
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL || state->state != ePLAYERINPUT_PAD) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		UINT slot = state->controllerIndex;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		Route * path = &bin->playerPaths[currentBlockingCmd->args[2].i];
		member->state = ePLAYERINPUT_ROUTE;
		member->inputRecord = NULL;
		member->path = path;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_VICTORYDANCE_BASE + slot), 1);
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			if (IsWinningTeam((UINT)player->team)) {
				if (playerCount > 2) {   // both arms show the same screen
					ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_FINISH);
				} else {
					ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_FINISH);
				}
			}
		}
	}
	frameCountdown = 180;
	nextState = STATE_WAIT_BALL_RESULTS_DELAY;
}

// Address: 0x00053270
// Like ShowFlagResults without the counts. Players in play get overlay 0x14, the others are answered with 0xB.
void CMission::ShowBallResults() {
	int next = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == ePLAYERINPUT_DEAD) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && WindowMenuSelection(camera->windowID) >= 0) {
				ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
			}
		} else {
			if (IsWinningTeam((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
				PlayerStart * member = &victoryStarts[slot];
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &bin->coordinates[coordIndex];
					member->state = ePLAYERINPUT_VICTORY;
					vCopy(&member->startPosition, &coord->startPos);
					vCopy(member->startAngles, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_YOUWIN);
				}
			} else {
				state->state = ePLAYERINPUT_LOST;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowMenu(camera->windowID, eENDMENU_YOULOSE);
				}
			}
		}
	}
	EndAllEffects();
	nextState = STATE_WAIT_BALL_RESULTS_ANSWER;
}

// Address: 0x00053480
// Results, step 3: like ShowBallResults. The first loop has no effect.
void CMission::ShowBackTagResults() {
	// this loop looks up each character and does nothing with it
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			g_lpActMan->GetAction(state->childActID);
		}
	}
	int next = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == ePLAYERINPUT_DEAD) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			CSysTagManagerChild * tag;
			if (camera != NULL && WindowMenuSelection(camera->windowID) >= 0
				&& (tag = g_lpTagManager.FindTag(player->backTagId)) != NULL) {
				if (tag->stamina > 0.0f) {
					ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
				} else {
					ShowWindowMenu(camera->windowID, eENDMENU_YOULOSE);
				}
			}
		} else {
			if (IsWinningTeam((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
				PlayerStart * member = &victoryStarts[slot];
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &bin->coordinates[coordIndex];
					member->state = ePLAYERINPUT_VICTORY;
					vCopy(&member->startPosition, &coord->startPos);
					vCopy(member->startAngles, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_YOUWIN);
				}
			} else {
				state->state = ePLAYERINPUT_LOST;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					ShowWindowMenu(camera->windowID, eENDMENU_YOULOSE);
				}
			}
		}
	}
	EndAllEffects();
	nextState = STATE_WAIT_BACK_TAG_RESULTS_ANSWER;
}

// Address: 0x00053700
// Results, step 4: like ShowFlagResults, then state 0x57
void CMission::ShowTagResults() {
	UINT withChild = 0;
	UINT distinct = 0;
	UINT list[4];
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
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
		list[distinct] = k;   // as in RankByFlags: the index, not the team
		distinct++;
	}
	int next = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state == NULL) {
			continue;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
		if (player == NULL) {
			continue;
		}
		if (state->state == ePLAYERINPUT_DEAD) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL && WindowMenuSelection(camera->windowID) >= 0) {
				ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
			}
		} else {
			if (IsWinningTeam((UINT)player->team)) {
				int slot = state->controllerIndex;
				int coordIndex = currentBlockingCmd->args[1].i + next;
				next++;
				CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
				PlayerStart * member = &victoryStarts[slot];
				*member = child->perPlayer[slot];
				if (coordIndex >= 0) {
					Coordinates * coord = &bin->coordinates[coordIndex];
					member->state = ePLAYERINPUT_VICTORY;
					vCopy(&member->startPosition, &coord->startPos);
					vCopy(member->startAngles, coord->startAngles);
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_ENDPOS + slot), 0);
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_YOUWINANDRANK);
					} else {
						ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_YOUWIN);
					}
				}
			} else {
				state->state = ePLAYERINPUT_LOST;
				PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
				if (camera != NULL) {
					if (withChild == distinct) {
						ShowWindowMenu(camera->windowID, eENDMENU_YOULOSEANDRANK);
					} else {
						ShowWindowMenu(camera->windowID, eENDMENU_YOULOSE);
					}
				}
			}
		}
	}
	EndAllEffects();
	nextState = STATE_WAIT_TAG_RESULTS_ANSWER;
}

// Address: 0x000539B0
// Instant exit, step 1: starts the next mission and fades from black
void CMission::StartInstantExit() {
	createNextMission(chapter, nextIdDigits34, TRUE);
	SetFadeStartColour(0xFF000000);
	nextState = STATE_END_INSTANT_EXIT;
}

// Address: 0x000539E0
// Instant exit, step 2: once the next mission is loading, tells the manager and ends this one
void CMission::EndInstantExit() {
	SkipPlayerInputs();
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 1) {
		g_lpActMan->SetGlobal(eGLOBAL_NOLOADINGSCREEN, 1);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// Address: 0x00053A30
// Fade exit, step 1: starts the fade to black and the next mission
void CMission::StartFadeExit() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	createNextMission(chapter, nextIdDigits34, TRUE);
	nextState = STATE_END_FADE_EXIT;
}

// Address: 0x00053A60
// Cut exit, step 1: covers the screen and starts the next mission
void CMission::StartCutExit() {
	g_lpActMan->setCoveredPauseNextFrame(TRUE);
	createNextMission(chapter, nextIdDigits34, TRUE);
	SkipPlayerInputs();
	nextState = STATE_END_CUT_EXIT;
}

// Address: 0x00053AA0
// Cut exit, step 2: ends this mission once the next one is loading
void CMission::EndCutExit() {
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 1) {
		g_lpActMan->SetGlobal(eGLOBAL_NOLOADINGSCREEN, 0);
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// Address: 0x00053AF0
void CMission::StartQuitExit() {
	SkipPlayerInputs();
	nextState = STATE_END_QUIT_EXIT;
}

// Address: 0x00053B10
// Exit without a next mission, step 2: ends this one
void CMission::EndQuitExit() {
	SkipPlayerInputs();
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
	g_SaveData.ResetTimer(eTIMER_CHAPTER);
	if (g_SaveData.GetReturnChapterNo() == eCHAPTER_AFTERENDING) {
		SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
		g_lpActMan->SetGlobal(eGLOBAL_NEXTMISSIONDIGITS34, 0xFFFFFFFF);
		g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_PrepareEnding);
		nextState = STATE_END_FINAL_CHAPTER_EXIT;
		return;
	}
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, g_SaveData.GetReturnChapterNo());
	g_lpActMan->SetGlobal(eGLOBAL_NEXTMISSIONDIGITS34, eMISSIONNO_CHAPTERSTART);
	if (this != NULL) {
		SetDelete(this);
		SetDeleteChild(m_lpChild);
	}
	SkipPlayerInputs();
}

// Address: 0x00053C00
// Fades out and starts the mission chosen in the menu
void CMission::StartMenuMissionExit() {
	SetFadeEndColour(0xFF000000, 1.0f / 60.0f);
	createNextMission(chapter, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34), TRUE);
	nextState = STATE_END_MENU_MISSION_EXIT;
}

// Address: 0x00053C40
// Fade exit, step 2: ends this mission once the fade is over and the next one is loading
void CMission::EndFadeExit() {
	if (IsFadeOver()) {
		CMission * next = nextMission();
		if (next != NULL && next->setupProgress >= 1) {
			g_lpActMan->SetGlobal(eGLOBAL_NOLOADINGSCREEN, 0);
			if (this != NULL) {
				SetDelete(this);
				SetDeleteChild(m_lpChild);
			}
		}
	}
}

// Address: 0x00053C90
// Covers the screen and starts mission idDigits34 of this chapter
void CMission::RestartMission() {
	g_lpActMan->setCoveredPauseNextFrame(TRUE);
	createNextMission(chapter, idDigits34, FALSE);
	SkipPlayerInputs();
	nextState = STATE_WAIT_RESTART;
}

// Address: 0x00053CD0
// Once the next mission has loaded (setupProgress 2), has the manager reset the globals and ends this one
void CMission::WaitRestart() {
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 2) {
		g_lpActMan->SetGlobal(eGLOBAL_NOLOADINGSCREEN, 1);
		CMissionManager * mgr = (CMissionManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
		mgr->resetPlayerGlobals = 1;
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// The spawn position for a character change, saved when the menu opens (OpenPauseMenu). The game's global goes
// back to -1 when the player leaves the save point, and indexing with that crashes in CPlayerStandIn. Falls back to
// the global, then to the first position.
static DWORD s_menuSpawn = (DWORD)-1;
static DWORD MenuSpawn(DWORD count) {
	DWORD spawn = s_menuSpawn;
	if (spawn >= count) spawn = g_lpActMan->GetGlobal(eGLOBAL_TAGSPAWNPOSINDEX);
	if (spawn >= count) spawn = 0;
	return spawn;
}

// Address: 0x00053D40
// Makes the child that places the player at the spawn position, then state 0x70
void CMission::StartCanThrow() {
	g_lpActMan->setCoveredPauseNextFrame(FALSE);
	g_lpActMan->setEventNextFrame(TRUE);
	childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
	DWORD spawn = MenuSpawn(bin->coordinateCount);
	new CCanThrow(this, childActID, eFLAGLIST_MISSION, &bin->coordinates[spawn].startPos, bin->coordinates[spawn].startAngles);
	g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, spawn);
	nextState = STATE_WAIT_CAN_THROW;
}

// Address: 0x00053E20
// Waits for the child to end. A button press (bits 1 or 4) ends it early. Then frees the player resource and sets
// player 1's character.
void CMission::WaitCanThrow() {
	BOOL pressed = FALSE;
	if (g_activeControllerInput.pressedButtonMask & (ePAD_A | ePAD_START)) {
		pressed = TRUE;
	}
	CActBase * child = g_lpActMan->GetAction(childActID);
	if (child != NULL) {
		if (pressed) {
			child->SetDelete(child);
			child->SetDeleteChild(child->m_lpChild);
		}
	} else {
		g_ResourceManager.FreeResource(eFILETYPE_CURRENT_PLAYER, 0);
		g_lpActMan->SetGlobal(eGLOBAL_CHARID_P1, g_lpActMan->GetGlobal(eGLOBAL_SELECTEDCHARID));
		nextState = STATE_START_CAN_FLIGHT;
	}
}

// Address: 0x00053EA0
// Registers the current player file once it's loaded, ends the child and goes to state 0x73
void CMission::RegisterPlayerFile() {
	if (FileCheck(eFILETYPE_CURRENT_PLAYER, 0)) {
		g_ResourceManager.RegisterResource(eFILETYPE_CURRENT_PLAYER, 0);
		CActBase * child = g_lpActMan->GetAction(childActID);
		if (child != NULL) {
			child->SetDelete(child);
			child->SetDeleteChild(child->m_lpChild);
		}
		nextState = STATE_START_CAN_CATCH;
	}
}

// Address: 0x00053F20
// Covers the screen, leaves the event state and starts mission idDigits34 of this chapter
void CMission::RestartWithNewPlayer() {
	g_lpActMan->setCoveredPauseNextFrame(TRUE);
	g_lpActMan->setEventNextFrame(FALSE);
	createNextMission(chapter, idDigits34, FALSE);
	nextState = STATE_DELETE_WHEN_NEXT_MISSION_READY;
}

// Address: 0x00053F60
// Once the next mission has loaded (setupProgress 2), uncovers the screen and ends this one
void CMission::DeleteWhenNextMssnReady() {
	CMission * next = nextMission();
	if (next != NULL && next->setupProgress >= 2) {
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		g_lpActMan->SetGlobal(eGLOBAL_NOLOADINGSCREEN, 1);
		if (this != NULL) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
	}
}

// Address: 0x000564C0
// Victory dance, exit: once the camera's overlay is finished, writes the command's flags and leaves through the exit
// in argument 3
void CMission::EndVictoryDance() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(
		(eACTID)(currentBlockingCmd->args[0].i + eACTID_PLAYERINPUT_MIN));
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			if (IsWindowClearScreenGone(camera->windowID)) {
				g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags,
					currentBlockingCmd->header.writes.count);
				LeaveByExit(currentBlockingCmd->args[3].i);
			}
		}
	}
}

// Address: 0x00056540
// Leaves through the exit in argument 0 once the fade is over
void CMission::LeaveAfterFade() {
	if (IsFadeOver()) {
		g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags,
			currentBlockingCmd->header.writes.count);
		LeaveByExit(currentBlockingCmd->args[0].i);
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
	SkipPlayerInputs();
	selectButtonPressed = 0;
	selectFadeStarted = 0;
	nextState = STATE_LEAVE_CHARACTER_SELECT;
}

// Address: 0x00056620
// Character select: a button press (bits 1 or 4) or a finished selection starts the fade out, then the mission leaves
// through the exit in argument 1
void CMission::LeaveCharacterSelect() {
	if (selectButtonPressed == 0 && (g_activeControllerInput.pressedButtonMask & (ePAD_A | ePAD_START))) {
		selectButtonPressed = 1;
	}
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	if (select != NULL) {
		if (selectFadeStarted != 0) {
			if (IsFadeOver()) {
				g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags,
					currentBlockingCmd->header.writes.count);
				LeaveByExit(currentBlockingCmd->args[1].i);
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
	if (g_lpActMan->GetGlobal(eGLOBAL_ROBOYMENUCLOSED) != 0) {
		switch (g_lpActMan->GetGlobal(eGLOBAL_ROBOYEXITTYPE)) {
		default:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags,
				currentBlockingCmd->header.writes.count);
			nextState = STATE_RUN_CMDS;
			break;
		case eROBOYEXIT_TUTORIAL:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			keepStage = 1;
			g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 0);
			g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_PrepareTutorial);
			LeaveByExit(currentBlockingCmd->args[2].i);
			break;
		case eROBOYEXIT_CHARACTERSELECT:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			LeaveByExit(currentBlockingCmd->args[1].i);
			break;
		case eROBOYEXIT_MENU:
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_LoadFullRoboyMenu);
			LeaveByExit(currentBlockingCmd->args[0].i);
			break;
		}
	}
}

// Address: 0x000567C0
// End of the test run: like EndVictoryDance, for player 0
void CMission::EndTestRun() {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
	if (state != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
		if (camera != NULL) {
			if (IsWindowClearScreenGone(camera->windowID)) {
				g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags,
					currentBlockingCmd->header.writes.count);
				LeaveByExit(currentBlockingCmd->args[3].i);
			}
		}
	}
}

// Address: 0x00056830
// Once the current player file is loaded, makes the child that places the player (CCanFlight) and goes to state
// 0x72
void CMission::StartCanFlight() {
	if (!IsReadPending() && FileQueue(eFILETYPE_CURRENT_PLAYER, 0)) {
		childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
		DWORD spawn = MenuSpawn(bin->coordinateCount);
		new CCanFlight(this, childActID, eFLAGLIST_MISSION,
			&bin->coordinates[spawn].startPos,
			bin->coordinates[spawn].startAngles);
		nextState = STATE_REGISTER_PLAYER_FILE;
	}
}

// Address: 0x000568F0
// Makes the child that places the player (CCanCatch) and goes to state 0x74
void CMission::StartCanCatch() {
	childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
	DWORD spawn = MenuSpawn(bin->coordinateCount);
	new CCanCatch(this, childActID, eACTFLAG_NONE,
		&bin->coordinates[spawn].startPos,
		bin->coordinates[spawn].startAngles);
	nextState = STATE_WAIT_CAN_CATCH;
}

// Address: 0x00056990
// Runs the listener commands whose flag conditions hold. Each tests the game (a timer, a score, the enemies, the
// tags, the regions, the players' moves) and writes its flags if the test passes. Opcode 0x2A works out who won a
// points, tag, ball or race game (winningTeams), 0x2B ranks a race. Comparisons with arguments are unsigned.
void CMission::runListenerCmds(Cmd * listeners, UINT count) {
	for (UINT i = 0; i < count; i++) {
		Cmd * cmd = listeners + i;
		if (!g_SaveData.CheckFlagConditions(cmd->header.conditions.flags, cmd->header.conditions.count)) {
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
							CPlayerInput * input = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
							CPlayer * player = input != NULL ? (CPlayer *)P64(g_lpActMan->GetAction(input->childActID)) : NULL;
							if (player != NULL && player->teleported == 0 && input->state == 0) {
								float x = player->position.x - player->lastPosition.x, z = player->position.z - player->lastPosition.z;
								float length = sqrtf(x * x + z * z);
								if (length > 0.001f) {
									x /= length, z /= length;
									input->autoskateTarget.x = player->position.x - x * 30.0f;
									input->autoskateTarget.y = player->position.y;
									input->autoskateTarget.z = player->position.z - z * 30.0f;
									input->playerMember->startPosition.x = player->position.x - x * 3.0f;
									input->playerMember->startPosition.y = player->position.y;
									input->playerMember->startPosition.z = player->position.z - z * 3.0f;
									input->playerMember->startAngles[0] = 0;
									input->playerMember->startAngles[1] = xyToAngle(-x, -z);
									input->playerMember->startAngles[2] = 0;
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
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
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
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->comboScore >= (UINT)cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENTALKTRIGGER:
			if (g_talkRegistry.IsTriggerEntered(cmd->args[0].i, cmd->args[1].i)) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENSOULHELD:
			if (g_SaveData.GetSoulHeld(cmd->args[1].i)) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENCOMBOLENGTH: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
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
		case CMD_LISTENENEMIESBEATEN: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL && enemyGroupListsAllocated[cmd->args[1].i].items != NULL) {
				UINT j = 0;
				while (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					if (!manager->IsBeaten(enemyGroupListsAllocated[cmd->args[1].i].items[j])) {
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
		case CMD_LISTENALLENEMIESBEATEN: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL) {
				UINT group;
				for (group = 0; group < bin->enemyGroupListCount; group++) {
					if (enemyGroupListsAllocated[group].items != NULL) {
						UINT j = 0;
						while (j < enemyGroupListsAllocated[group].count) {
							if (!manager->IsBeaten(enemyGroupListsAllocated[group].items[j])) {
								break;
							}
							j++;
						}
						if (j < enemyGroupListsAllocated[group].count) {
							break;
						}
					}
				}
				if (group >= bin->enemyGroupListCount) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case CMD_LISTENDEFEATCOUNT: {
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
		case CMD_LISTENALLENEMIESDEFEATED: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL) {
				UINT group;
				for (group = 0; group < bin->enemyGroupListCount; group++) {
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
				if (group >= bin->enemyGroupListCount) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case CMD_LISTENENEMYPAINTEDORGONE: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL && enemyGroupListsAllocated[cmd->args[1].i].items != NULL) {
				UINT j = 0;
				while (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					if (manager->IsPaintedOrGone(enemyGroupListsAllocated[cmd->args[1].i].items[j])) {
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
		case CMD_LISTENSTAMINAORLESS: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && (float)player->stamina * 100.0f / player->staminaMax <= (float)cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENCHALLENGEDONE:
			if (g_ChallengeRegionManager.IsRegionDone(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i)) {
				WriteListenerFlags(cmd);
				g_ChallengeRegionManager.ClearRegionDone(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i);
			}
			break;
		case CMD_LISTENCHALLENGEFAILED:
			if (g_ChallengeRegionManager.IsRegionFailed(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i)) {
				WriteListenerFlags(cmd);
				g_ChallengeRegionManager.ClearRegionFailed(challengeRegionListsAllocated[cmd->args[1].i], cmd->args[0].i);
			}
			break;
		case CMD_LISTENPLAYERLAP: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->racePathMember->lap >= cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENEVERYONELOST:
			if (EveryoneLostOrDead()) {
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
		case CMD_LISTENPLAYERINBOX:
			if (boxRegionListsAllocated[cmd->args[1].i] != 0) {
				for (UINT j = 0; j < (boxRegionListsAllocated[cmd->args[1].i])->hitCount; j++) {
					AreaHit * entry = &(boxRegionListsAllocated[cmd->args[1].i])->hits[j];
					if (entry->kind == 0 && entry->id == cmd->args[0].i) {
						WriteListenerFlags(cmd);
					}
				}
			}
			break;
		case CMD_LISTENPLAYERNOTINBOX: {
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
		case CMD_LISTENPLAYERBUSY: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
			if (state != NULL) {
				if ((state->state != ePLAYERINPUT_PAD && state->state != ePLAYERINPUT_REPLAYOVER) || state->cutsceneActive != 0) {
					WriteListenerFlags(cmd);
				}
			}
			break;
		}
		case CMD_LISTENPLAYERFREE: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
			if (state != NULL && (state->state == ePLAYERINPUT_PAD || state->state == ePLAYERINPUT_REPLAYOVER) && state->cutsceneActive == 0) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENLAPSCOMPLETE: {
			int lapCount = cmd->args[0].i;
			if (lapCount == 0) {
				lapCount = g_lpActMan->GetGlobal(eGLOBAL_LAPCOUNT);
			}
			if (CheckLapsComplete(lapCount, cmd->args[1].i)) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENSOULCOUNT:
			if (g_SaveData.GetHeldSoulCount() >= (UINT)cmd->args[0].i) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENENEMYPAINTED: {
			CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
			if (manager != NULL && enemyGroupListsAllocated[cmd->args[1].i].items != NULL) {
				UINT j = 0;
				while (j < enemyGroupListsAllocated[cmd->args[1].i].count) {
					if (manager->IsPainted(enemyGroupListsAllocated[cmd->args[1].i].items[j])) {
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
		case CMD_LISTENNOISETANKCOUNT:
			if (g_SaveData.CountNoiseTanksDone() >= (UINT)cmd->args[0].i) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENMISSIONFLAGS:
			WriteListenerFlags(cmd);
			break;
		case CMD_LISTENONSCREENTIMERLEFT:
			if (m_dwOnscreenTimerFrames / 60 >= (UINT)cmd->args[0].i) {
				WriteListenerFlags(cmd);
			}
			break;
		case CMD_LISTENPLAYERACTION: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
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
				if (player->boostDashDone == 0) {
					continue;
				}
				break;
			case 4: // Turn
				if ((UINT)player->turnCount < (UINT)(int)cmd->args[2].f) {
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
				if (player->lockDashDone == 0) {
					continue;
				}
				break;
			case 9: // Shuffle
				if (player->shuffleDone == 0) {
					continue;
				}
				break;
			case 10: // Braking while grinding
				if (player->grindBrakeDone == 0) {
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
				if ((UINT)player->handplantCount < (UINT)(int)cmd->args[2].f) {
					continue;
				}
				break;
			case 15: // Backflip off pole (only when facing forwards)
				if ((UINT)player->backflipCount < (UINT)(int)cmd->args[2].f) {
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
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->cans <= cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENNCANSORMORE: {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
			if (state == NULL) {
				break;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->cans >= cmd->args[1].i) {
				WriteListenerFlags(cmd);
			}
			break;
		}
		case CMD_LISTENTEAMBACKTAGSGONE: {
			UINT j;
			for (j = 0; j < 4; j++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_PLAYERINPUT_MIN));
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
		case CMD_LISTENTEAMBACKTAGDAMAGE: {
			float sumCC = 0.0f;
			float sumC8 = 0.0f;
			for (UINT j = 0; j < 4; j++) {
				CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_PLAYERINPUT_MIN));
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
		case CMD_SETTRIALBIT:
			g_SaveData.SetTrialBit(stageId, cmd->args[0].i);
			break;
		case CMD_LISTENTEAMWON:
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
		case CMD_LISTENVERSUSOVER:
			// who has won, by the game: 0 flags, 1 ball, 2 tags, 3 the last team left, 4 ball, which also
			// ends when the first player dies
			switch (cmd->args[0].i) {
			case 0:
				if (AllFlagsTaken()) {
					UINT totals[4];
					for (UINT n = 0; n < 4; n++) {
						totals[n] = 0;
					}
					for (UINT j = 0; j < 4; j++) {
						CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_PLAYERINPUT_MIN));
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
					winningTeamCount = 0;
					if (totals[0] == best) {
						winningTeams[winningTeamCount] = 0;
						winningTeamCount++;
					}
					if (totals[1] == best) {
						winningTeams[winningTeamCount] = 1;
						winningTeamCount++;
					}
					if (totals[2] == best) {
						winningTeams[winningTeamCount] = 2;
						winningTeamCount++;
					}
					if (totals[3] == best) {
						winningTeams[winningTeamCount] = 3;
						winningTeamCount++;
					}
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else if (CountTeams() <= 1) {
					CollectTeams();
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				}
				break;
			case 1: {
				int controller;
				int team;
				if (g_CarriedBall.GetCarrierAfterLap(&controller, &team)) {
					winningTeamCount = 0;
					winningTeams[winningTeamCount] = team;
					winningTeamCount++;
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else if (CountTeams() <= 1) {
					CollectTeams();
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
						CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_PLAYERINPUT_MIN));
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
					winningTeamCount = 0;
					if (totals[0] == best) {
						winningTeams[winningTeamCount] = 0;
						winningTeamCount++;
					}
					if (totals[1] == best) {
						winningTeams[winningTeamCount] = 1;
						winningTeamCount++;
					}
					if (totals[2] == best) {
						winningTeams[winningTeamCount] = 2;
						winningTeamCount++;
					}
					if (totals[3] == best) {
						winningTeams[winningTeamCount] = 3;
						winningTeamCount++;
					}
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else if (CountTeams() <= 1) {
					CollectTeams();
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				}
				break;
			case 3: {
				UINT distinct[4];
				UINT distinctCount = 0;
				for (UINT j = 0; j < 4; j++) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_PLAYERINPUT_MIN));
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
					winningTeamCount = 0;
					for (UINT k = 0; k < distinctCount; k++) {
						winningTeams[winningTeamCount] = distinct[k];
						winningTeamCount++;
					}
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				}
				for (UINT j = 0; j < 4; j++) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(j + eACTID_PLAYERINPUT_MIN));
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
									ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
								} else {
									ShowWindowMenu(camera->windowID, eENDMENU_YOULOSE);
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
					winningTeamCount = 0;
					winningTeams[winningTeamCount] = team;
					winningTeamCount++;
					PlayVictoryDances();
					WriteListenerFlags(cmd);
				} else {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
					if (state != NULL) {
						CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
						if (player != NULL && player->movementState == MOVESTATE_DEAD) {
							if (player->rank >= 0) {
								PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
								if (camera != NULL) {
									ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
								}
								player->rank = -1;
							}
							winningTeamCount = 0;
							PlayVictoryDances();
							WriteListenerFlags(cmd);
							break;
						}
					}
					if (CountTeams() <= 1) {
						CollectTeams();
						PlayVictoryDances();
						WriteListenerFlags(cmd);
					}
				}
				break;
			}
			}
			break;
		case CMD_RANKRACE:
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
	if (next >= 0) {   // like a fading exit (252 in LeaveByExit)
		nextIdDigits34 = next;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, place);
		nextState = 0x5F;
		return -1;
	}
	Cmd * calls = bin->blockingCmds.cmds;
	for (UINT i = 0; i < bin->blockingCmds.count; i++) {
		// No game over in the online world: the player respawns (NetRace.cpp)
		if (calls[i].header.opcode == CMD_GAMEOVERIFDEADORLOST && NetDoorsRespawns(missionId)) continue;
		if (g_SaveData.CheckFlagConditions(calls[i].header.conditions.flags, calls[i].header.conditions.count)) {
			switch (calls[i].header.opcode) {
			case CMD_OPENWINDOWMENU:
			case CMD_PLAYEVENT:
			case CMD_GAMEOVERIFDEADORLOST:
			case CMD_PLAYVICTORYDANCE:
			case CMD_EXITMISSION:
			case CMD_PLAYTALKEVENT:
			case CMD_ASKYESNO1:
			case CMD_ASKYESNO0:
			case CMD_ASKYESNO2:
			case CMD_ENDEFFECTS:
			case CMD_SHOWRACERESULTS:
			case CMD_SHOWCOPSPAWN:
			case CMD_FADETOBLACK:
			case CMD_SHOWFLAGRESULTS:
			case CMD_SHOWBALLRESULTS:
			case CMD_SHOWBACKTAGRESULTS:
			case CMD_SHOWTAGRESULTS:
			case CMD_ENDTESTRUN:
			case CMD_SHOWROBOYMENU:
				currentBlockingCmd = calls + i;
				return calls[i].header.opcode;
			// once the character select is closed
			case CMD_ENDCHARSELECT: {
				DWORD answer = g_lpActMan->GetGlobal(eGLOBAL_CHARACTERSELECTRESULT);
				if (answer != 0) {
					if (answer == eCHARACTERSELECTRESULT_CANCELLED) {
						if (idDigits34 == eMISSIONNO_CONTINUE) {
							g_lpActMan->setCoveredPauseNextFrame(FALSE);
							g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_PrepareHandleTitleMenuSelection);
							nextState = STATE_START_QUIT_EXIT;
						} else {
							g_lpActMan->setCoveredPauseNextFrame(FALSE);
							g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_LoadFullRoboyMenu);
							nextState = STATE_START_QUIT_EXIT;
						}
						return -1;
					}
					currentBlockingCmd = calls + i;
					return calls[i].header.opcode;
				}
				break;
			}
			// ends the mission once the event has been seen and a button is pressed
			case CMD_EXITAFTEREVENT:
				// Tests, or holding start, can skip the event (host/start.cpp)
				if (HostSkipEvent(g_activeControllerInput.heldButtonMask & 1) || g_SaveData.GetEventSeen(calls[i].args[0].i) && (g_activeControllerInput.pressedButtonMask & (ePAD_A | ePAD_START))) {
					CmdArg args[16];
					args[0].i = 0;
					args[1].i = 1;
					args[2].i = 0;
					SetScreenElement(args, 0);
					g_SaveData.WriteStateFlags(calls[i].header.writes.flags, calls[i].header.writes.count);
					LeaveByExit(calls[i].args[1].i);
				}
				break;
			}
		}
	}
	return -1;
}

// Address: 0x00057F90
// Sets the state that runs a blocking command. Some commands first mark the players (SkipPlayerInputs).
// The victory dance tells player 0 to dance and picks its state by the music (10). 0xE6 leaves at once through the
// exit in argument 0.
void CMission::SetStateForCmd(int opcode) {
	switch (opcode) {
	case CMD_OPENWINDOWMENU:
		nextState = STATE_OPEN_WINDOW_MENU;
		break;
	case CMD_PLAYEVENT:
		SkipPlayerInputs();
		nextState = STATE_START_EVENT;
		break;
	case CMD_GAMEOVERIFDEADORLOST:
		nextState = STATE_START_GAME_OVER_MUSIC;
		break;
	case CMD_PLAYVICTORYDANCE: {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				player->willPlayVictoryDance = TRUE;
			}
		}
		nextState = (currentBlockingCmd->args[2].i != 10) ? STATE_START_VICTORY_MUSIC : STATE_SEND_TO_VICTORY_PLACE;
		break;
	}
	case CMD_EXITMISSION:
		g_SaveData.WriteStateFlags(currentBlockingCmd->header.writes.flags,
			currentBlockingCmd->header.writes.count);
		LeaveByExit(currentBlockingCmd->args[0].i);
		break;
	case CMD_PLAYTALKEVENT:
		SkipPlayerInputs();
		nextState = STATE_START_TALK_EVENT;
		break;
	case CMD_ASKYESNO1:
		nextState = STATE_SHOW_TEXT_WINDOW1;
		break;
	case CMD_ASKYESNO0:
		nextState = STATE_SHOW_TEXT_WINDOW0;
		break;
	case CMD_ASKYESNO2:
		nextState = STATE_SHOW_TEXT_WINDOW2;
		break;
	case CMD_ENDEFFECTS:
		nextState = STATE_END_EFFECTS_STEP1;
		break;
	case CMD_SHOWRACERESULTS:
		nextState = STATE_START_RACE_RESULTS_DELAY;
		break;
	case CMD_SHOWCOPSPAWN:
		SkipPlayerInputs();
		nextState = STATE_MAKE_COP_SPAWN_VIEW;
		break;
	case CMD_FADETOBLACK:
		nextState = STATE_FADE_TO_BLACK;
		break;
	case CMD_SHOWMISSIONSTART:
		SkipPlayerInputs();
		nextState = STATE_OPEN_MISSION_START_WINDOW;
		break;
	case CMD_SHOWFLAGRESULTS:
		nextState = STATE_RANK_BY_FLAGS;
		break;
	case CMD_SHOWBALLRESULTS:
		nextState = STATE_SEND_PLAYERS_ALONG_PATH;
		break;
	case CMD_SHOWBACKTAGRESULTS:
		nextState = STATE_START_BACK_TAG_RESULTS_MUSIC;
		break;
	case CMD_SHOWTAGRESULTS:
		nextState = STATE_RANK_BY_TAGS;
		break;
	case CMD_ENDCHARSELECT:
		nextState = STATE_END_CHARACTER_SELECT;
		break;
	case CMD_ENDTESTRUN:
		nextState = STATE_START_TEST_RUN_MUSIC;
		break;
	case CMD_SHOWROBOYMENU:
		SkipPlayerInputs();
		nextState = STATE_SHOW_ROBOY_MENU;
		break;
	case CMD_WAITPLAYERFREE:
		nextState = STATE_WAIT_PLAYER_FREE;
		break;
	}
}

// Address: 0x00053FB0
// Leaves through the bin's exit: instant (0x5D), fade (0x5F), cut (0x61), no new mission (0x63), next chapter (0x65)
// or menu selection (0x67). The first three also set the next mission and the spawn position. Type 256 does nothing.
void CMission::LeaveByExit(UINT exitIndex) {
	if (HostNetTagHolds()) return;   // nobody can leave the stage of a Tagger's Tag
	MissionExit * exit = &bin->missionExits[exitIndex];
	switch (exit->opcode) {
	case CMD_INSTANTEXIT:
		SkipPlayerInputs();
		nextIdDigits34 = exit->args[0].i;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, exit->args[1].i);
		nextState = STATE_START_INSTANT_EXIT;
		return;
	case CMD_FADEEXIT:
		nextIdDigits34 = exit->args[0].i;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, exit->args[1].i);
		nextState = STATE_START_FADE_EXIT;
		return;
	case CMD_CUTEXIT:
		SkipPlayerInputs();
		nextIdDigits34 = exit->args[0].i;
		g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, exit->args[1].i);
		nextState = STATE_START_CUT_EXIT;
		return;
	case CMD_QUITEXIT:
		SkipPlayerInputs();
		nextState = STATE_START_QUIT_EXIT;
		return;
	case CMD_NEXTCHAPTEREXIT:
		SkipPlayerInputs();
		nextState = STATE_EXIT_NEXT_CHAPTER;
		return;
	case CMD_MENUMISSIONEXIT:
		nextState = STATE_START_MENU_MISSION_EXIT;
	}
}

// Address: 0x000540B0
// Finds (or has the stage object manager make) the car set with the given key and adds a car to it.
void CMission::AddCarToSet(int key, UINT flags, UINT carId, float startDistance, float speed) {
	CStageObjectManager * manager = stageObjectManager();
	if (manager != NULL) {
		MissionCarSet * node = carSets;
		while (node != NULL && node->key != key) {
			node = node->next;
		}
		if (node == NULL) {
			node = new MissionCarSet;
			node->actID = (eACTID)manager->AddCarSet(key, 0);
			node->key = key;
			node->next = NULL;
			*carSetsTail = node;
			node->ptrToNextOfPrev = carSetsTail;
			carSetsTail = &node->next;
		}
		manager->AddCarToGroup(node->actID, flags, carId, startDistance, speed);
	}
}

// Address: 0x00054150
// Race laps: counts each player's laps up to lapCount (overlay 2 before the last) and sets their ranks. A player who
// finishes has the time stored, is sent along path dwPathIndex and sees the finish overlay. Returns 1 when the race
// is decided.
BOOL CMission::CheckLapsComplete(int lapCount, DWORD dwPathIndex) {
	UINT playerCount = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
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
							MakeWindowCounter(camera->windowID, eWINDOWCOUNTER_FINALLAP, 0, 0, 0);
						}
					}
				}
				playerCount++;
			}
		}
	}
	UINT finished = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		if (finished >= playerCount) {
			break;
		}
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (player->finished != 0) {
					finished++;
				} else if (state->state != ePLAYERINPUT_DEAD) {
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
		for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					if (state->state == ePLAYERINPUT_DEAD) {
						if (player->rank >= 0) {
							PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
							if (camera != NULL) {
								ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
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
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(eACTID_PLAYERINPUT_MIN + i));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (player->finished == 0 && state->state != ePLAYERINPUT_DEAD) {
					if (player->racePathMember->lap >= lapCount) {
						done++;
						if (player->rank == 1) {
							winningTeams[0] = player->team;
							winningTeamCount = 1;
						}
						player->finished = 1;
						CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
						PlayerStart * member = &perPlayer[i];
						*member = child->perPlayer[i];
						Route * path = &bin->playerPaths[dwPathIndex];
						member->state = ePLAYERINPUT_ROUTE;
						member->inputRecord = NULL;
						member->path = path;
						child->perPlayer[i] = *member;
						g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + i), member);
						g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_VICTORYDANCE_BASE + i), 1);
						player->finishTime = m_dwOnscreenTimerFrames;
						PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
						if (camera != NULL) {
							// both arms show the same screen
							if (playerCount > 2) {
								ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_FINISHANDRANK);
							} else {
								ShowWindowClearScreen(camera->windowID, eCLEARSCREEN_FINISHANDRANK);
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
		for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
			if (state != NULL && state->state == ePLAYERINPUT_PAD) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL && player->finished == 0) {
					UINT slot = state->controllerIndex;
					CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
					PlayerStart * member = &perPlayer[slot];
					*member = child->perPlayer[slot];
					Route * path = &bin->playerPaths[dwPathIndex];
					member->state = ePLAYERINPUT_ROUTE;
					member->inputRecord = NULL;
					member->path = path;
					child->perPlayer[slot] = *member;
					g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
					g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_VICTORYDANCE_BASE + slot), 1);
					player->finishTime = 0;
					player->finished = 1;
					if (g_lpActMan->GetAction(state->cameraActID) != NULL && player->rank == 1) {
						winningTeams[0] = player->team;
						winningTeamCount = 1;
					}
				}
			}
		}
		return TRUE;
	}
	if (CountTeams() <= 1) {
		CollectTeams();
		return TRUE;
	}
	return FALSE;
}

// The character of the player slot, or NULL.
static __inline CPlayer * SlotPlayer(UINT slot) {
	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(slot + eACTID_PLAYERINPUT_MIN));
	if (state == NULL) {
		return NULL;
	}
	return (CPlayer *)g_lpActMan->GetAction(state->childActID);
}

// Laps times the lap length, plus the section
static __inline int RaceProgress(CPlayer * player) {
	CSysRacePathManagerMember * progress = player->racePathMember;
	return g_RacePathManager.getLapLength() * progress->lap + progress->section;
}

// Address: 0x00054750
// Professor K's commentary, once a frame: team changes, the ball's team, new players (deadPlayers), and tag, race
// and graffiti milestones. profKModeSettings[0] and [3] say which clips are on for the two tracks, and
// profKClipsPlayed[0] and [3] which were played. Original bug kept: the fewest-tags test (bit 0x200) compares the
// team read at the start instead of the score it just fetched.
void CMission::UpdateProfKCommentary() {
	int ballTeam;
	UINT flagsLeft = FlagsLeft();
	UINT i1;
	UINT dead;
	int previousFlagsLeft = lastFlagsLeft;
	if (previousFlagsLeft != flagsLeft) {
		lastFlagsLeft = flagsLeft;
		if (previousFlagsLeft != -1) {
			UINT clipPlayer = FlagTaker(FlagsTaken() - 1);
			if ((transmissionActive == 0 && (profKModeSettings[0] & ePROFKFIRST_FLAGTAKEN)) || (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_FLAGTAKEN))) {
				switch (flagsLeft) {
				case 1:
					playProfKClipForPlayer(ePROFKCLIP_GOTFLAG, clipPlayer, 1);
					break;
				case 2:
					playProfKClipForPlayer(ePROFKCLIP_GOTFLAG, clipPlayer, 2);
					break;
				default:
					playProfKClipForPlayer(ePROFKCLIP_GOTFLAG, clipPlayer, flagsLeft);
				}
			}
		}
	}
	if (g_CarriedBall.IsActive() != 0) {
		int ballPlayer;
		int newTeam = -1;
		if (g_CarriedBall.GetCarrier(&ballPlayer, &ballTeam)) {
			newTeam = ballTeam;
		}
		if (lastBallTeam != newTeam) {
			if (newTeam == -1) {
				if (g_CarriedBall.GetState() == CCarriedBall::STATE_FREE
					&& (IsProfKSettingOn(0, ePROFKFIRST_BALLONGROUND) || IsProfKSettingOn(3, ePROFKANYONE_BALLONGROUND))) {
					playProfKClipForPlayer(ePROFKCLIP_BALLHITSGROUND, 0, 0);
				}
			} else {
				if (transmissionActive == 0 && (profKModeSettings[0] & ePROFKFIRST_BALLTAKEN) && ballTeam == 0) {
					playProfKClipForPlayer(ePROFKCLIP_TEAMGOTBALL, ballPlayer, 0);
				}
				if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_BALLTAKEN)) {
					playProfKClipForPlayer(ePROFKCLIP_GOTBALL, ballPlayer, 0);
				}
			}
		}
		ballState = g_CarriedBall.GetState();
		if (ballState != CCarriedBall::STATE_PASSED) {
			lastBallTeam = newTeam;
		}
	}

	// Players who joined since the last pass
	i1 = 0;
	dead = deadCount;
	for (UINT i = 0; i < 4; i++) {
		CPlayer * player = SlotPlayer(i);
		if (player != NULL) {
			if (player->movementState == MOVESTATE_DEAD) {
				UINT j;
				for (j = 0; j < dead; j++) {
					if (deadPlayers[j] == i) {
						break;
					}
				}
				if (j >= dead) {
					deadPlayers[dead] = i;
					dead++;
				}
			} else {
				i1++;
			}
		}
	}
	if (deadCount != dead) {
		if (i1 > 2) {
			if (transmissionActive == 0) {
				if ((profKModeSettings[0] & ePROFKFIRST_PLAYEROUT) && deadPlayers[deadCount] > 0) {
					playProfKClipForPlayer(ePROFKCLIP_OUTOFRACE, deadPlayers[deadCount], 0);
				}
				if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_PLAYEROUT) && deadPlayers[deadCount] != -1) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(deadPlayers[deadCount] + eACTID_PLAYERINPUT_MIN));
					if (state != NULL) {
						CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
						if (player != NULL) {
							playProfKClip(ePROFKCLIP_OUTOFRACE, player->charID, 0);
						}
					}
				}
			}
		} else if (i1 == 2) {
			if (transmissionActive == 0 && (profKModeSettings[0] & ePROFKFIRST_TWOLEFT)) {
				CPlayer * player = SlotPlayer(0);
				if (player != NULL) {
					playProfKClip(ePROFKCLIP_ONEONONE, player->charID, 0);
				}
			} else if (transmissionActive == 0 && (profKModeSettings[0] & ePROFKFIRST_PLAYEROUT) && deadPlayers[deadCount] > 0) {
				playProfKClipForPlayer(ePROFKCLIP_OUTOFRACE, deadPlayers[deadCount], 0);
			}
			if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_TWOLEFT)) {
				CPlayer * player = SlotPlayer(0);
				if (player != NULL) {
					playProfKClip(ePROFKCLIP_ONEONONE, player->charID, 0);
				}
			} else if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_PLAYEROUT)) {
				playProfKClipForPlayer(ePROFKCLIP_OUTOFRACE, deadPlayers[deadCount], 0);
			}
		}
		deadCount = dead;
	}

	// First track: tag counts (TeamFlagCount)
	if (transmissionActive == 0) {
		if ((profKModeSettings[0] & ePROFKFIRST_FLAGSTRAIL) && !(profKClipsPlayed[0] & ePROFKFIRST_FLAGSTRAIL)) {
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
					playProfKClip(ePROFKCLIP_TRAILS, player->charID, 0);
				}
				profKClipsPlayed[0] |= ePROFKFIRST_FLAGSLEAD | ePROFKFIRST_FLAGSTRAIL;
			}
		}
		if (transmissionActive == 0) {
			BOOL enabled = profKModeSettings[0] & ePROFKFIRST_FLAGSLEAD;
			if (enabled && !(profKClipsPlayed[0] & ePROFKFIRST_FLAGSLEAD)) {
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
						playProfKClip(ePROFKCLIP_LEADS, player->charID, 0);
					}
					profKClipsPlayed[0] |= ePROFKFIRST_FLAGSLEAD | ePROFKFIRST_FLAGSTRAIL;
				}
			}
			if (transmissionActive == 0 && (profKModeSettings[0] & ePROFKFIRST_RACETRAIL) && !(profKClipsPlayed[0] & ePROFKFIRST_RACETRAIL)) {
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
						playProfKClip(ePROFKCLIP_TRAILS, player->charID, 0);
					}
					profKClipsPlayed[0] |= ePROFKFIRST_RACELEAD | ePROFKFIRST_RACETRAIL;
				}
			}
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[0] & ePROFKFIRST_RACELEAD) && !(profKClipsPlayed[0] & ePROFKFIRST_RACELEAD)) {
		int first = 10000;
		CPlayer * player = SlotPlayer(0);
		if (player != NULL) {
			first = RaceProgress(player);
		}
		int best = 10000;   // a defect: no progress is above it, so this clip never plays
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
				playProfKClip(ePROFKCLIP_LEADS, player->charID, 0);
			}
			profKClipsPlayed[0] |= ePROFKFIRST_RACELEAD | ePROFKFIRST_RACETRAIL;
		}
	}

	// Second track: graffiti scores, tag counts and race positions
	if (transmissionActive == 0) {
		if ((profKModeSettings[3] & ePROFKANYONE_TAGSLEAD) && !(profKClipsPlayed[3] & ePROFKANYONE_TAGSLEAD)) {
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
				playProfKClipForTeam(ePROFKCLIP_LEADS, bestPlayer, 0);
				profKClipsPlayed[3] |= ePROFKANYONE_TAGSTRAIL | ePROFKANYONE_TAGSLEAD;
			}
		}
		if (transmissionActive == 0) {
			if ((profKModeSettings[3] & ePROFKANYONE_TAGSTRAIL) && !(profKClipsPlayed[3] & ePROFKANYONE_TAGSTRAIL)) {
				UINT lowest = 1000;
				int lowestPlayer = -1;
				for (UINT i = 0; i < 4; i++) {
					g_lpTagManager.getGraffitiWarsScore(i);   // a defect: the score is dropped, flagsLeft is compared
					if (lowest > flagsLeft) {
						lowest = flagsLeft;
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
					playProfKClipForTeam(ePROFKCLIP_TRAILS, lowestPlayer, 0);
					profKClipsPlayed[3] |= ePROFKANYONE_TAGSTRAIL | ePROFKANYONE_TAGSLEAD;
				}
			}
			if (transmissionActive == 0) {
				BOOL enabled = profKModeSettings[3] & ePROFKANYONE_FLAGSLEAD;
				if (enabled && !(profKClipsPlayed[3] & ePROFKANYONE_FLAGSLEAD)) {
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
						playProfKClipForTeam(ePROFKCLIP_LEADS, bestPlayer, 0);
						profKClipsPlayed[3] |= ePROFKANYONE_FLAGSTRAIL | ePROFKANYONE_FLAGSLEAD;
					}
				}
			}
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_FLAGSTRAIL) && !(profKClipsPlayed[3] & ePROFKANYONE_FLAGSTRAIL)) {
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
			playProfKClipForTeam(ePROFKCLIP_TRAILS, lowestPlayer, 0);
			profKClipsPlayed[3] |= ePROFKANYONE_FLAGSTRAIL | ePROFKANYONE_FLAGSLEAD;
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_RACELEAD) && !(profKClipsPlayed[3] & ePROFKANYONE_RACELEAD)) {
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
					playProfKClip(ePROFKCLIP_LEADS, player->charID, 0);
				}
			}
			profKClipsPlayed[3] |= ePROFKANYONE_RACETRAIL | ePROFKANYONE_RACELEAD;
		}
	}
	if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_RACETRAIL) && !(profKClipsPlayed[3] & ePROFKANYONE_RACETRAIL)) {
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
					playProfKClip(ePROFKCLIP_TRAILS, player->charID, 0);
				}
			}
			profKClipsPlayed[3] |= ePROFKANYONE_RACETRAIL | ePROFKANYONE_RACELEAD;
		}
	}
	if (transmissionActive == 0) {
		if ((profKModeSettings[3] & ePROFKANYONE_LASTMINUTE) && !(profKClipsPlayed[3] & ePROFKANYONE_LASTMINUTE) && m_dwOnscreenTimerFrames < 3600) {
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
				playProfKClipForTeam(ePROFKCLIP_HANGON, bestPlayer, 0);
			}
			profKClipsPlayed[3] |= ePROFKANYONE_LASTMINUTE;
		}
		if (transmissionActive == 0) {
			if ((profKModeSettings[3] & ePROFKANYONE_FIRSTLAPOVER) && !(profKClipsPlayed[3] & ePROFKANYONE_FIRSTLAPOVER)) {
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
						playProfKClip(ePROFKCLIP_FIRSTLAPOVER, player->charID, 0);
					}
					profKClipsPlayed[3] |= ePROFKANYONE_FIRSTLAPOVER;
				}
			}
			if (transmissionActive == 0 && (profKModeSettings[3] & ePROFKANYONE_LASTLAP) && !(profKClipsPlayed[3] & ePROFKANYONE_LASTLAP)) {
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
						playProfKClip(ePROFKCLIP_LASTLAP, player->charID, 0);
					}
					profKClipsPlayed[3] |= ePROFKANYONE_LASTLAP;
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

// Whether the team is in winningTeams (CollectTeams)
inline BOOL CMission::IsWinningTeam(UINT team) {
	UINT n = winningTeamCount;
	UINT k;
	for (k = 0; k < winningTeamCount; k++) {
		if (winningTeams[k] == team) {
			break;
		}
	}
	return k < n;
}

// The manager of the actions that missions make by key
inline CStageObjectManager * stageObjectManager() {
	return (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
}

// Address: 0x0004C1A0
// Waits for a button press (bits 1 or 4), deletes the child and goes on once it's gone
void CMission::WaitCanCatch() {
	BOOL pressed = FALSE;
	if (g_activeControllerInput.pressedButtonMask & (ePAD_A | ePAD_START)) {
		pressed = TRUE;
	}
	CActBase * child = g_lpActMan->GetAction(childActID);
	if (child != NULL) {
		if (pressed) {
			child->SetDelete(child);
			child->SetDeleteChild(child->m_lpChild);
		}
	} else {
		nextState = STATE_RESTART_WITH_NEW_PLAYER;
	}
}

// Address: 0x0004C200
// Cleans up child 0x12B1 of the mission manager, makes the stage object and frees the resource list
void CMission::CreateStage() {
	CMissionObjectManager * child = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
	if (child != NULL) {
		child->InitSingletons();
	}
	CStage * stage = new CStage(this, eACTID_NOTINDEXED, eACTFLAG_NONE, (StageBin *)stageFile);
	g_SaveData.ResetTimer(eTIMER_MISSION);
	SAFE_DELETE_ARRAY(resources);
}

// Address: 0x0004C2A0
// Drops the entry's cars, deletes its action and unlinks it
void CMission::RemoveCarSet(eACTID key) {
	CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (manager != NULL) {
		for (MissionCarSet * node = carSets; node != NULL; node = node->next) {
			if (node->key == (int)key) {
				manager->DeleteCarGroupCars(node->actID);
				CActBase * act = g_lpActMan->GetAction(node->actID);
				if (act != NULL) {
					act->SetDelete(act);
					act->SetDeleteChild(act->m_lpChild);
				}
				*node->ptrToNextOfPrev = node->next;
				if (node->next != NULL) {
					node->next->ptrToNextOfPrev = node->ptrToNextOfPrev;
				} else {
					carSetsTail = node->ptrToNextOfPrev;
				}
				delete node;
				return;
			}
		}
	}
}

// Address: 0x0004C350
// Drops the cars, the action and the node of every entry in the action list
void CMission::RemoveAllCarSets() {
	CStageObjectManager * manager = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	MissionCarSet * node = carSets;
	if (node != NULL) {
		do {
			MissionCarSet * next = node->next;
			if (manager != NULL) {
				manager->DeleteCarGroupCars(node->actID);
			}
			CActBase * act = g_lpActMan->GetAction(node->actID);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
			delete node;
			node = next;
		} while (node != NULL);
		carSets = node;
		carSetsTail = &carSets;
	} else {
		carSetsTail = &carSets;
		carSets = NULL;
	}
}

// Address: 0x0004C400
// Steps the three text slots: 0 transmissions, 1 the blocking command's text, 2 the show text list. When a text ends,
// its sequencing mode decides: 0 stops, 1 goes to the next command, 2 writes the flags and goes on, 3 writes the
// flags and stops. A following command of type 4 ends the list.
void CMission::UpdateScriptTexts() {
	if (showText1Ended != 0) {
		if (showText1Delay > 0) {
			showText1Delay--;
		} else {
			switch (showText1Sequencing) {
			case SEQUENCE_WRITE_NEXT:
				g_SaveData.WriteStateFlags(currentShowText1->header.writes.flags,
				                           currentShowText1->header.writes.count);
			case SEQUENCE_NEXT:
				currentShowText1 = currentShowText1 + 1;
				if (currentShowText1->args[11].i != SEQUENCE_STOP) {
					if (g_Language.Get() == eLANGUAGE_JA) {
						ShowTextMessage(eMESSAGEWINDOW_BOARD, currentShowText1->args[7].i, currentShowText1->args[8].i, currentShowText1->args[g_Language.Get()].s, 0);
					} else {
						ShowTextMessage(eMESSAGEWINDOW_BOARD, currentShowText1->args[7].i, currentShowText1->args[10].i, currentShowText1->args[g_Language.Get()].s, 0);
					}
					Cmd * cmd = currentShowText1;
					showText1Active = 1;
					showText1PageCountdown = showText1PageFrames = cmd->args[9].i;
					showText1Sequencing = cmd->args[11].i;
					showText1Delay = cmd->args[12].i;
					showText1Ended = 0;
					break;
				}
				g_SaveData.WriteStateFlags(currentShowText1->header.writes.flags, currentShowText1->header.writes.count);
				goto stop1;
			case SEQUENCE_WRITE_END:
				g_SaveData.WriteStateFlags(currentShowText1->header.writes.flags, currentShowText1->header.writes.count);
			case SEQUENCE_END:
			stop1:
				showText1Active = 0;
			default:
				showText1Ended = 0;
			}
		}
	} else if (showText1Active != 0) {
		switch (GetWindowState(eMESSAGEWINDOW_BOARD)) {
		case eWINDOWSTATE_WAITSLAST:
			if (showText1PageFrames > 0) {
				showText1PageFrames--;
			} else {
				TurnPage(eMESSAGEWINDOW_BOARD);
				showText1Ended = 1;
			}
			break;
		case eWINDOWSTATE_WAITS:
			if (showText1PageCountdown > 0) {
				showText1PageCountdown--;
			} else {
				TurnPage(eMESSAGEWINDOW_BOARD);
				showText1PageCountdown = showText1PageFrames;
			}
			break;
		case eWINDOWSTATE_NONE:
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
			case SEQUENCE_WRITE_NEXT:
				g_SaveData.WriteStateFlags(currentShowTransmission->header.writes.flags,
				                           currentShowTransmission->header.writes.count);
			case SEQUENCE_NEXT:
				currentShowTransmission = currentShowTransmission + 1;
				if (currentShowTransmission->args[11].i != SEQUENCE_STOP) {
					if (g_Language.Get() == eLANGUAGE_JA) {
						ShowTextMessage(eMESSAGEWINDOW_BALLOON, currentShowTransmission->args[7].i, currentShowTransmission->args[8].i, currentShowTransmission->args[g_Language.Get()].s, 0);
					} else {
						ShowTextMessage(eMESSAGEWINDOW_BALLOON, currentShowTransmission->args[7].i, currentShowTransmission->args[10].i, currentShowTransmission->args[g_Language.Get()].s, 0);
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
				g_SaveData.WriteStateFlags(currentShowTransmission->header.writes.flags, currentShowTransmission->header.writes.count);
				goto stop0;
			case SEQUENCE_WRITE_END:
				g_SaveData.WriteStateFlags(currentShowTransmission->header.writes.flags, currentShowTransmission->header.writes.count);
			case SEQUENCE_END:
			stop0:
				transmissionActive = 0;
			default:
			stopped:
				transmissionEnded = 0;
			}
		}
	} else if (transmissionActive != 0) {
		switch (GetWindowState(eMESSAGEWINDOW_BALLOON)) {
		case eWINDOWSTATE_WAITSLAST:
			if (transmissionPageFrames > 0) {
				transmissionPageFrames--;
			} else {
				TurnPage(eMESSAGEWINDOW_BALLOON);
				transmissionEnded = 1;
			}
			break;
		case eWINDOWSTATE_WAITS:
			if (transmissionPageCountdown > 0) {
				transmissionPageCountdown--;
			} else {
				TurnPage(eMESSAGEWINDOW_BALLOON);
				transmissionPageCountdown = transmissionPageFrames;
			}
			break;
		case eWINDOWSTATE_NONE:
			transmissionActive = 0;
			break;
		}
	}

	if (showTextEnded != 0) {
		if (showTextDelay > 0) {
			showTextDelay--;
			return;
		}
		switch (showTextSequencing) {
		case SEQUENCE_WRITE_NEXT:
			g_SaveData.WriteStateFlags(currentShowText->header.writes.flags,
			                           currentShowText->header.writes.count);
		case SEQUENCE_NEXT:
			currentShowText = currentShowText + 1;
			if (currentShowText->args[10].i != SEQUENCE_STOP) {
				if (g_Language.Get() == eLANGUAGE_JA) {
					ShowTextMessage(eMESSAGEWINDOW_CENTRE, 0, currentShowText->args[7].i, currentShowText->args[g_Language.Get()].s, 0);
				} else {
					ShowTextMessage(eMESSAGEWINDOW_CENTRE, 0, currentShowText->args[9].i, currentShowText->args[g_Language.Get()].s, 0);
				}
				Cmd * cmd = currentShowText;
				showTextActive = 1;
				showTextPageCountdown = showTextPageFrames = cmd->args[8].i;
				showTextSequencing = cmd->args[10].i;
				showTextDelay = cmd->args[11].i;
				showTextEnded = 0;
				return;
			}
			g_SaveData.WriteStateFlags(currentShowText->header.writes.flags, currentShowText->header.writes.count);
			goto stop2;
		case SEQUENCE_WRITE_END:
			g_SaveData.WriteStateFlags(currentShowText->header.writes.flags, currentShowText->header.writes.count);
		case SEQUENCE_END:
		stop2:
			showTextActive = 0;
		default:
			showTextEnded = 0;
		}
	} else if (showTextActive != 0) {
		switch (GetWindowState(eMESSAGEWINDOW_CENTRE)) {
		case eWINDOWSTATE_WAITSLAST:
			if (showTextPageFrames > 0) {
				showTextPageFrames--;
			} else {
				TurnPage(eMESSAGEWINDOW_CENTRE);
				showTextEnded = 1;
			}
			break;
		case eWINDOWSTATE_WAITS:
			if (showTextPageCountdown > 0) {
				showTextPageCountdown--;
			} else {
				TurnPage(eMESSAGEWINDOW_CENTRE);
				showTextPageCountdown = showTextPageFrames;
			}
			break;
		case eWINDOWSTATE_NONE:
			showTextActive = 0;
			break;
		}
	}
}

// Address: 0x0004C8E0
void CMission::ShowDisc(Cmd * cmd) {
	SetPlayerDisc(cmd->args, 1);
}

// Address: 0x0004C900
void CMission::HideDisc(Cmd * cmd) {
	SetPlayerDisc(cmd->args, 0);
}

// Address: 0x0004C920
void CMission::ShowScreenElement(Cmd * cmd) {
	SetScreenElement(cmd->args, 1);
}

// Address: 0x0004C940
void CMission::HideScreenElement(Cmd * cmd) {
	SetScreenElement(cmd->args, 0);
}

// Address: 0x0004C960
// Sets the mission's flags on the game and refreshes every player camera
void CMission::SetGameFlags() {
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONFLAGS1, bin->missionFlags[0]);
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL) {
				camera->ShowMissionParts();
			}
		}
	}
}

// Address: 0x0004C9C0
// SetGameFlags with the mission flags cleared
void __cdecl ClearGameFlags() {
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONFLAGS1, 0);
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
			if (camera != NULL) {
				camera->ShowMissionParts();
			}
		}
	}
}

// Address: 0x0004CA20
// Takes the pause screen options from the command (intro flag, marquee text, game type) and the map objects from the
// bin
void CMission::setPauseOptions(Cmd * args) {
	pauseOptions.missionKind = args->args[8].i;
	pauseOptions.pauseMarquee = args->args[g_Language.Get()].s;
	pauseOptions.lapCount = args->args[9].i;
	pauseOptions.unused_0x14 = args->args[10].i;
	pauseOptions.unused_0x18 = args->args[11].i;
	if (bin->mapObjects != NULL) {
		pauseOptions.mapObjects = bin->mapObjects;
		pauseOptions.mapObjectCnt = bin->mapObjectCount;
	}
}

// Address: 0x0004CA90
// Ranks the players of a race from 1 by laps, then section, then distance (lower is better). Dead players get the
// last living player's rank.
void CMission::RankRace() {
	UINT count = 0;
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (state->state != ePLAYERINPUT_DEAD) {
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
		for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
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
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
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
UINT CMission::EveryoneLostOrDead() {
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			if (state->controller != -1 && state->state != ePLAYERINPUT_DEAD && state->state != ePLAYERINPUT_LOST) {
				return 0;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				player->finishTime = m_dwOnscreenTimerFrames;
			}
		}
	}
	return 1;
}

// Address: 0x0004CCF0
// Counts the distinct teams of the living players. A dead player loses its rank and sees the menu overlay.
UINT CMission::CountTeams() {
	int seen[4];
	UINT count = 0;
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				if (state->state == ePLAYERINPUT_DEAD) {
					if (player->rank >= 0) {
						PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(state->cameraActID);
						if (camera != NULL) {
							ShowWindowMenu(camera->windowID, eENDMENU_GAMEOVER);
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
// Collects the distinct teams of the living players into winningTeams
void CMission::CollectTeams() {
	winningTeamCount = 0;
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && state->state != ePLAYERINPUT_DEAD) {
				UINT n = winningTeamCount;
				UINT k;
				for (k = 0; k < winningTeamCount; k++) {
					if (winningTeams[k] == player->team) {
						break;
					}
				}
				if (k >= n) {
					winningTeams[n] = player->team;
					winningTeamCount++;
				}
			}
		}
	}
}

// Address: 0x0004CE60
// Makes every living player dance
void CMission::PlayVictoryDances() {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && state->state != ePLAYERINPUT_DEAD) {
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
		for (UINT i = 0; i < bin->portalCount; i++) {
			if (portalsAllocated[i] != 0) {
				g_PortalManager.freePortal(portalsAllocated[i]);
			}
		}
		delete portalsAllocated;
		portalsAllocated = NULL;
	}
	if (planeRegionsAllocated != NULL) {
		for (UINT i = 0; i < bin->planeRegionCount; i++) {
			if (planeRegionsAllocated[i] != 0) {
				g_PlaneRegionManager.freePlaneRegion(planeRegionsAllocated[i]);
			}
		}
		delete planeRegionsAllocated;
		planeRegionsAllocated = NULL;
	}
	if (boxRegionListsAllocated != NULL) {
		for (UINT i = 0; i < bin->boxRegionListCount; i++) {
			if (boxRegionListsAllocated[i] != 0) {
				g_BoxRegionManager.freeBoxRegion((unsigned *)boxRegionListsAllocated[i]);
			}
		}
		delete boxRegionListsAllocated;
		boxRegionListsAllocated = NULL;
	}
	if (exitNameRegionsAllocated != NULL) {
		for (UINT i = 0; i < bin->exitNameRegionCount; i++) {
			if (exitNameRegionsAllocated[i] != 0) {
				g_ExitNameRegionManager.freeExitNameRegion(exitNameRegionsAllocated[i]);
			}
		}
		delete exitNameRegionsAllocated;
		exitNameRegionsAllocated = NULL;
	}
	if (racePathListsAllocated != NULL) {
		for (UINT i = 0; i < bin->racePathListCount; i++) {
			if (racePathListsAllocated[i] != 0) {
				g_RacePathManager.freeRacePath(racePathListsAllocated[i]);
			}
		}
		delete racePathListsAllocated;
		racePathListsAllocated = NULL;
	}
	if (cameraRegionsAllocated != NULL) {
		for (UINT i = 0; i < bin->cameraRegionCount; i++) {
			if (cameraRegionsAllocated[i] != 0) {
				g_CameraRegionManager.freeCameraRegion(cameraRegionsAllocated[i]);
			}
		}
		delete cameraRegionsAllocated;
		cameraRegionsAllocated = NULL;
	}
	if (deathWarpsAllocated != NULL) {
		for (UINT i = 0; i < bin->deathWarpCount; i++) {
			if (deathWarpsAllocated[i] != 0) {
				g_DeathWarpManager.freeDeathWarp(deathWarpsAllocated[i]);
			}
		}
		delete deathWarpsAllocated;
		deathWarpsAllocated = NULL;
	}
	if (teleportersAllocated != NULL) {
		for (UINT i = 0; i < bin->teleporterCount; i++) {
			if (teleportersAllocated[i] != 0) {
				g_TeleporterManager.freeTeleporter(teleportersAllocated[i]);
			}
		}
		delete teleportersAllocated;
		teleportersAllocated = NULL;
	}
	if (challengeRegionListsAllocated != NULL) {
		for (UINT i = 0; i < bin->challengeRegionListCount; i++) {
			if (challengeRegionListsAllocated[i] != 0) {
				g_ChallengeRegionManager.freeChallengeRegion(challengeRegionListsAllocated[i]);
			}
		}
		delete challengeRegionListsAllocated;
		challengeRegionListsAllocated = NULL;
	}
	if (enemyGroupListsAllocated != NULL) {
		for (UINT i = 0; i < bin->enemyGroupListCount; i++) {
			if (enemyGroupListsAllocated[i].items != NULL) {
				delete[] enemyGroupListsAllocated[i].items;
			}
		}
		delete enemyGroupListsAllocated;
		enemyGroupListsAllocated = NULL;
	}
	if (objectListsAllocated != NULL) {
		for (UINT i = 0; i < bin->objectListCount; i++) {
			UINT k = 0;
			if (objectListsAllocated[i].items != NULL) {
				for (; k < objectListsAllocated[i].count; k++) {
					CActBase * act = g_lpActMan->GetAction(objectListsAllocated[i].items[k]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete[] objectListsAllocated[i].items;
			}
		}
		delete objectListsAllocated;
		objectListsAllocated = NULL;
	}
	if (stationaryCarsListsAllocated != NULL) {
		for (UINT i = 0; i < bin->stationaryCarsListCount; i++) {
			UINT k = 0;
			if (stationaryCarsListsAllocated[i].items != NULL) {
				for (; k < stationaryCarsListsAllocated[i].count; k++) {
					CActBase * act = g_lpActMan->GetAction(stationaryCarsListsAllocated[i].items[k]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete[] stationaryCarsListsAllocated[i].items;
			}
		}
		delete stationaryCarsListsAllocated;
		stationaryCarsListsAllocated = NULL;
	}
	SAFE_DELETE(pickupListsAllocated);
	SAFE_DELETE(graffitiSoulsAllocated);
	SAFE_DELETE(tagListActIDs);
	SAFE_DELETE(talkCharactersAllocated);
	SAFE_DELETE(pedestrianListsAllocated);
	SAFE_DELETE(mysteryTapesAllocated);
	if (showText1Active != 0) {
		EndWindow(eMESSAGEWINDOW_BOARD);
	}
	if (transmissionActive != 0) {
		EndWindow(eMESSAGEWINDOW_BALLOON);
	}
	if (showTextActive != 0) {
		EndWindow(eMESSAGEWINDOW_CENTRE);
	}
	RemoveAllCarSets();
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
			out->extraDefeated = 0;
		}
		for (UINT i = 0; i < 4; i++) {
			for (UINT j = 0; j < 8; j++) {
				out->itemWeightsWithCamera[i][j] = bin->playerItemWeights[i * 8 + j];
				out->itemWeightsWithoutCamera[i][j] = bin->playerItemWeights[32 + i * 8 + j];
			}
		}
		out->pauseOptions = &pauseOptions;
	}
}

// Address: 0x0004D5F0
// Fills buf with unlocked characters in charIds order: five going up from the first player's character, then the four
// before it going down. Returns how many distinct ones.
UINT CMission::CollectNearbyCharacters(ePLAYERCHARID * buf) {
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
void CMission::DeleteOtherPlayers() {
	for (UINT i = 1; i < 4; i++) {
		CActBase * state = g_lpActMan->GetAction((eACTID)(i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			state->SetDelete(state);
			state->SetDeleteChild(state->m_lpChild);
		}
	}
}

// Address: 0x0004D790
// Whether any bit of mask is set in the player's setting. FALSE during a transmission.
int CMission::IsProfKSettingOn(int index, UINT mask) {
	if (transmissionActive == 0 && (profKModeSettings[index] & mask) != 0) {
		return 1;
	}
	return 0;
}

// Address: 0x0004D7C0
// Plays a ProfK clip as the character of the controller's player
void CMission::playProfKClipForPlayer(UINT clipID, UINT playerID, UINT flagsLeft) {
	if (playerID != 0xFFFFFFFF) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(playerID + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				playProfKClip(clipID, player->charID, flagsLeft);
			}
		}
	}
}

// Address: 0x0004D810
// Plays a ProfK clip as the character of the first player on team team
void CMission::playProfKClipForTeam(UINT clipID, int team, UINT flagsLeft) {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL && player->team == team) {
				playProfKClip(clipID, player->charID, flagsLeft);
				return;
			}
		}
	}
}

// Address: 0x0004D880
void CMission::SkipPlayerInputs() {
	g_lpActMan->DrawSkip();
	for (int id = eACTID_PLAYERINPUT_MIN; id <= eACTID_PLAYERINPUT_MAX; id++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)id);
		if (state != NULL) {
			state->SkipInput();
		}
	}
	inputsSkipped = 1;
}

inline CResourceManager::CResourceManager() {
	m_lpFront = 0;
	m_lpBack = &m_lpFront;
}

inline CResourceManager::~CResourceManager() {
	FreeAllResources();
}

// Address: 0x0004D8C0
inline void CResourceManager::RegisterResource(eFILETYPE resType, DWORD dwResId) {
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
void CResourceManager::FreeResource(eFILETYPE resType, DWORD dwResId) {
	ResourceNode * node = m_lpFront;
	if (node != NULL) {
		while (node->resType != resType || node->dwResId != dwResId) {
			node = node->lpNext;
			if (node == NULL) {
				return;
			}
		}
		FileFree(node->resType, node->dwResId);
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
		eFILETYPE type = node->resType;
		ResourceNode * next = node->lpNext;
		switch ((UINT)type) {
		case eFILETYPE_MISSIONBIN:
		case eFILETYPE_STAGE1:
		case eFILETYPE_STAGE2:
		case eFILETYPE_MISSIONDAT:
			break;
		case eFILETYPE_PLAYER: {
			UINT k;
			for (k = 0; k < count; k++) {
				if (lpResources[k].resType == eFILETYPE_PLAYER && lpResources[k].dwResId == node->dwResId) {
					break;
				}
			}
			if (k < count) {
				break;
			}
			for (k = 0; k < count; k++) {
				if (lpResources[k].resType == eFILETYPE_CURRENT_PLAYER) {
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
				FreeResource(eFILETYPE_PLAYER, node->dwResId);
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
		FileFree(node->resType, node->dwResId);
		delete node;
		node = next;
	}
	m_lpBack = &m_lpFront;
	m_lpFront = NULL;
}

// Address: 0x0004DAE0
// Frees the loaded characters that aren't in keepIds
void CResourceManager::FreeOtherCharacters(UINT * keepIds, UINT idCount) {
	ResourceNode * node = m_lpFront;
	while (node != NULL) {
		ResourceNode * next = node->lpNext;
		if (node->resType == eFILETYPE_PLAYER) {
			UINT k;
			for (k = 0; k < idCount; k++) {
				if (node->dwResId == keepIds[k]) {
					break;
				}
			}
			if (k >= idCount) {
				FreeResource(eFILETYPE_PLAYER, node->dwResId);
			}
		}
		node = next;
	}
}

// Address: 0x0004E930
// Creates the mission (action 9) under the mission manager and stores its id there
void __cdecl MissionCreate(UINT chapter, UINT idDigits34, BOOL loadOnly) {
	CMissionManager * mgr = (CMissionManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (mgr != NULL) {
		new CMission(mgr, eACTID_MISSION, eACTFLAG_NONE, chapter, idDigits34, loadOnly);
		mgr->missionActID = eACTID_MISSION;
	}
}

// Address: 0x0004E9B0
// MissionCreate for the next mission (action 0xA)
void __cdecl createNextMission(UINT chapter, UINT mssnDigits34, BOOL loadOnly) {
	CMissionManager * mgr = (CMissionManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (mgr != NULL) {
		new CMission(mgr, eACTID_NEXTMISSION, eACTFLAG_NONE, chapter, mssnDigits34, loadOnly);
		mgr->missionActID = eACTID_NEXTMISSION;
	}
}

// Address: 0x0004EA30
// Whether the first two setup steps are done
BOOL IsMissionLoaded() {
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
UINT GetMissionEffects() {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	UINT flags = 0xFFFFFFFF;
	if (mission != NULL) {
		flags = ~mission->bin->missionFlags[4];
	}
	return flags;
}

// Address: 0x0004EAA0
// Texture stage key for a draw kind: 0x100 for 0, 0x101 for 1, else -1.
int TextureKeyForKind(int kind) {
	switch (kind) {
	case eTEXTUREKIND_CHARACTER:
		return 0x100;
	case eTEXTUREKIND_STAGE:
		return 0x101;
	}
	return -1;
}

// Address: 0x0004EAC0
void SetStageAnimGroup(int animGroup) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->stageFile != NULL) {
		((StageBin *)mission->stageFile)->SetAnimGroup(animGroup);
	}
}

// Address: 0x0004EAF0
// Resets the per-controller and per-player globals, the stamina globals and the saved can count
void __cdecl ResetPlayerGlobals() {
	for (UINT i = 0; i < 32; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SPAWNPOSINDEX_BASE + i), i);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CONTROLLER_BASE + i), (DWORD)-1);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CAMERAANIMATION_BASE + i), (DWORD)-1);
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_TEAM_BASE + i), 0);
	}
	for (UINT i = 0; i < 32; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_STAMINA_BASE + i), (DWORD)-1);
	}
	g_lpActMan->SetGlobal(eGLOBAL_SAVEDCANCOUNT, 0);
}

// Address: 0x0004EB80
// Whether any bit of mask is set in profKModeSettings[index] (a dword index). FALSE during a transmission.
BOOL testProfKMode(UINT index, UINT mask) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->transmissionActive == 0 && (mission->profKModeSettings[index] & mask)) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0004EBC0
// Finds the first player in the default state who pressed button 1 on a connected pad, and stores its controller
// index
BOOL FindPressedController(UINT * out) {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL && state->controller != -1 && state->state == ePLAYERINPUT_PAD
			&& (g_inputs[state->controller].pressedButtonMask & ePAD_START) && g_inputs[state->controller].connected != 0) {
			*out = state->controller;
			if (*out == 4) {
				*out = g_activeController;
			}
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0004EC30
// Finds the first player whose pad is disconnected in a state the mission can wait in (0, 7, or 0xB if the bin allows
// several controllers), and stores its controller index
BOOL __cdecl FindUnpluggedController(UINT * out) {
	for (UINT i = 0; i < 4; i++) {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL && state->controller != -1) {
			CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
			if (mission != NULL
				&& (state->state == ePLAYERINPUT_PAD || state->state == ePLAYERINPUT_TALK || (state->state == ePLAYERINPUT_DEAD && mission->bin->multipleControllers != 0))
				&& g_inputs[state->controller].connected == 0) {
				*out = state->controller;
				if (*out == 4) {
					*out = g_activeController;
				}
				return TRUE;
			}
		}
	}
	return FALSE;
}

// The key editor's fields, at offset 0x44 in the manager
struct MissionKeyRecorderFields {
	UINT   step;       // 0x44
	BOOL   titleFileLoaded;       // 0x48, the destructor frees the title file
	BOOL   resetPlayerGlobals; // 0x4C
	DWORD  missionActID;
	UINT   highlightedPlayer;     // 0x54
	UINT   decrementHeldFrames;   // 0x58, frames the left/right key has been held
	UINT   incrementHeldFrames;   // 0x5C
	UINT   keyStringIndices[4];   // 0x60
	UINT   keyNumbers[4];      // 0x70
	DWORD  keyRecorded[4];
	void * playerBlocks[4];           // per-player allocations
	DWORD  keyRecordSizes[4];
};

// Pad input of the key editor (steps 0xB and 0x11): left and right (0x1000, 0x2000) pick the player, 0x4000 and
// 0x8000 step the key number down and up (0..99), repeating every frame after 15 frames
static inline void MoveKeyHighlight(CMissionManager * mgr) {
	if ((g_activeControllerInput.pressedButtonMask & ePAD_UP) != 0 && mgr->highlightedPlayer > 0) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer--;
	}
	if ((g_activeControllerInput.pressedButtonMask & ePAD_DOWN) != 0 && mgr->highlightedPlayer < 3) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer++;
	}
}

static inline void MoveKeyHighlight(MissionKeyRecorderFields * mgr) {
	if ((g_activeControllerInput.pressedButtonMask & ePAD_UP) != 0 && mgr->highlightedPlayer > 0) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer--;
	}
	if ((g_activeControllerInput.pressedButtonMask & ePAD_DOWN) != 0 && mgr->highlightedPlayer < 3) {
		mgr->decrementHeldFrames = 0;
		mgr->incrementHeldFrames = 0;
		mgr->highlightedPlayer++;
	}
}

#define EDIT_KEY_NUMBER(mgr, index, active) \
	do { \
		UINT player = (index); \
		if ((active) && mgr->highlightedPlayer == player) { \
			if ((g_activeControllerInput.heldButtonMask & ePAD_LEFT) != 0) { \
				if ((mgr->decrementHeldFrames > 15 || (g_activeControllerInput.pressedButtonMask & ePAD_LEFT) != 0) \
					&& mgr->keyNumbers[player] > 0) { \
					mgr->keyNumbers[player]--; \
				} \
				mgr->decrementHeldFrames++; \
			} else { \
				mgr->decrementHeldFrames = 0; \
			} \
			if ((g_activeControllerInput.heldButtonMask & ePAD_RIGHT) != 0) { \
				if ((mgr->incrementHeldFrames > 15 || (g_activeControllerInput.pressedButtonMask & ePAD_RIGHT) != 0) \
					&& mgr->keyNumbers[player] < 99) { \
					mgr->keyNumbers[player]++; \
				} \
				mgr->incrementHeldFrames++; \
			} else { \
				mgr->incrementHeldFrames = 0; \
			} \
		} \
	} while (0)

// Ends the manager with its children.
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
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_DRAWAFTERCAMERAS);
	this->resetPlayerGlobals = 0;
	new CPlayerSlots(this, eACTID_PLAYERSLOTS, eFLAGLIST_MISSION);
	new CLightingAction(this, eACTID_LIGHTINGACTION, eACTFLAG_NONE);
	new CEffectManager(this, eACTID_EFFECTMANAGER, eACTFLAG_AFTERSORTED1, 1);
	new CMessageWindowManager(this, eACTID_MESSAGEWINDOWMANAGER,
		(eACTFLAG)(eACTFLAG_DRAWLAST | eACTFLAG_NODRAWLIST | eACTFLAG_CAMERA));
	new CMissionOverlay(this, eACTID_MISSIONOVERLAY,
		(eACTFLAG)(eACTFLAG_DRAWLAST | eACTFLAG_NODRAWLIST | eACTFLAG_CAMERA));
	new CMissionObjectManager(this, eACTID_MISSIONOBJECTMANAGER, eACTFLAG_NONE);
	new CStageSoundQueue(this, eACTID_STAGESOUNDQUEUE, eACTFLAG_NONE);
	new CSoundSources(this, eACTID_SOUNDSOURCES, eACTFLAG_NONE);
	this->missionActID = eACTID_MISSION;
	switch (g_lpActMan->GetGlobal(eGLOBAL_MISSIONMODE)) {
	case eMISSIONMODE_GAME:
		this->step = STEP_LOAD_FIRST_MISSION;
		break;
	case eMISSIONMODE_DEMO:
		this->step = STEP_QUEUE_TITLE_FILE;
		break;
	case eMISSIONMODE_KEYRECORDER:
		this->step = STEP_START_KEY_RECORDER;
		break;
	}
	this->titleFileLoaded = 0;
	for (UINT i = 0; i < 4; i++) {
		this->playerBlocks[i] = NULL;
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_KEYRECORD_BASE + i), 0);
	}
}

// Address: 0x0004EF00
// Frees the per-player allocations and the title file.
CMissionManager::~CMissionManager() {
	for (UINT i = 0; i < 4; i++) {
		if (this->playerBlocks[i] != NULL) {
			VirtualFree(this->playerBlocks[i], 0, MEM_RELEASE);
		}
	}
	if (this->titleFileLoaded != 0) {
		FileFree(eFILETYPE_TITLE, 0);
	}
}

// The steps of the manager, defined behind their functions
extern void (__fastcall * stepTable[CMissionManager::STEP_NUM])(CMissionManager *);

// Address: 0x0004EF90
// Runs the current step
void CMissionManager::Exec0Default() {
	UINT index = step;
	if (index < STEP_NUM) {
		stepTable[index](this);
	}
}

// Address: 0x0004EFA0
// Step 0: starts loading the first mission.
void __fastcall missionSteps::loadFirstMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
	if (g_lpActMan->GetGlobal(eGLOBAL_ISENDING) != 0) {
		g_lpProgress->Show(1, 0);
		mgr->step = CMissionManager::STEP_FINISH_MISSION_LOAD;
		return;
	}
	g_lpProgress->Show(0, 1);
	mgr->step = CMissionManager::STEP_FINISH_MISSION_LOAD;
}

// Address: 0x00055590
// Step 1: once the mission has loaded, finishes the setup and removes the loading screen
void __fastcall missionSteps::finishMissionLoad(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		if (mgr->resetPlayerGlobals != 0) {
			ResetPlayerGlobals();
			mgr->resetPlayerGlobals = 0;
		}
		mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		if (mission != NULL && mission->setupProgress >= 2) {
			mission->setupFromBin(0);
			mgr->missionActID = eACTID_MISSION;
			mgr->step = CMissionManager::STEP_RUN_MISSION;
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
	mgr->step = CMissionManager::STEP_FINISH_NEXT_MISSION_LOAD;
}

// Address: 0x0004F060
// Step 4: once the old mission is gone, shows the loading screen.
void __fastcall missionSteps::waitOldMissionGone(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	if (g_lpActMan->GetAction(eACTID_MISSION) == NULL) {
		if (g_lpActMan->GetGlobal(eGLOBAL_NOLOADINGSCREEN) != 0) {
			g_lpProgress->Show(1, 0);
			mgr->step = CMissionManager::STEP_WAIT_NEXT_MISSION_LOAD;
			return;
		}
		g_lpProgress->Show(0, 1);
		mgr->step = CMissionManager::STEP_WAIT_NEXT_MISSION_LOAD;
	}
}

// Address: 0x0004F0B0
// Step 5: waits for the new mission to finish loading.
void __fastcall missionSteps::waitNextMissionLoad(CMissionManager * manager) {
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_NEXTMISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		manager->step = CMissionManager::STEP_SWAP_IN_NEXT_MISSION;
	}
}

// Address: 0x00055600
// Step 6: replaces the old mission with the next one
void __fastcall missionSteps::swapInNextMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	g_lpActMan->SwapActID(eACTID_MISSION, eACTID_NEXTMISSION);
	if (mgr->resetPlayerGlobals != 0) {
		ResetPlayerGlobals();
		mgr->resetPlayerGlobals = 0;
	}
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		mission->setupFromBin(0);
		mgr->missionActID = eACTID_MISSION;
		mgr->step = CMissionManager::STEP_RUN_MISSION;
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
			mgr->step = CMissionManager::STEP_WAIT_OLD_MISSION_GONE;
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
	if (digits == eMISSIONNO_CHAPTERSTART) {
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
		g_ResourceManager.FreeAllResources();
		mgr->step = CMissionManager::STEP_QUEUE_PRESSOR_TEXTURE;
		return;
	}
	mgr->step = CMissionManager::STEP_LOAD_NEXT_MISSION;
}

// Address: 0x0004F180
// Step 8: queues the pressor texture file once nothing is being read
void __fastcall missionSteps::queuePressorTexture(CMissionManager * manager) {
	if (!IsReadPending()) {
		if (FileQueue(eFILETYPE_MARKPRESSORTEX, 2)) {
			manager->step = CMissionManager::STEP_WAIT_PRESSOR_TEXTURE;
			g_lpProgress->Show(0, 1);
		}
	}
}

// Address: 0x0004F1C0
// Step 9: waits for the pressor texture file.
void __fastcall missionSteps::waitPressorTexture(CMissionManager * manager) {
	if (FileCheck(eFILETYPE_MARKPRESSORTEX, 2)) {
		manager->step = CMissionManager::STEP_LOAD_NEXT_MISSION;
	}
}

// Address: 0x0004F1E0
// Step 0xA (debug key editor, apparently unused): starts on the four players' characters
void __fastcall missionSteps::startKeyRecorder(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	mgr->keyStringIndices[0] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1) + 1;
	mgr->keyStringIndices[1] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P2) + 1;
	mgr->keyStringIndices[2] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P3) + 1;
	mgr->keyStringIndices[3] = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P4) + 1;
	mgr->keyNumbers[0] = 0;
	mgr->keyNumbers[1] = 0;
	mgr->keyNumbers[2] = 0;
	mgr->keyNumbers[3] = 0;
	mgr->highlightedPlayer = 0;
	mgr->decrementHeldFrames = 0;
	mgr->incrementHeldFrames = 0;
	mgr->step = CMissionManager::STEP_RUN_KEY_RECORDER_MENU;
}

// Address: 0x0004F250
// Step 0xB (debug key editor, apparently unused): the pad picks a player and the number of its key file
// (D:\KeyNN.dat). The third button loads the four files into the globals and goes to step 0xC. If one is missing,
// frees them all and stays here.
void __fastcall missionSteps::runKeyRecorderMenu(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	MoveKeyHighlight(mgr);
	EDIT_KEY_NUMBER(mgr, 0, mgr->keyStringIndices[0] > 0);
	EDIT_KEY_NUMBER(mgr, 1, mgr->keyStringIndices[1] > 0);
	EDIT_KEY_NUMBER(mgr, 2, mgr->keyStringIndices[2] > 0);
	EDIT_KEY_NUMBER(mgr, 3, mgr->keyStringIndices[3] > 0);
	if ((g_activeControllerInput.pressedButtonMask & ePAD_A) != 0) {
		BOOL failed = FALSE;
		for (UINT i = 0; i < 4; i++) {
			if (mgr->keyStringIndices[i] > 0) {
				if (mgr->keyNumbers[i] > 0) {
					char path[260];
					wsprintf(path, "D:\\Key%02d.dat", mgr->keyNumbers[i]);
					HANDLE file = CreateFile(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
					if (file != INVALID_HANDLE_VALUE) {
						DWORD sizeHigh;
						DWORD size = GetFileSize(file, &sizeHigh);
						// The file is a PlayerRecordDisc followed by its input stream. In memory the stream follows
						// the converted record.
						UINT streamSize = size > sizeof(PlayerRecordDisc) ? size - sizeof(PlayerRecordDisc) : 0;
						PlayerStart * block = (PlayerStart *)VirtualAlloc(NULL, sizeof(PlayerStart) + streamSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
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
					g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_KEYRECORD_BASE + i), mgr->playerBlocks[i]);
				} else {
					g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_KEYRECORD_BASE + i), 0);
				}
			}
		}
		if (failed) {
			for (UINT i = 0; i < 4; i++) {
				SAFE_FREE(mgr->playerBlocks[i]);
			}
			return;
		}
		mgr->step = CMissionManager::STEP_CREATE_KEY_RECORDER_MISSION;
	}
}

// Address: 0x0004F570
// Step 0xC: creates the mission once the key files are in.
void __fastcall missionSteps::createKeyRecorderMission(CMissionManager * manager) {
	MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
	manager->step = CMissionManager::STEP_FINISH_KEY_RECORDER_MISSION;
}

// Address: 0x00055670
// Step 0xD
void __fastcall missionSteps::finishKeyRecorderMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL && mission->setupProgress >= 2) {
		if (mgr->resetPlayerGlobals != 0) {
			ResetPlayerGlobals();
			mgr->resetPlayerGlobals = 0;
		}
		mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		if (mission != NULL && mission->setupProgress >= 2) {
			mission->setupFromBin(0);
			mgr->missionActID = eACTID_MISSION;
			mgr->step = CMissionManager::STEP_START_KEY_RECORDER_MISSION;
		}
	}
}

// Address: 0x000556D0
// Step 0xE: if no mission exists, copies each active player's block into the globals and creates the mission
void __fastcall missionSteps::startKeyRecorderMission(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	if (g_lpActMan->GetAction(eACTID_MISSION) == NULL) {
		for (UINT i = 0; i < 4; i++) {
			g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_SPAWNPOSINDEX_BASE + i), 0xFFFFFFFF);
		}
		CPlayerSlots * child =
			(CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		for (UINT i = 0; i < 4; i++) {
			if (mgr->keyStringIndices[i] > 0) {
				if (mgr->keyNumbers[i] == 0) {
					PlayerStart * block =
						(PlayerStart *)VirtualAlloc(NULL, sizeof(PlayerStart) + 0x20000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
					mgr->playerBlocks[i] = block;
					*block = child->perPlayer[i];
					block->state = ePLAYERINPUT_RECORD;
					block->recordOffset = 0;
					block->inputRecord = PlayerRecordStream(block);
					block->path = NULL;
				}
				g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_KEYRECORD_BASE + i), mgr->playerBlocks[i]);
			}
		}
		g_lpActMan->SetGlobal(eGLOBAL_MISSIONMODE, eMISSIONMODE_KEYRECORDERMISSION);
		MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
		CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
		if (mission != NULL) {
			mission->setupFromBin(1);
		}
		mgr->step = CMissionManager::STEP_WAIT_KEY_RECORDER_MISSION_END;
	}
}

// Address: 0x0004F5B0
// Step 0xF: waits for the mission to end.
void __fastcall missionSteps::waitKeyRecorderMissionEnd(CMissionManager * manager) {
	if (g_lpActMan->GetAction(eACTID_MISSION) == NULL) {
		manager->step = CMissionManager::STEP_PREPARE_KEY_SAVE;
	}
}

// Address: 0x0004F5D0
// Step 0x10: once the mission is gone, marks the players that can be saved (a character set and no key file loaded),
// points their saved range at child 0xB's block, restarts the block (state 1, offset 0x34) and removes the manager's
// first child
void __fastcall missionSteps::prepareKeySave(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	for (UINT i = 0; i < 4; i++) {
		if (mgr->keyStringIndices[i] <= 0 || mgr->keyNumbers[i] != 0) {
			mgr->keyRecorded[i] = 0;
		} else {
			mgr->keyRecorded[i] = 1;
		}
	}
	CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
	for (UINT i = 0; i < 4; i++) {
		if (mgr->keyRecorded[i] != 0) {
			mgr->keyRecordSizes[i] = child->perPlayer[i].recordOffset + 2 * sizeof(InputRecord);
			PlayerStart * block = (PlayerStart *)mgr->playerBlocks[i];
			block->state = ePLAYERINPUT_REPLAY;
			block->recordOffset = 0;
			block->inputRecord = NULL;
		} else {
			mgr->keyRecordSizes[i] = 0;
		}
	}
	CActBase * first = mgr->m_lpChild;
	first->SetDeleteChild(first);
	mgr->highlightedPlayer = 0;
	mgr->decrementHeldFrames = 0;
	mgr->incrementHeldFrames = 0;
	mgr->step = CMissionManager::STEP_RUN_KEY_SAVE;
}

// Address: 0x0004F670
// Step 0x11: the key editor again, for the players marked in step 0x10. The third button writes each one's data to
// D:\KeyNN.dat and ends the manager.
void __fastcall missionSteps::runKeySave(CMissionManager * manager) {
	// a view of the fields alone: through the manager itself, DeleteManager's test for NULL would go
	MissionKeyRecorderFields * mgr = (MissionKeyRecorderFields *)((BYTE *)manager + sizeof(CActBase));
	MoveKeyHighlight(mgr);
	EDIT_KEY_NUMBER(mgr, 0, mgr->keyRecorded[0] != 0);
	EDIT_KEY_NUMBER(mgr, 1, mgr->keyRecorded[1] != 0);
	EDIT_KEY_NUMBER(mgr, 2, mgr->keyRecorded[2] != 0);
	EDIT_KEY_NUMBER(mgr, 3, mgr->keyRecorded[3] != 0);
	if ((g_activeControllerInput.pressedButtonMask & ePAD_A) != 0) {
		for (UINT i = 0; i < 4; i++) {
			if (mgr->keyRecorded[i] != 0 && mgr->keyNumbers[i] > 0) {
				char path[260];
				wsprintf(path, "D:\\Key%02d.dat", mgr->keyNumbers[i]);
				HANDLE file = CreateFile(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
				if (file != INVALID_HANDLE_VALUE) {
					DWORD bytesWritten;
					// The file is a PlayerRecordDisc, then the stream
					PlayerRecordDisc disc;
					WidePlayerRecordDisc(&disc, (PlayerStart *)mgr->playerBlocks[i]);
					WriteFile(file, &disc, sizeof(disc), &bytesWritten, NULL);
					WriteFile(file, PlayerRecordStream((PlayerStart *)mgr->playerBlocks[i]), mgr->keyRecordSizes[i], &bytesWritten, NULL);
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
		manager->step = CMissionManager::STEP_START_TITLE_DEMO;
	}
}

// Address: 0x0004F900
// Step 0x13: when the title file has loaded, starts the demo.
void __fastcall missionSteps::startTitleDemo(CMissionManager * manager) {
	CMissionManager * mgr = manager;
	if (FileCheck(eFILETYPE_TITLE, 0)) {
		mgr->titleFileLoaded = 1;
		new CPlayDemo(manager, eACTID_PLAYDEMO, eACTFLAG_NONE, 0);
		mgr->step = CMissionManager::STEP_END_TITLE_DEMO;
	}
}

// Address: 0x0004F970
// Step 0x14: ends the manager when the demo is over.
void __fastcall missionSteps::endTitleDemo(CMissionManager * manager) {
	if (g_lpActMan->GetAction(eACTID_PLAYDEMO) == NULL && manager != NULL) {
		manager->SetDelete(manager);
		manager->SetDeleteChild(manager->m_lpChild);
	}
}

// Address: 0x0004F9A0
// Key editor display (steps 0xB and 0x11): each player's key data and key number
void CMissionManager::DrawListDefault(unsigned phase) {
	CMissionManager * mgr = this;
	char buf[1024];
	switch (mgr->step) {
	case STEP_RUN_KEY_SAVE: {
		UINT player = 0;
		UINT y = 120;
		do {
			g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFFFF);
			wsprintf(buf, "Player %d", player);
			g_lpTimesNewRoman->drawFormat(160, y, buf);
			if (mgr->highlightedPlayer == player) {
				g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFF00);
			} else {
				g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFFFF);
			}
			if (mgr->keyRecorded[player] != 0) {
				if (mgr->keyNumbers[player] != 0) {
					wsprintf(buf, "Key%02d", mgr->keyNumbers[player]);
				} else {
					wsprintf(buf, "Cancel");
				}
			} else {
				wsprintf(buf, "Disable");
			}
			g_lpTimesNewRoman->drawFormat(400, y, buf);
			y += 20;
			player++;
		} while (y < 200);
		g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFFFF);
		break;
	}
	case STEP_RUN_KEY_RECORDER_MENU: {
		UINT player = 0;
		UINT y = 120;
		do {
			g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFFFF);
			wsprintf(buf, "Player %d", player);
			g_lpTimesNewRoman->drawFormat(160, y, buf);
			if (mgr->highlightedPlayer == player) {
				g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFF00);
			} else {
				g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFFFF);
			}
			if (mgr->keyStringIndices[player] > 0) {
				if (mgr->keyNumbers[player] != 0) {
					wsprintf(buf, "Key Data(%s) %d", keyStrings[mgr->keyStringIndices[player]], mgr->keyNumbers[player]);
				} else {
					wsprintf(buf, "Get Key Data(%s)", keyStrings[mgr->keyStringIndices[player]]);
				}
			} else {
				wsprintf(buf, "Nothing");
			}
			g_lpTimesNewRoman->drawFormat(400, y, buf);
			y += 20;
			player++;
		} while (y < 200);
		g_lpTimesNewRoman->SetScaleAndColour(0x14, 0xFFFFFFFF);
		break;
	}
	}
}

// Address: 0x00058240
// Lists the unlocked characters among the previews and starts at player 1's.
inline CCharacterSelect::CCharacterSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CharPreviewList * charPreviewList, Coordinates * coords, Route * playerPaths1, Route * playerPaths2, Route * playerPaths3)
	: CActBase(lpParent, ActID, ActFlag) {
	charPreviews = charPreviewList;
	this->coords = coords;
	playerPaths[0] = playerPaths1;
	playerPaths[1] = playerPaths2;
	playerPaths[2] = playerPaths3;
	charCount = 0;
	UINT i;
	for (i = 0; i < charPreviews->count; i++) {
		if (g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)charPreviews->previews[i].charId)) {
			charCount++;
		}
	}
	previewIndices = new UINT[charCount];
	UINT n = 0;
	for (i = 0; i < charPreviews->count; i++) {
		if (g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)charPreviews->previews[i].charId)) {
			previewIndices[n++] = i;
		}
	}
	pathIndices = new int[charCount];
	for (i = 0; i < charCount; i++) {
		pathIndices[i] = -1;
	}
	playerSlots = new int[charCount];
	nextPlayerSlots = new int[charCount];
	for (i = 0; i < charCount; i++) {
		playerSlots[i] = -1;
		nextPlayerSlots[i] = -1;
	}
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
	for (highlightedSlot = 0; highlightedSlot < charCount; highlightedSlot++) {
		if (charPreviews->previews[previewIndices[highlightedSlot]].charId == charId) {
			break;
		}
	}
	if (highlightedSlot >= charCount) {
		highlightedSlot = 0;
	}
	RebuildSlotTables(highlightedSlot);
	g_lpActMan->SetGlobal(eGLOBAL_CHARACTERLOADING, 0);
	loadStep = LOAD_IDLE;
}

// Address: 0x0004FBC0
// Frees the selection tables.
CCharacterSelect::~CCharacterSelect() {
	delete[] previewIndices;
	delete[] playerSlots;
	delete[] nextPlayerSlots;
	delete[] pathIndices;
}

// Address: 0x00058480
// Steps 0 to 3: follows the highlighted character and loads the missing character files one at a time. Global 0x1AD
// is 1 while the new previews load.
void CCharacterSelect::Exec0Default() {
	switch (loadStep) {
	case LOAD_IDLE: {
		UINT selected = FindSelectedSlot();
		if (highlightedSlot != selected) {
			highlightedSlot = selected;
			RebuildSlotTables(selected);
			if (!IsCharResourcesLoaded(highlightedSlot)) {
				loadStep = LOAD_START;
				g_lpActMan->SetGlobal(eGLOBAL_CHARACTERLOADING, 1);
			}
		}
		break;
	}
	case LOAD_START:
		FreeCharsOutsideWindow(highlightedSlot);
		pendingCount = CollectPendingChars(highlightedSlot);
		pendingIndex = 0;
		loadStep = LOAD_NEXT;
		break;
	case LOAD_NEXT:
		if (pendingIndex < pendingCount) {
			if (!IsReadPending() && FileQueue(eFILETYPE_PLAYER, pendingChars[pendingIndex])) {
				loadStep = LOAD_WAIT;
			}
		} else {
			g_lpActMan->SetGlobal(eGLOBAL_CHARACTERLOADING, 0);
			loadStep = LOAD_IDLE;
		}
		break;
	case LOAD_WAIT:
		if (FileCheck(eFILETYPE_PLAYER, pendingChars[pendingIndex])) {
			g_ResourceManager.RegisterResource(eFILETYPE_PLAYER, pendingChars[pendingIndex]);
			pendingIndex++;
			loadStep = LOAD_NEXT;
		}
		break;
	}
}

// Address: 0x00055820
// Rebuilds the slot tables around a slot: gives it and its two neighbours (wrapping) an entry in
// pathIndices/3 and deletes the players of the others
void CCharacterSelect::RebuildSlotTables(int slot) {
	UINT i;
	int value;
	for (i = 0; i < charCount; i++) {
		nextPlayerSlots[i] = -1;
	}
	value = pathIndices[slot];
	if (value < 0) {
		value = 0;
		pathIndices[slot] = 0;
	}
	if (slot == (int)charCount - 1) {
		if (pathIndices[0] < 0) {
			pathIndices[0] = (value + 4) % 3;
		}
	} else if (pathIndices[slot + 1] < 0) {
		pathIndices[slot + 1] = (value + 4) % 3;
	}
	if (slot == 0) {
		if (pathIndices[charCount - 1] < 0) {
			pathIndices[charCount - 1] = (value + 2) % 3;
		}
	} else if (pathIndices[slot - 1] < 0) {
		pathIndices[slot - 1] = (value + 2) % 3;
	}
	if (playerSlots[slot] < 0) {
		value = AssignFreeSlot(slot);
		nextPlayerSlots[slot] = value;
	} else {
		nextPlayerSlots[slot] = playerSlots[slot];
	}
	if (slot == (int)charCount - 1) {
		if (playerSlots[0] < 0 && nextPlayerSlots[0] < 0) {
			value = AssignFreeSlot(0);
			nextPlayerSlots[0] = value;
		} else {
			nextPlayerSlots[0] = playerSlots[0];
		}
	} else if (playerSlots[slot + 1] < 0 && nextPlayerSlots[slot + 1] < 0) {
		value = AssignFreeSlot(slot + 1);
		nextPlayerSlots[slot + 1] = value;
	} else {
		nextPlayerSlots[slot + 1] = playerSlots[slot + 1];
	}
	if (slot == 0) {
		i = charCount;
		if (playerSlots[i - 1] < 0 && nextPlayerSlots[i - 1] < 0) {
			value = AssignFreeSlot(i - 1);
			nextPlayerSlots[charCount - 1] = value;
		} else {
			nextPlayerSlots[i - 1] = playerSlots[i - 1];
		}
	} else if (playerSlots[slot - 1] < 0 && nextPlayerSlots[slot - 1] < 0) {
		value = AssignFreeSlot(slot - 1);
		nextPlayerSlots[slot - 1] = value;
	} else {
		nextPlayerSlots[slot - 1] = playerSlots[slot - 1];
	}
	for (i = 0; i < charCount; i++) {
		if (playerSlots[i] >= 0 && nextPlayerSlots[i] < 0) {
			CActBase * player = g_lpActMan->GetAction((eACTID)(playerSlots[i] + eACTID_PLAYERINPUT_MIN));
			if (player != NULL) {
				player->SetDelete(player);
				player->SetDeleteChild(player->m_lpChild);
			}
			playerSlots[i] = -1;
			pathIndices[i] = -1;
		}
		playerSlots[i] = nextPlayerSlots[i];
	}
}

// Address: 0x00055A80
// Deletes the players in the other slots, copies the start and end positions of bin entry entry into the selected
// player's block and globals, and creates the selection screen's draw child
void CCharacterSelect::PlaceSelectedPlayer(int entry) {
	UINT i;
	UINT selected = FindSelectedSlot();
	for (i = 0; i < charCount; i++) {
		if (playerSlots[i] < 0) {
			continue;
		}
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerSlots[i] + eACTID_PLAYERINPUT_MIN));
		if (player == NULL) {
			continue;
		}
		if (i == selected) {
			int slot = playerSlots[i];
			CPlayerSlots * child =
				(CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
			PlayerStart * member = &perPlayer[slot];
			*member = child->perPlayer[slot];
			member->state = ePLAYERINPUT_VICTORY;
			member->startFlags = 0;
			member->startSpeed = 0;
			Coordinates * coord = &coords[entry];
			D3DVECTOR * endPos = NULL;
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosition, &coord->startPos);
				vCopy(member->startAngles, coord->startAngles);
				break;
			}
			}
			switch (coord->type) {
			case COORDTYPE_DEST:
			case COORDTYPE_STARTDEST:
				endPos = &this->endPos[slot];
				*endPos = coord->endPos;
				break;
			}
			member->inputRecord = NULL;
			member->path = NULL;
			g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_PLAYERSTART_BASE + slot), member);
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
	new CSelectedCharCamera(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
}

// Address: 0x0004FC40
// Index in the selection list of the character in global SOMECHARID, or 0 if it's not there
inline UINT CCharacterSelect::FindSelectedSlot() {
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SELECTEDCHARID);
	for (UINT i = 0; i < charCount; i++) {
		if (previewIndices[i] == charId) {
			return i;
		}
	}
	return 0;
}

// Address: 0x0004FC80
// Gives a preview the first free player slot (4 to 31): fills child 0xB's block with the start, end and path of the
// preview's bin entry, and sets the slot's globals. Returns the slot, or 0 if none is free.
int CCharacterSelect::AssignFreeSlot(int preview) {
	for (int slot = 4; slot < 32; slot++) {
		if (!g_lpActMan->ActionIDAvail((eACTID)(slot + eACTID_PLAYERINPUT_MIN))) {
			continue;
		}
		if (g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE)) != 0) {
			continue;
		}
		UINT index = previewIndices[preview];
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_BASE), charPreviews->previews[index].charId);
		CPlayerSlots * child =
			(CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		int coordIndex = charPreviews->previews[index].coordIndex;
		D3DVECTOR * endPosition = NULL;
		member->state = ePLAYERINPUT_ROUTE;
		member->startFlags = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &coords[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosition, &coord->startPos);
				vCopy(member->startAngles, coord->startAngles);
				break;
			}
			}
			switch (coord->type) {
			case COORDTYPE_DEST:
			case COORDTYPE_STARTDEST:
				endPosition = &endPos[slot];
				*endPosition = coord->endPos;
				break;
			}
		}
		Route * path = playerPaths[pathIndices[preview]];
		member->movementState = MOVESTATE_UNDEF;
		member->inputRecord = NULL;
		member->path = path;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CAMERAANIMATION_BASE), 0xFFFFFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_TEAM_BASE), 0);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_VICTORYDANCE_BASE), 1);
		return slot;
	}
	return 0;
}

// Address: 0x0004FE50
// TRUE when the characters of the slot and the four on each side (wrapping) are loaded
BOOL CCharacterSelect::IsCharResourcesLoaded(int slot) {
	UINT i;
	for (i = 0; i < 5; i++) {
		DWORD resId = charPreviews->previews[previewIndices[(slot + i) % charCount]].charId;
		ResourceNode * node;
		for (node = g_ResourceManager.m_lpFront; node != NULL; node = node->lpNext) {
			if (node->resType == eFILETYPE_PLAYER && node->dwResId == resId) {
				break;
			}
		}
		if (node == NULL) {
			return FALSE;
		}
	}
	for (i = 1; i < 5; i++) {
		DWORD resId = charPreviews->previews[previewIndices[(charCount * 9 - i + slot) % charCount]].charId;
		ResourceNode * node;
		for (node = g_ResourceManager.m_lpFront; node != NULL; node = node->lpNext) {
			if (node->resType == eFILETYPE_PLAYER && node->dwResId == resId) {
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
		DWORD resId = charPreviews->previews[previewIndices[(slot + i) % charCount]].charId;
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
			if (node->resType == eFILETYPE_PLAYER && node->dwResId == resId) {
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
		DWORD resId = charPreviews->previews[previewIndices[(charCount * 9 - i + slot) % charCount]].charId;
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
			if (node->resType == eFILETYPE_PLAYER && node->dwResId == resId) {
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
		DWORD resId = charPreviews->previews[previewIndices[(slot + i) % charCount]].charId;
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
		DWORD resId = charPreviews->previews[previewIndices[(charCount * 9 - i + slot) % charCount]].charId;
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
	g_ResourceManager.FreeOtherCharacters(pendingChars, n);
}

// Address: 0x000500F0
// Whether the selected character's player has finished its animation. 0 if there is none.
int CCharacterSelect::IsSelectedAnimationDone() {
	UINT selected = FindSelectedSlot();
	if (playerSlots[selected] >= 0) {
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerSlots[selected] + eACTID_PLAYERINPUT_MIN));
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
	fromActMan = g_lpActMan->m_renderTargetKey0;
	lpMiscFile = FileGet(eFILETYPE_MISC, 0, eMISCDATA_CAMERAMOTION, 3);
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
	if (cameraActive != 0 && phase == eDRAWPHASE_CAMERA) {
		SET_RENDER_TARGET(g_textureSlots.getTexIndex(fromActMan));
		g_lpActMan->ClearScreen();
		g_pMGameGLInterface->setViewport(&m_Viewport);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(&cameraPosition, &cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&cameraPosition);
		g_lightStack.LoadLightSettings(&cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x00050270
CharPreviewView::CharPreviewView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	lpMiscFile = FileGet(eFILETYPE_MISC, 0, eMISCDATA_CAMERAMOTION, 2);
	cameraFrame = 0;
	cameraActive = 1;
	m_Viewport.x1 = 52;
	m_Viewport.y1 = 40;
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
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SELECTEDCHARID);
	cameraActive = 0;
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->previewIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->playerSlots[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_PLAYERINPUT_MIN));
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
		TranslateCoord(&subject->position);
		in.position.x  = 0.0f;
		in.position.y  = 0.0f;
		in.position.z  = 0.0f;
		in.target.x = 0.0f;
		in.target.y = 0.0f;
		in.target.z = 1.0f;
		in.roll    = DEG(75);
		in.fov    = 0;
		if (lpMiscFile != NULL) {
			SampleCameraAnim(&in, (CameraAnim *)lpMiscFile, cameraFrame, &out);
			AdvanceFrame((CameraAnim *)lpMiscFile, &cameraFrame, g_tickStep, 0);
		} else {
			out = in;
		}
		PopMatrix();
		cameraPosition.x = out.position.x;
		cameraPosition.y = out.position.y;
		cameraPosition.z = out.position.z;
		cameraTarget.x = out.target.x;
		cameraTarget.y = out.target.y;
		cameraTarget.z = out.target.z;
		cameraFov    = out.fov;
		cameraRoll    = out.roll;
	}
}

// Same as CharPreviewTexture::Exec0Default
void CharPreviewView::Exec0Default() {
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SELECTEDCHARID);
	cameraActive = 0;
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->previewIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->playerSlots[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_PLAYERINPUT_MIN));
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
		TranslateCoord(&subject->position);
		in.position.x  = 0.0f;
		in.position.y  = 0.0f;
		in.position.z  = 0.0f;
		in.target.x = 0.0f;
		in.target.y = 0.0f;
		in.target.z = 1.0f;
		in.roll    = DEG(75);
		in.fov    = 0;
		if (lpMiscFile != NULL) {
			SampleCameraAnim(&in, (CameraAnim *)lpMiscFile, cameraFrame, &out);
			AdvanceFrame((CameraAnim *)lpMiscFile, &cameraFrame, g_tickStep, 0);
		} else {
			out = in;
		}
		PopMatrix();
		cameraPosition.x = out.position.x;
		cameraPosition.y = out.position.y;
		cameraPosition.z = out.position.z;
		cameraTarget.x = out.target.x;
		cameraTarget.y = out.target.y;
		cameraTarget.z = out.target.z;
		cameraFov    = out.fov;
		cameraRoll    = out.roll;
	}
}

// Address: 0x000504E0
// Places the preview camera from the selected character's camera region, if it has one
void CharPreviewView::Exec1Default() {
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SELECTEDCHARID);
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->previewIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->playerSlots[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_PLAYERINPUT_MIN));
		if (player != NULL) {
			CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
			if (subject != NULL && subject->cameraRegionActive != 0) {
				D3DVECTOR target = subject->position;
				D3DVECTOR eye;   // not set in a mode above 2
				switch (subject->cameraRegionMode) {
				case 0:
					eye = subject->cameraRegionPosition;
					target.y += 14.0f;
					break;
				case 1:
					target.y += 14.0f;
					DistanceToPlane(&eye, &target, &subject->cameraRegionPlane);
					break;
				case 2:
					eye = subject->position;
					target.y += 14.0f;
					vAdd(&eye, &subject->cameraRegionPosition);
					break;
				}
				cameraPosition.x = eye.x;
				cameraPosition.y = eye.y;
				cameraPosition.z = eye.z;
				cameraTarget.x = target.x;
				cameraTarget.y = target.y;
				cameraTarget.z = target.z;
				cameraFov    = DEG(75);
				cameraRoll    = 0;
			}
		}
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
	case eDRAWPHASE_AFTERCAMERA: {
		g_pMGameGLInterface->setViewport(NULL);
		CharPreviewTexture * preview = (CharPreviewTexture *)g_lpActMan->GetAction(eACTID_CHARPREVIEWTEXTURE);
		if (preview != NULL) {
			g_pMGameGLInterface->SetAddressMode(0, eADDRESSMODE_CLAMP);
			SET_TEXTURE(0, g_textureSlots.getTexIndex(preview->fromActMan));
			SET_TEXTURE(1, -1);
			g_quadBatch->DrawQuad(previewQuad, eQUADSOURCE_FOURCORNERS);
			SET_TEXTURE(0, -1);
			g_pMGameGLInterface->SetAddressMode(0, eADDRESSMODE_WRAP);
		}
		break;
	}
	case eDRAWPHASE_CAMERA:
		SET_RENDER_TARGET(-1);
		g_lpActMan->ClearScreen();
		g_pMGameGLInterface->setViewport(&m_Viewport);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(&cameraPosition, &cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&cameraPosition);
		g_lightStack.LoadLightSettings(&cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
		break;
	}
}

inline CSelectedCharCamera::CSelectedCharCamera(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	cameraFrame = 0;
	cameraActive = 0;
}

// Address: 0x00050850
CSelectedCharCamera::~CSelectedCharCamera() {
}

// Address: 0x00050860
// Like CharPreviewTexture::Exec0Default, but on the player's own camera path (cameraAnimations[0]), clamped at
// its end. Runs every tick.
void CSelectedCharCamera::Exec0Default() {
	TICK_EVERY(this);
	CCharacterSelect * select = (CCharacterSelect *)g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD charId = g_lpActMan->GetGlobal(eGLOBAL_SELECTEDCHARID);
	cameraActive = 0;
	if (select == NULL) {
		return;
	}
	for (UINT i = 0; i < select->charCount; i++) {
		if (select->previewIndices[i] != charId) {
			continue;
		}
		int playerIndex = select->playerSlots[i];
		CActBase * player = g_lpActMan->GetAction((eACTID)(playerIndex + eACTID_PLAYERINPUT_MIN));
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
		TranslateCoord(&subject->position);
		RotateX(subject->drawAngles[0]);
		RotateZ(subject->drawAngles[2]);
		RotateY(subject->drawAngles[1] + DEG(180));
		CameraAnim * path = subject->cameraAnimations[0];
		in.position.x  = 0.0f;
		in.position.y  = 0.0f;
		in.position.z  = 0.0f;
		in.target.x = 0.0f;
		in.target.y = 0.0f;
		in.target.z = 1.0f;
		in.roll    = DEG(75);
		in.fov    = 0;
		if (path != NULL) {
			SampleCameraAnimSmooth(&in, path, cameraFrame, &out);
			AdvanceFrame(path, &cameraFrame, 1.0f * g_step, 1);
		} else {
			out = in;
		}
		PopMatrix();
		cameraPosition.x = out.position.x;
		cameraPosition.y = out.position.y;
		cameraPosition.z = out.position.z;
		cameraTarget.x = out.target.x;
		cameraTarget.y = out.target.y;
		cameraTarget.z = out.target.z;
		cameraFov    = out.fov;
		cameraRoll    = out.roll;
	}
}

// Address: 0x00050A30
void CSelectedCharCamera::DrawListDefault(unsigned phase) {
	if (cameraActive != 0 && phase == eDRAWPHASE_CAMERA) {
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(&cameraPosition, &cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&cameraPosition);
		g_lightStack.LoadLightSettings(&cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x00050AB0
CCanThrow::CCanThrow(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, D3DVECTOR * pos, int * rotation)
	: CActBase(lpParent, ActID, (eACTFLAG)Flags) {
	state = STATE_BEGIN;
	this->pos = pos;
	this->rotation = rotation;
	childActID = eACTID_NOTINDEXED;
	standIn = new CPlayerStandIn(g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1), this->pos, this->rotation, 0);
}

// Address: 0x00050B70
CCanThrow::~CCanThrow() {
	delete standIn;
}

// Address: 0x00055DD0
// State 0 starts the effect and creates the draw child, 1 waits for the stand-in's animation and spawns
// CThrownCan at the player, 2 waits for the next animation and deletes itself
void CCanThrow::Exec0Event() {
	switch (state) {
	case STATE_BEGIN:
		standIn->PlayAnimation(ePLAYERANIMATION_CANWINDUP);
		standIn->SetPartModels(ePLAYERMODEL_FACE, ePLAYERMODEL_LEFTHAND, ePLAYERMODEL_RIGHTHANDCAN);
		new CCanThrowCamera(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
		break;
	case STATE_WINDUP:
		if (standIn->IsAnimationDone()) {
			childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
			D3DVECTOR position;
			position = *pos;
			D3DVECTOR velocity = { 0.0f, 1.0f, 1.0f };
			D3DVECTOR up       = { 0.0f, KMH(30), 0.0f };
			CActBase * owner = g_lpActMan->GetAction(standIn->stateID);
			if (owner != NULL) {
				CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)owner)->childActID);
				if (subject != NULL) {
					position.x = subject->attachPointsWorld[3].x;
					position.y = subject->attachPointsWorld[3].y;
					position.z = subject->attachPointsWorld[3].z;
					PushIdentityMatrix();
					TranslateCoord(&subject->position);
					RotateX(subject->drawAngles[0]);
					RotateZ(subject->drawAngles[2]);
					RotateY(subject->drawAngles[1] + DEG(180));
					TransformNormal(&velocity, &up);
					PopMatrix();
					new CThrownCan(this, childActID, eACTFLAG_NONE, &position, &velocity, subject->drawAngles);   // YZ, XZ and XY angles
				}
			}
			standIn->PlayAnimation(ePLAYERANIMATION_CANTHROW);
			standIn->SetPartModels(ePLAYERMODEL_FACE, ePLAYERMODEL_LEFTHAND, ePLAYERMODEL_RIGHTHAND);
			break;
		}
		standIn->PlayAnimation(ePLAYERANIMATION_CANWINDUP);
		return;
	case STATE_THROW:
		if (standIn->IsAnimationDone()) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
		standIn->PlayAnimation(ePLAYERANIMATION_CANTHROW);
		return;
	default:
		return;
	}
	state++;
}

// Address: 0x00050BD0
CThrownCan::CThrownCan(CActBase * lpParent, eACTID ActID, eACTFLAG Flags,
                                           D3DVECTOR * startPos, D3DVECTOR * startVelocity, int * startAngles)
	: CActBase(lpParent, ActID, Flags) {
	m_ActFlag = (eACTFLAG)(m_ActFlag | eACTFLAG_OPAQUE1);
	position = *startPos;
	velocity = *startVelocity;
	spin[0] = 0;
	spin[1] = 0;
	spin[2] = 0;
	angles[0] = startAngles[0];
	angles[1] = startAngles[1];
	angles[2] = startAngles[2];
	can = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0);
}

// Address: 0x00050C90
CThrownCan::~CThrownCan() {
}

// Address: 0x00050CA0
// Runs every tick and carries fractions of an angle unit over
void CThrownCan::Exec0Event() {
	TICK_EVERY(this);
	position.x += velocity.x * g_step;
	position.y += velocity.y * g_step;
	position.z += velocity.z * g_step;
	spin[0] += TickWhole(TickRest(this, 0), DEG(20));
}

// Address: 0x00050CC0
void CThrownCan::DrawListEvent(unsigned phase) {
	if (phase == eDRAWPHASE_OPAQUE1) {
		PushMatrix();
		TranslateCoord(&position);
		RotateX(angles[0]);
		RotateZ(angles[2]);
		RotateY(angles[1]);
		RotateCoord(spin, 0);
		TranslateY(-3.0f);
		can->Draw(NULL, 0.0f);
		PopMatrix();
	}
}

inline CCanThrowCamera::CCanThrowCamera(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	cameraActive = 0;
}

// Address: 0x00050D20
CCanThrowCamera::~CCanThrowCamera() {
}

// Address: 0x00050D30
// The effect's camera: 18.0 above and 40.0 in front of the linked object, looking at the projectile if there is one,
// else at the object
void CCanThrowCamera::DrawListEvent(unsigned phase) {
	cameraActive = 0;
	CCanThrow * parent = (CCanThrow *)getParentAction();
	CActBase * player = g_lpActMan->GetAction(parent->standIn->stateID);
	if (player != NULL) {
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject != NULL) {
			PushIdentityMatrix();
			TranslateCoord(&subject->position);
			RotateX(subject->drawAngles[0]);
			RotateZ(subject->drawAngles[2]);
			RotateY(subject->drawAngles[1] + DEG(180));
			D3DVECTOR offset = { 0.0f, 18.0f, 40.0f };
			TransformVertex(&cameraPosition, &offset);
			cameraTarget.x = subject->attachPointsWorld[3].x;
			cameraTarget.y = subject->attachPointsWorld[3].y;
			cameraTarget.z = subject->attachPointsWorld[3].z;
			cameraFov = DEG(45);
			cameraRoll = DEG(15);
			PopMatrix();
			CThrownCan * projectile = (CThrownCan *)g_lpActMan->GetAction(parent->childActID);
			if (projectile != NULL) {
				cameraTarget.x = projectile->position.x;
				cameraTarget.y = projectile->position.y;
				cameraTarget.z = projectile->position.z;
			}
			cameraActive = 1;
		}
	}
	if (cameraActive != 0 && phase == eDRAWPHASE_CAMERA) {
		g_pMGameGLInterface->setViewport(NULL);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(&cameraPosition, &cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&cameraPosition);
		g_lightStack.LoadLightSettings(&cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x00056080
// Places the effect 50.0 above pos, rotated by angles, and starts its camera (CCanFlightCamera)
CCanFlight::CCanFlight(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, D3DVECTOR * pos, int * angles)
	: CActBase(lpParent, ActID, (eACTFLAG)Flags) {
	m_ActFlag = (eACTFLAG)(m_ActFlag | eACTFLAG_OPAQUE1);
	PushIdentityMatrix();
	TranslateCoord(pos);
	RotateX(angles[0]);
	RotateY(angles[1]);
	RotateZ(angles[2]);
	TranslateY(50.0f);
	TransformVertex(&position, NULL);
	PopMatrix();
	height = 0.0f;
	speed = KMH(5);
	this->angles[0] = angles[0];
	this->angles[1] = angles[1];
	this->angles[2] = angles[2];
	spin[0] = 0;
	spin[1] = 0;
	spin[2] = 0;
	can = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0);
	new CCanFlightCamera(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
}

// Address: 0x00050EC0
CCanFlight::~CCanFlight() {
}

// Address: 0x00050ED0
// Raises the effect by a speed that falls each frame, and spins it. Runs every tick.
void CCanFlight::Exec0Event() {
	TICK_EVERY(this);
	spin[0] += TickWhole(TickRest(this, 0), DEG(20));
	height += speed * g_step;
	speed -= 0.0038580247f * g_step;
}

// Address: 0x00050F00
void CCanFlight::DrawListEvent(unsigned phase) {
	if (phase == eDRAWPHASE_OPAQUE1) {
		PushMatrix();
		TranslateCoord(&position);
		RotateCoord(angles, 0);
		TranslateY(height);
		RotateCoord(spin, 0);
		TranslateY(-3.0f);
		can->Draw(NULL, 0.0f);
		PopMatrix();
	}
}

// Address: 0x00050F60
CCanFlightCamera::CCanFlightCamera(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	miscFile = FileGet(eFILETYPE_MISC, 0, eMISCDATA_CAMERAMOTION, 4);
	frame = 0;
}

// Address: 0x00050FE0
CCanFlightCamera::~CCanFlightCamera() {
}

// Address: 0x00050FF0
// Moves the camera along the misc file's path, looking at the parent's effect. Without a file it looks down +z. Runs
// every tick.
void CCanFlightCamera::Exec1Event() {
	TICK_EVERY(this);
	CCanFlight * parent = (CCanFlight *)getParentAction();
	PushIdentityMatrix();
	TranslateCoord(&parent->position);
	RotateCoord(parent->angles, 0);
	TranslateY(parent->height);
	RotateCoord(parent->spin, 0);
	D3DVECTOR lookAt;
	TransformVertex(&lookAt, NULL);
	IdentityRotate();
	CameraBlock in;
	CameraBlock out;
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.target.x = 0.0f;
	in.target.y = 0.0f;
	in.target.z = 1.0f;
	in.roll    = DEG(75);
	in.fov    = 0;
	if (miscFile != NULL) {
		SampleCameraAnimSmooth(&in, (CameraAnim *)miscFile, frame, &out);
		AdvanceFrame((CameraAnim *)miscFile, &frame, 1.0f * g_step, 0);
		out.target.x = lookAt.x;
		out.target.y = lookAt.y;
		out.target.z = lookAt.z;
	} else {
		out = in;
	}
	PopMatrix();
	cameraPosition.x = out.position.x;
	cameraPosition.y = out.position.y;
	cameraPosition.z = out.position.z;
	cameraTarget.x = out.target.x;
	cameraTarget.y = out.target.y;
	cameraTarget.z = out.target.z;
	cameraFov    = out.fov;
	cameraRoll    = out.roll;
}

// Address: 0x00051130
void CCanFlightCamera::DrawListEvent(unsigned phase) {
	if (phase == eDRAWPHASE_CAMERA) {
		g_pMGameGLInterface->setViewport(NULL);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(&cameraPosition, &cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&cameraPosition);
		g_lightStack.LoadLightSettings(&cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x000561C0
// Creates the stand-in player and the effect (CFallingCan) that flies to it from 52.7778 above pos
CCanCatch::CCanCatch(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * pos, int * rotation)
	: CActBase(lpParent, ActID, Flags) {
	state = STATE_BEGIN;
	this->pos = pos;
	this->rotation = rotation;
	childActID = eACTID_NOTINDEXED;
	standIn = new CPlayerStandIn(g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1), this->pos, this->rotation, 0);
	childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONCHILD_MIN, eACTID_MISSIONCHILD_MAX);
	D3DVECTOR flightStart = { 0.0f, 52.77778f, 0.0f };
	D3DVECTOR world;
	PushIdentityMatrix();
	TranslateCoord(this->pos);
	RotateX(rotation[0]);
	RotateY(rotation[1]);
	RotateZ(rotation[2]);
	TransformVertex(&world, &flightStart);
	PopMatrix();
	new CFallingCan(this, childActID, eACTFLAG_NONE, &world, this->pos, rotation);
}

// Address: 0x000511B0
CCanCatch::~CCanCatch() {
	delete standIn;
}

// Address: 0x00056340
// State 0 starts the effect and creates the draw child, 1 waits for the effect to end, 2 waits for the stand-in and
// deletes itself
void CCanCatch::Exec0Event() {
	switch (state) {
	case STATE_BEGIN:
		standIn->PlayAnimation(ePLAYERANIMATION_CANWAIT);
		standIn->SetPartModels(ePLAYERMODEL_FACE, ePLAYERMODEL_LEFTHAND, ePLAYERMODEL_RIGHTHAND);
		new CCanCatchCamera(this, eACTID_NOTINDEXED, eACTFLAG_CAMERA);
		state++;
		break;
	case STATE_WAIT_FOR_CAN:
		if (g_lpActMan->GetAction(childActID) == NULL) {
			standIn->PlayAnimation(ePLAYERANIMATION_CANCATCH);
			standIn->SetPartModels(ePLAYERMODEL_FACE, ePLAYERMODEL_LEFTHAND, ePLAYERMODEL_RIGHTHANDCAN);
			state++;
		} else {
			standIn->PlayAnimation(ePLAYERANIMATION_CANWAIT);
		}
		break;
	case STATE_CATCH:
		if (standIn->IsAnimationDone()) {
			SetDelete(this);
			SetDeleteChild(m_lpChild);
		}
		standIn->PlayAnimation(ePLAYERANIMATION_CANCATCH);
		break;
	}
}

// Address: 0x00051210
CFallingCan::CFallingCan(CActBase * lpParent, eACTID ActID, eACTFLAG Flags,
                                           D3DVECTOR * startPos, D3DVECTOR * parentPos, int * rotation)
	: CActBase(lpParent, ActID, Flags) {
	m_ActFlag = (eACTFLAG)(m_ActFlag | eACTFLAG_OPAQUE1);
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
	can = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0);
}

// Address: 0x000512E0
CFallingCan::~CFallingCan() {
}

// Address: 0x000512F0
// Moves the effect over duration frames to a point 0.5 beside and 17.0 above the linked object, or to the stored
// target until the object exists, then deletes itself. Moves every tick but only ends on a 60 Hz frame, so the
// mission waits equally long at every rate.
void CFallingCan::Exec0Event() {
	TICK_EVERY(this);
	CCanCatch * parent = (CCanCatch *)getParentAction();
	D3DVECTOR goal = target;
	CActBase * player = g_lpActMan->GetAction(parent->standIn->stateID);
	if (player != NULL) {
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject != NULL) {
			TranslateCoord(&subject->position);
			RotateX(subject->drawAngles[0]);
			RotateZ(subject->drawAngles[2]);
			RotateY(subject->drawAngles[1] + DEG(180));
			D3DVECTOR offset = { 0.5f, 17.0f, 0.0f };
			TransformVertex(&goal, &offset);
		}
	}
	float inverse = 1.0f / duration;
	spin[0] += TickWhole(TickRest(this, 0), DEG(20));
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
void CFallingCan::DrawListEvent(unsigned phase) {
	if (phase == eDRAWPHASE_OPAQUE1) {
		PushMatrix();
		TranslateCoord(&position);
		RotateCoord(angles, 0);
		RotateCoord(spin, 0);
		TranslateY(-3.0f);
		can->Draw(NULL, 0.0f);
		PopMatrix();
	}
}

inline CCanCatchCamera::CCanCatchCamera(CActBase * lpParent, eACTID ActID, eACTFLAG Flags)
	: CDrawBase(lpParent, ActID, Flags) {
	cameraActive = 0;
}

// Address: 0x00051480
CCanCatchCamera::~CCanCatchCamera() {
}

// Address: 0x00051490
// Like CCanThrowCamera::DrawListEvent, but looks at the CFallingCan effect. Runs every tick.
void CCanCatchCamera::Exec1Event() {
	TICK_EVERY(this);
	cameraActive = 0;
	CCanCatch * parent = (CCanCatch *)getParentAction();
	CActBase * player = g_lpActMan->GetAction(parent->standIn->stateID);
	if (player != NULL) {
		CPlayer * subject = (CPlayer *)g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
		if (subject != NULL) {
			cameraActive = 1;
			PushIdentityMatrix();
			TranslateCoord(&subject->position);
			RotateX(subject->drawAngles[0]);
			RotateZ(subject->drawAngles[2]);
			RotateY(subject->drawAngles[1] + DEG(180));
			D3DVECTOR offset = { 0.0f, 18.0f, 40.0f };
			TransformVertex(&cameraPosition, &offset);
			cameraTarget.x = subject->attachPointsWorld[3].x;
			cameraTarget.y = subject->attachPointsWorld[3].y;
			cameraTarget.z = subject->attachPointsWorld[3].z;
			cameraFov = DEG(45);
			cameraRoll = DEG(15);
			PopMatrix();
			CFallingCan * projectile = (CFallingCan *)g_lpActMan->GetAction(parent->childActID);
			if (projectile != NULL) {
				cameraTarget.x = projectile->position.x;
				cameraTarget.y = projectile->position.y;
				cameraTarget.z = projectile->position.z;
			}
		}
	}
}

// Address: 0x000515B0
void CCanCatchCamera::DrawListEvent(unsigned phase) {
	if (cameraActive != 0 && phase == eDRAWPHASE_CAMERA) {
		g_pMGameGLInterface->setViewport(NULL);
		g_pMGameGLInterface->SetProjection(cameraFov, 1.0f, 5000.0f);
		LookAt(&cameraPosition, &cameraTarget, cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&cameraPosition);
		g_lightStack.LoadLightSettings(&cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

// Address: 0x0018AE10
// Address: 0x0018CA10
CResourceManager g_ResourceManager;

// Address: 0x001F9808
ePLAYERCHARID charIds[32] = {
	ePLAYERCHARID_YOYO,
	ePLAYERCHARID_GUM,
	ePLAYERCHARID_CORN,
	ePLAYERCHARID_BEAT,
	ePLAYERCHARID_COMBO,
	ePLAYERCHARID_GARAM,
	ePLAYERCHARID_SODA,
	ePLAYERCHARID_BOOGIE,
	ePLAYERCHARID_RHYTH,
	ePLAYERCHARID_CUBE,
	ePLAYERCHARID_CLUTCH,
	ePLAYERCHARID_JAZZ,
	ePLAYERCHARID_POISONJAM,
	ePLAYERCHARID_RAPID99,
	ePLAYERCHARID_IMMORTALS,
	ePLAYERCHARID_NOISETANK,
	ePLAYERCHARID_DOOMRIDERS,
	ePLAYERCHARID_LOVESHOCKERS,
	ePLAYERCHARID_POTTS,
	ePLAYERCHARID_ROBOY,
	ePLAYERCHARID_NT3000,
	ePLAYERCHARID_ZEROBEAT,
	ePLAYERCHARID_GOUJI,
	ePLAYERCHARID_AKUMU,
	(ePLAYERCHARID)24,
	(ePLAYERCHARID)24,
	(ePLAYERCHARID)24,
	(ePLAYERCHARID)24,
	(ePLAYERCHARID)24,
	(ePLAYERCHARID)24,
	(ePLAYERCHARID)24,
	(ePLAYERCHARID)24
};

// Address: 0x001F9888
CMission::StateMethod CMission::fMissionDefaultMethods[STATE_NUM] = {
	&CMission::QueueMssnBin, &CMission::WaitMssnBin, &CMission::Nop0Arg,
	&CMission::QueueMssnDat, &CMission::WaitMssnDat, &CMission::QueueMark,
	&CMission::WaitMark, &CMission::ReadResourceList, &CMission::LoadResources,
	&CMission::QueueStage1, &CMission::WaitStage1, &CMission::QueueStage2,
	&CMission::WaitStage2, &CMission::Nop0Arg, &CMission::RunImmediateCmds,
	&CMission::RunCmds, &CMission::OpenWindowMenu, &CMission::WaitWindowMenuChoice,
	&CMission::StartEvent, &CMission::EndEvent, &CMission::StartGameOverMusic,
	&CMission::WaitGameOverMusic, &CMission::ShowGameOverMenu, &CMission::WaitGameOverChoice,
	&CMission::SendToVictoryPlace, &CMission::WaitVictoryPlace, &CMission::StartVictoryMusic,
	&CMission::WaitVictoryMusic, &CMission::StartVictoryDance, &CMission::EndVictoryDance,
	&CMission::StartTalkEvent, &CMission::WaitTalkEvent, &CMission::PauseForReconnect,
	&CMission::EndReconnectPause, &CMission::ShowTextWindow1, &CMission::WaitTextWindow1,
	&CMission::StartYesNoChoice1, &CMission::FinishYesNoChoice1, &CMission::ShowTextWindow0,
	&CMission::WaitTextWindow0, &CMission::StartYesNoChoice0, &CMission::FinishYesNoChoice0,
	&CMission::ShowTextWindow2, &CMission::WaitTextWindow2, &CMission::StartYesNoChoice2,
	&CMission::FinishYesNoChoice2, &CMission::EndEffectsStep1, &CMission::EndEffectsStep2,
	&CMission::EndEffects, &CMission::Nop0Arg, &CMission::StartRaceResultsDelay,
	&CMission::WaitRaceResultsDelay, &CMission::StartRaceResultsMusic, &CMission::WaitRaceResultsMusic,
	&CMission::ShowRaceResults, &CMission::WaitResultsAnswer, &CMission::MakeCopSpawnView,
	&CMission::WaitCopSpawnView, &CMission::FadeToBlack, &CMission::LeaveAfterFade,
	&CMission::OpenMissionStartWindow, &CMission::WaitMissionStartWindow, &CMission::EndCharacterSelect,
	&CMission::LeaveCharacterSelect, &CMission::ShowRoboyMenu, &CMission::LeaveByRoboyExit,
	&CMission::RankByFlags, &CMission::WaitFlagResultsDelay, &CMission::StartFlagResultsMusic,
	&CMission::WaitFlagResultsMusic, &CMission::ShowFlagResults, &CMission::WaitResultsAnswer,
	&CMission::SendPlayersAlongPath, &CMission::WaitBallResultsDelay, &CMission::StartBallResultsMusic,
	&CMission::WaitBallResultsMusic, &CMission::ShowBallResults, &CMission::WaitResultsAnswer,
	&CMission::StartBackTagResultsMusic, &CMission::WaitBackTagResultsMusic, &CMission::ShowBackTagResults,
	&CMission::WaitResultsAnswer, &CMission::RankByTags, &CMission::WaitTagResultsDelay,
	&CMission::StartTagResultsMusic, &CMission::WaitTagResultsMusic, &CMission::ShowTagResults,
	&CMission::WaitResultsAnswer, &CMission::StartTestRunMusic, &CMission::WaitTestRunMusic,
	&CMission::ShowTestRunClear, &CMission::EndTestRun, &CMission::WaitPlayerFree,
	&CMission::StartInstantExit, &CMission::EndInstantExit, &CMission::StartFadeExit,
	&CMission::EndFadeExit, &CMission::StartCutExit, &CMission::EndCutExit,
	&CMission::StartQuitExit, &CMission::EndQuitExit, &CMission::exitNextChapter,
	&CMission::EndFinalChapterExit, &CMission::StartMenuMissionExit, &CMission::EndFadeExit,
	&CMission::OpenUncoveredPause, &CMission::WaitUncoveredPauseClosed, &CMission::RestartMission,
	&CMission::WaitRestart, &CMission::OpenPauseMenu, &CMission::WaitPauseMenu,
	&CMission::StartCanThrow, &CMission::WaitCanThrow, &CMission::StartCanFlight,
	&CMission::RegisterPlayerFile, &CMission::StartCanCatch, &CMission::WaitCanCatch,
	&CMission::RestartWithNewPlayer, &CMission::DeleteWhenNextMssnReady,
};

// Address: 0x001F9A68
CMission::StateMethod CMission::fMissionUncoveredPauseMethods[STATE_NUM] = {
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, &CMission::OpenWindowMenu, &CMission::WaitWindowMenuChoice,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, &CMission::PauseForReconnect,
	&CMission::EndReconnectPause, &CMission::ShowTextWindow1, &CMission::WaitTextWindow1,
	&CMission::StartYesNoChoice1, &CMission::FinishYesNoChoice1, &CMission::ShowTextWindow0,
	&CMission::WaitTextWindow0, &CMission::StartYesNoChoice0, &CMission::FinishYesNoChoice0,
	&CMission::ShowTextWindow2, &CMission::WaitTextWindow2, &CMission::StartYesNoChoice2,
	&CMission::FinishYesNoChoice2, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, NULL,
	NULL, NULL, &CMission::MakeCopSpawnView,
	&CMission::WaitCopSpawnView, &CMission::FadeToBlack, &CMission::LeaveAfterFade,
	&CMission::OpenMissionStartWindow, &CMission::WaitMissionStartWindow, NULL,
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
CMission::StateMethod CMission::fMissionCoveredPauseMethods[STATE_NUM] = {
	&CMission::QueueMssnBin, &CMission::WaitMssnBin, &CMission::Nop0Arg,
	&CMission::QueueMssnDat, &CMission::WaitMssnDat, &CMission::QueueMark,
	&CMission::WaitMark, &CMission::ReadResourceList, &CMission::LoadResources,
	&CMission::QueueStage1, &CMission::WaitStage1, &CMission::QueueStage2,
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
	NULL, &CMission::StartCutExit, &CMission::EndCutExit,
	&CMission::StartQuitExit, &CMission::EndQuitExit, &CMission::exitNextChapter,
	&CMission::EndFinalChapterExit, NULL, NULL,
	&CMission::OpenUncoveredPause, &CMission::WaitUncoveredPauseClosed, &CMission::RestartMission,
	&CMission::WaitRestart, NULL, NULL,
	&CMission::StartCanThrow, &CMission::WaitCanThrow, &CMission::StartCanFlight,
	&CMission::RegisterPlayerFile, &CMission::StartCanCatch, &CMission::WaitCanCatch,
	&CMission::RestartWithNewPlayer, &CMission::DeleteWhenNextMssnReady,
};

// Address: 0x001F9E28
CMission::StateMethod CMission::fMissionEventMethods[STATE_NUM] = {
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
	&CMission::StartCanThrow, &CMission::WaitCanThrow, &CMission::StartCanFlight,
	&CMission::RegisterPlayerFile, &CMission::StartCanCatch, &CMission::WaitCanCatch,
	&CMission::RestartWithNewPlayer, &CMission::DeleteWhenNextMssnReady,
};

// Address: 0x001FA008
// The functions of CMissionManager's steps
void (__fastcall * stepTable[CMissionManager::STEP_NUM])(CMissionManager *) = {
	missionSteps::loadFirstMission, missionSteps::finishMissionLoad, missionSteps::loadNextMission, missionSteps::finishMissionLoad,
	missionSteps::waitOldMissionGone, missionSteps::waitNextMissionLoad, missionSteps::swapInNextMission, missionSteps::runMission,
	missionSteps::queuePressorTexture, missionSteps::waitPressorTexture, missionSteps::startKeyRecorder, missionSteps::runKeyRecorderMenu,
	missionSteps::createKeyRecorderMission, missionSteps::finishKeyRecorderMission, missionSteps::startKeyRecorderMission, missionSteps::waitKeyRecorderMissionEnd,
	missionSteps::prepareKeySave, missionSteps::runKeySave, missionSteps::queueTitleFile, missionSteps::startTitleDemo,
	missionSteps::endTitleDemo
};

// What the commands call; the headers disagree on some prototypes
eACTID spawnPickupList(CActBase * parent, MissionBinPickupList * pickupList);
int  SpawnMysteryTape(CActBase * parent, MysteryTapePlacement * param);
int  SpawnSoul(CActBase * mssn, GraffitiSoul * soul);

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
	if (!g_SaveData.CheckFlagConditions(cmd->header.conditions.flags, calls[index].header.conditions.count)) {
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
		case CMD_LOADCURRENTCHARICON:
			if (!IsReadPending() && FileQueue(eFILETYPE_CURRENT_CHARICON, 0)) {
				hasPendingLoaderCmd = 1;
				pendingNonblockingCmdIndex = index;
			}
			break;
		}
	}
	switch (cmd->header.opcode) {
	case CMD_FREECURRENTPLAYER:
		g_ResourceManager.FreeResource(eFILETYPE_CURRENT_PLAYER, 0);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECHARACTER:
		g_ResourceManager.FreeResource(eFILETYPE_PLAYER, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEENEMY:
		g_ResourceManager.FreeResource(eFILETYPE_ENEMY, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREESTAGEOBJ:
		g_ResourceManager.FreeResource(eFILETYPE_STAGEOBJ, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECAROBJ:
		g_ResourceManager.FreeResource(eFILETYPE_CAROBJ, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREETALKEVENT:
		g_ResourceManager.FreeResource(eFILETYPE_TALKEVENT, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEEVENT:
		g_ResourceManager.FreeResource(eFILETYPE_EVENT, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREESPRNORM:
		g_ResourceManager.FreeResource(eFILETYPE_SPRNORM, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEMISC:
		g_ResourceManager.FreeResource(eFILETYPE_MISC, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEPEOPLE:
		g_ResourceManager.FreeResource(eFILETYPE_PEOPLE, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECHARICON:
		g_ResourceManager.FreeResource(eFILETYPE_CHARICON, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEEFFECT:
		g_ResourceManager.FreeResource(eFILETYPE_EFFECT, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREEMAP:
		g_ResourceManager.FreeResource(eFILETYPE_MAP, cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_FREECURRENTCHARICON:
		g_ResourceManager.FreeResource(eFILETYPE_CURRENT_CHARICON, 0);
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNPLAYER: {
		UINT mode = g_lpActMan->GetGlobal(eGLOBAL_MISSIONMODE);
		slot = cmd->args[0].i;
		int charId;
		PlayerStart * preset = (PlayerStart *)g_lpActMan->GetGlobalPointer((eGLOBAL)(slot + eGLOBAL_KEYRECORD_BASE));
		child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		charId = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_P1));
		if (charId == -1) {
			return;
		}
		switch (mode) {
		case eMISSIONMODE_DEMO:
			g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE));
			member->startFlags = 0;
			if (preset != NULL) {
				member = preset;
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_BASE), charId);
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), preset);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_ENDPOS), 0);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_VICTORYDANCE_BASE), (UINT)cmd->args[5].i >> 16);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_TEAM_BASE), cmd->args[3].i);
			}
			break;
		case eMISSIONMODE_GAME:
		case eMISSIONMODE_KEYRECORDER:
		case eMISSIONMODE_KEYRECORDERMISSION: {
			int spawnIndex = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE));
			D3DVECTOR * endPosition = NULL;
			member->startFlags = 0;
			if (preset != NULL) {
				member = preset;
				preset->path = NULL;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), preset);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_ENDPOS), 0);
				if (preset->state == ePLAYERINPUT_RECORD) {
					if (bin->multipleControllers != 0) {
						g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
					} else if (cmd->args[1].i < 0) {
						g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
					} else {
						g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i + 4);
					}
				} else {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
				}
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_BASE), charId);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_TEAM_BASE), cmd->args[3].i);
			} else {
				member->state = ePLAYERINPUT_PAD;
				member->startSpeed = 0;
				if (spawnIndex >= 0) {
					Coordinates * coord = &bin->coordinates[spawnIndex];
					switch (coord->type) {
					case COORDTYPE_START:
					case COORDTYPE_STARTDEST: {
						vCopy(&member->startPosition, &coord->startPos);
						vCopy(member->startAngles, coord->startAngles);
						break;
					}
					}
					UINT type = coord->type;
					switch (type) {
					case COORDTYPE_DEST:
					case COORDTYPE_STARTDEST:
						endPosition = &endPositions[slot];
						*endPosition = coord->endPos;
						break;
					}
				}
				member->movementState = MOVESTATE_UNDEF;
				member->inputRecord = NULL;
				member->path = NULL;
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
				g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
				if (bin->multipleControllers != 0) {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
				} else if (cmd->args[1].i < 0) {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i);
				} else {
					g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[1].i + 4);
				}
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_BASE), charId);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CAMERAANIMATION_BASE), cmd->args[2].i - 1);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_TEAM_BASE), cmd->args[3].i);
				g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_BACKTAG_BASE), (UINT)cmd->args[5].i & 0xFFFF);
			}
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_VICTORYDANCE_BASE), (UINT)cmd->args[5].i >> 16);
			break;
		}
		}
		child->perPlayer[slot] = *member;
		if ((UINT)cmd->args[4].i > 0) {
			CharPreviewList * list = &bin->characterPreviewLists[cmd->args[4].i - 1];
			for (UINT i = 0; i < list->count; i++) {
				CharPreview * preview = &list->previews[i];
				if (!g_SaveData.IsCharacterUnlocked((ePLAYERCHARID)preview->charId)) {
					continue;
				}
				if (g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1) == preview->charId) {
					continue;
				}
				switch (preview->kind) {
				case 1:
					for (UINT freeSlot = 4; freeSlot < 32; freeSlot++) {
						if (!g_lpActMan->ActionIDAvail((eACTID)(freeSlot + eACTID_PLAYERINPUT_MIN))) {
							continue;
						}
						if (g_lpActMan->GetGlobal((eGLOBAL)(freeSlot + eGLOBAL_PLAYERSTART_BASE)) != 0) {
							continue;
						}
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + eGLOBAL_CHARID_BASE), preview->charId);
						CPlayerSlots * freeChild = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
						PlayerStart * freeMember = &perPlayer[freeSlot];
						*freeMember = freeChild->perPlayer[freeSlot];
						int coordIndex = preview->coordIndex;
						D3DVECTOR * freeEndPosition = NULL;
						freeMember->state = ePLAYERINPUT_ROUTE;
						freeMember->startFlags = 0;
						freeMember->startSpeed = 0;
						if (coordIndex >= 0) {
							Coordinates * coord = &bin->coordinates[coordIndex];
							switch (coord->type) {
							case COORDTYPE_START:
							case COORDTYPE_STARTDEST: {
								vCopy(&freeMember->startPosition, &coord->startPos);
								vCopy(freeMember->startAngles, coord->startAngles);
								break;
							}
							}
							UINT type = coord->type;
							switch (type) {
							case COORDTYPE_DEST:
							case COORDTYPE_STARTDEST:
								freeEndPosition = &endPositions[freeSlot];
								*freeEndPosition = coord->endPos;
								break;
							}
						}
						freeMember->movementState = MOVESTATE_UNDEF;
						freeMember->inputRecord = NULL;
						freeMember->path = &bin->playerPaths[preview->pathIndex];
						freeChild->perPlayer[freeSlot] = *freeMember;
						g_lpActMan->SetGlobalPointer((eGLOBAL)(freeSlot + eGLOBAL_PLAYERSTART_BASE), freeMember);
						g_lpActMan->SetGlobalPointer((eGLOBAL)(freeSlot + eGLOBAL_ENDPOS), freeEndPosition);
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + eGLOBAL_VICTORYDANCE_BASE), 1);
						g_lpActMan->SetGlobal((eGLOBAL)(freeSlot + eGLOBAL_TEAM_BASE), 0);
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
						&bin->talkCharacters[preview->talkCharIndex], preview->talkCharIndex, preview->talkEvent);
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
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_BASE), cmd->args[1].i);
		child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		int coordIndex = cmd->args[2].i;
		D3DVECTOR * endPosition = NULL;
		member->state = ePLAYERINPUT_PAD;
		member->startFlags = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &bin->coordinates[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosition, &coord->startPos);
				vCopy(member->startAngles, coord->startAngles);
				break;
			}
			}
			UINT type = coord->type;
			switch (type) {
			case COORDTYPE_DEST:
			case COORDTYPE_STARTDEST:
				endPosition = &endPositions[slot];
				*endPosition = coord->endPos;
				break;
			}
		}
		member->movementState = MOVESTATE_UNDEF;
		member->inputRecord = NULL;
		member->path = NULL;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		if (bin->multipleControllers != 0) {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[3].i);
		} else if (cmd->args[3].i < 0) {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[3].i);
		} else {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), cmd->args[3].i + 4);
		}
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CAMERAANIMATION_BASE), cmd->args[4].i - 1);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_TEAM_BASE), (UINT)cmd->args[5].i & 0xFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_BACKTAG_BASE), 0);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_VICTORYDANCE_BASE), (UINT)cmd->args[5].i >> 16);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SPAWNCHARACTER: {
		UINT slot = cmd->args[0].i;
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_BASE), cmd->args[1].i);
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		int coordIndex = cmd->args[2].i;
		D3DVECTOR * endPosition = NULL;
		member->state = ePLAYERINPUT_PAD;
		member->startFlags = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &bin->coordinates[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosition, &coord->startPos);
				vCopy(member->startAngles, coord->startAngles);
				break;
			}
			}
			switch (coord->type) {
			case COORDTYPE_DEST:
			case COORDTYPE_STARTDEST:
				endPosition = &endPositions[slot];
				*endPosition = coord->endPos;
				break;
			}
		}
		member->movementState = MOVESTATE_UNDEF;
		member->inputRecord = NULL;
		member->path = NULL;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_TEAM_BASE), cmd->args[3].i);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_BACKTAG_BASE), cmd->args[4].i);
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_VICTORYDANCE_BASE), cmd->args[5].i);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SPAWNCHOSENCHARACTER: {
		UINT slot = cmd->args[0].i;
		DWORD charId = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_P1));
		if (charId != 0xFFFFFFFF) {
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CHARID_BASE), charId);
			CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
			PlayerStart * member = &perPlayer[slot];
			*member = child->perPlayer[slot];
			int coordIndex = cmd->args[1].i;
			D3DVECTOR * endPosition = NULL;
			member->state = ePLAYERINPUT_PAD;
			member->startFlags = 0;
			member->startSpeed = 0;
			if (coordIndex >= 0) {
				Coordinates * coord = &bin->coordinates[coordIndex];
				switch (coord->type) {
				case COORDTYPE_START:
				case COORDTYPE_STARTDEST: {
					vCopy(&member->startPosition, &coord->startPos);
					vCopy(member->startAngles, coord->startAngles);
					break;
				}
				}
				switch (coord->type) {
				case COORDTYPE_DEST:
				case COORDTYPE_STARTDEST:
					endPosition = &endPositions[slot];
					*endPosition = coord->endPos;
					break;
				}
			}
			member->movementState = MOVESTATE_UNDEF;
			member->inputRecord = NULL;
			member->path = NULL;
			child->perPlayer[slot] = *member;
			g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
			g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CONTROLLER_BASE), 0xFFFFFFFF);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_CAMERAANIMATION_BASE), 0xFFFFFFFF);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_TEAM_BASE), cmd->args[2].i);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_BACKTAG_BASE), cmd->args[3].i);
			g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_VICTORYDANCE_BASE), cmd->args[4].i);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_MOVEPLAYER: {
		UINT slot = cmd->args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		g_lpActMan->SetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE), cmd->args[1].i);
		int coordIndex = g_lpActMan->GetGlobal((eGLOBAL)(slot + eGLOBAL_SPAWNPOSINDEX_BASE));
		D3DVECTOR * endPosition = NULL;
		member->state = ePLAYERINPUT_PAD;
		member->startFlags = 0;
		member->startSpeed = 0;
		if (coordIndex >= 0) {
			Coordinates * coord = &bin->coordinates[coordIndex];
			switch (coord->type) {
			case COORDTYPE_START:
			case COORDTYPE_STARTDEST: {
				vCopy(&member->startPosition, &coord->startPos);
				vCopy(member->startAngles, coord->startAngles);
				break;
			}
			}
			switch (coord->type) {
			case COORDTYPE_DEST:
			case COORDTYPE_STARTDEST:
				endPosition = &endPositions[slot];
				*endPosition = coord->endPos;
				break;
			}
		}
		member->movementState = MOVESTATE_UNDEF;
		member->inputRecord = NULL;
		member->path = NULL;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_ENDPOS), endPosition);
		if (cmd->args[2].i != 0 && IsProfKSettingOn(1, ePROFKPLAYER_NOTFINISHED) != 0) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					if ((Random() & 0x10) != 0) {
						playProfKClip(ePROFKCLIP_NOTFINISHED, player->charID, 0);
					} else {
						playProfKClip(ePROFKCLIP_BATHROOM, player->charID, 0);
					}
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SETPLAYERPATH: {
		UINT slot = cmd->args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		Route * path = &bin->playerPaths[cmd->args[1].i];
		member->state = ePLAYERINPUT_ROUTE;
		member->inputRecord = NULL;
		member->path = path;
		child->perPlayer[slot] = *member;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SETPLAYERRECORDING: {
		UINT slot = cmd->args[0].i;
		CPlayerSlots * child = (CPlayerSlots *)g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		PlayerStart * member = &perPlayer[slot];
		*member = child->perPlayer[slot];
		PlayerStart * recording = bin->recordings[calls[index].args[1].i];
		*member = *recording;
		child->perPlayer[slot] = *recording;
		g_lpActMan->SetGlobalPointer((eGLOBAL)(slot + eGLOBAL_PLAYERSTART_BASE), member);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_REMOVEPLAYER: {
		// deletes the player; the flags are written twice
		CActBase * stateAct = g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
		if (stateAct != NULL) {
			stateAct->SetDelete(stateAct);
			stateAct->SetDeleteChild(stateAct->m_lpChild);
		}
		WriteListenerFlags(cmd);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_GAMEOVER: {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			switch (cmd->args[1].i) {
			case 1:
				state->state = ePLAYERINPUT_LOST;
				break;
			case 2:
				state->state = ePLAYERINPUT_LOST;
				break;
			case 0:
				state->state = ePLAYERINPUT_DEAD;
				break;
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_RESETACTIONCOUNTERS: {
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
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
		CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(cmd->args[0].i + eACTID_PLAYERINPUT_MIN));
		if (state != NULL) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
			if (player != NULL) {
				player->SetCansStaminaItem(cmd->args[1].i, cmd->args[2].i, cmd->args[3].i);
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_SHOWCHARSELECT: {
		new CCharacterSelect(this, eACTID_CHARACTERSELECT, eACTFLAG_NONE,
			&bin->characterPreviewLists[cmd->args[0].i],
			bin->coordinates,
			&bin->playerPaths[cmd->args[1].i], &bin->playerPaths[cmd->args[2].i], &bin->playerPaths[cmd->args[3].i]);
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
			&bin->planeRegions[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVEPLANEREGION:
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
		pickupListsAllocated[cmd->args[0].i] = spawnPickupList(this, &bin->pickupLists[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_REMOVEPICKUPS: {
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
	case CMD_SPAWNSTATIONARYCARS: {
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
				stationaryCarsListsAllocated[cmd->args[0].i].count = bin->stationaryCarsLists[cmd->args[0].i].count;
				stationaryCarsListsAllocated[cmd->args[0].i].items = new eACTID[stationaryCarsListsAllocated[cmd->args[0].i].count];
			}
			StageObjectSpawn * records = bin->stationaryCarsLists[cmd->args[0].i].spawns;
			for (UINT i = 0; i < stationaryCarsListsAllocated[cmd->args[0].i].count; i++, records++) {
				stationaryCarsListsAllocated[cmd->args[0].i].items[i] = manager->SpawnFromRecord(records, 0, 0xFFFFFFFF, -1);
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_REMOVESTATIONARYCARS: {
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
				delete[] stationaryCarsListsAllocated[cmd->args[0].i].items;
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
				objectListsAllocated[cmd->args[0].i].items = new eACTID[objectListsAllocated[cmd->args[0].i].count];
			}
			StageObjectSpawn * spawns = bin->objectLists[cmd->args[0].i].spawns;
			for (UINT i = 0; i < objectListsAllocated[cmd->args[0].i].count; i++) {
				objectListsAllocated[cmd->args[0].i].items[i] = manager->MakeSpawnAction(spawns, bin->objectLists[cmd->args[0].i].count);
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_REMOVEOBJECTS: {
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
				delete[] objectListsAllocated[cmd->args[0].i].items;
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
			&bin->talkCharacters[cmd->args[0].i], cmd->args[0].i, cmd->args[1].i);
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
			pedestrianListsAllocated[cmd->args[0].i] = manager->CreatePeopleList(this, bin->pedestrianLists[cmd->args[0].i].records);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_REMOVEPEDESTRIANS:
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
			&bin->cameraRegions[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVECAMERAREGION:
		if (cameraRegionsAllocated[cmd->args[0].i] != 0) {
			g_CameraRegionManager.freeCameraRegion(cameraRegionsAllocated[cmd->args[0].i]);
			cameraRegionsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_CREATECHALLENGEREGION:
		if (challengeRegionListsAllocated[cmd->args[0].i] != 0) {
			g_ChallengeRegionManager.freeChallengeRegion(challengeRegionListsAllocated[cmd->args[0].i]);
		}
		challengeRegionListsAllocated[cmd->args[0].i] = g_ChallengeRegionManager.AddRegion(
			&bin->challengeRegionLists[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVECHALLENGEREGION:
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
			&bin->deathWarps[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVEDEATHWARP:
		if (deathWarpsAllocated[cmd->args[0].i] != 0) {
			g_DeathWarpManager.freeDeathWarp(deathWarpsAllocated[cmd->args[0].i]);
			deathWarpsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNSOUL:
		if ((int)graffitiSoulsAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)graffitiSoulsAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
		}
		graffitiSoulsAllocated[cmd->args[0].i] = SpawnSoul(this, &bin->graffitiSouls[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVESOUL:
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
	case CMD_CREATEBOXREGION:
		if (boxRegionListsAllocated[cmd->args[0].i] != 0) {
			g_BoxRegionManager.freeBoxRegion((unsigned *)boxRegionListsAllocated[cmd->args[0].i]);
		}
		boxRegionListsAllocated[cmd->args[0].i] = g_BoxRegionManager.AddBoxRegion(
			&bin->boxRegionLists[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVEBOXREGION:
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
			&bin->exitNameRegions[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVEEXITNAMEREGION:
		if (exitNameRegionsAllocated[cmd->args[0].i] != 0) {
			g_ExitNameRegionManager.freeExitNameRegion(exitNameRegionsAllocated[cmd->args[0].i]);
			exitNameRegionsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_CREATERACEPATH:
		if (racePathListsAllocated[cmd->args[0].i] != 0) {
			g_RacePathManager.freeRacePath(racePathListsAllocated[cmd->args[0].i]);
		}
		racePathListsAllocated[cmd->args[0].i] = g_RacePathManager.AddRacePath(
			&bin->racePathLists[cmd->args[0].i], cmd->args[1].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVERACEPATH:
		if (racePathListsAllocated[cmd->args[0].i] != 0) {
			g_RacePathManager.freeRacePath(racePathListsAllocated[cmd->args[0].i]);
			racePathListsAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNMYSTERYTAPE:
		if ((int)mysteryTapesAllocated[cmd->args[0].i] > 0) {
			CActBase * act = g_lpActMan->GetAction((eACTID)mysteryTapesAllocated[cmd->args[0].i]);
			if (act != NULL) {
				act->SetDelete(act);
				act->SetDeleteChild(act->m_lpChild);
			}
		}
		mysteryTapesAllocated[cmd->args[0].i] = SpawnMysteryTape(this, &bin->mysteryTapes[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVEMYSTERYTAPE:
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
		SpawnFlags(this, &bin->flagLists[calls[index].args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVEFLAGS:
		DeleteFlagList();
		WriteListenerFlags(cmd);
		break;
	case CMD_PLACEBALL:
		g_CarriedBall.Activate();
		g_CarriedBall.SetPosition(&bin->deathBalls[calls[index].args[0].i].position);
		WriteListenerFlags(cmd);
		break;
	case CMD_CREATETELEPORTER:
		if (teleportersAllocated[cmd->args[0].i] != 0) {
			g_TeleporterManager.freeTeleporter(teleportersAllocated[cmd->args[0].i]);
		}
		teleportersAllocated[cmd->args[0].i] = g_TeleporterManager.AddTeleporter(
			&bin->teleporters[cmd->args[0].i]);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVETELEPORTER:
		if (teleportersAllocated[cmd->args[0].i] != 0) {
			g_TeleporterManager.freeTeleporter(teleportersAllocated[cmd->args[0].i]);
			teleportersAllocated[cmd->args[0].i] = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNTAGS:
		if (tagListActIDs[cmd->args[0].i] <= 0 || g_lpActMan->GetAction(tagListActIDs[cmd->args[0].i]) == NULL) {
			tagListActIDs[cmd->args[0].i] = spawnTags(this, missionId, stageId,
				&bin->tagLists[cmd->args[0].i]);
		}
		SetTagListMode(tagListActIDs[cmd->args[0].i], 1);
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNTAGSOFF:
		if (tagListActIDs[cmd->args[0].i] <= 0 || g_lpActMan->GetAction(tagListActIDs[cmd->args[0].i]) == NULL) {
			tagListActIDs[cmd->args[0].i] = spawnTags(this, missionId, stageId,
				&bin->tagLists[cmd->args[0].i]);
		}
		SetTagListMode(tagListActIDs[cmd->args[0].i], 0);
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNTAGSKEEPBACK:
		if (tagListActIDs[cmd->args[0].i] <= 0 || g_lpActMan->GetAction(tagListActIDs[cmd->args[0].i]) == NULL) {
			tagListActIDs[cmd->args[0].i] = spawnTags(this, missionId, stageId,
				&bin->tagLists[cmd->args[0].i]);
		}
		SetTagListMode(tagListActIDs[cmd->args[0].i], 2);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVETAGS:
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
	case CMD_UNPAINTTAGS: {
		for (UINT i = 0; i < bin->tagLists[cmd->args[0].i].count; i++) {
			g_SaveData.SetTagCovered(stageId, bin->tagLists[cmd->args[0].i].tags[i].tagIndex, cmd->args[1].i, eMARK_UNPAINTED);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_PAINTTAGS: {
		for (UINT i = 0; i < bin->tagLists[cmd->args[0].i].count; i++) {
			g_SaveData.SetTagCovered(stageId, bin->tagLists[cmd->args[0].i].tags[i].tagIndex, cmd->args[1].i, cmd->args[2].i);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_CLEARHELDSOULS:
		g_SaveData.ClearHeldSouls();
		WriteListenerFlags(cmd);
		break;
	case CMD_RESTOREHELDSOULS:
		g_SaveData.RestoreHeldSouls();
		WriteListenerFlags(cmd);
		break;
	case CMD_SPAWNGRAFFITISOUL:
		// each soul appears once
		if (!g_SaveData.GetSoulSpawned(bin->graffitiSouls[cmd->args[0].i].soulId)) {
			g_SaveData.SetSoulSpawned(bin->graffitiSouls[cmd->args[0].i].soulId);
			WriteListenerFlags(cmd);
			SpawnGraffitiSoulView(this, &bin->graffitiSouls[cmd->args[0].i]);
		}
		return;
	case CMD_SETENEMYGRAPH: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			manager->SetGraph(&bin->enemyGraphs[calls[index].args[0].i]);
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_CLEARENEMYGRAPH: {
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
				list->count = bin->enemyGroupLists[cmd->args[0].i].count;
				enemyGroupListsAllocated[cmd->args[0].i].items = new eACTID[enemyGroupListsAllocated[cmd->args[0].i].count];
			}
			EnemyGroup * group = &bin->enemyGroupLists[cmd->args[0].i];
			for (UINT i = 0; i < enemyGroupListsAllocated[cmd->args[0].i].count; i++) {
				if (cmd->args[1].i != 0) {
					enemyGroupListsAllocated[cmd->args[0].i].items[i] = (eACTID)manager->SpawnMissionObject(this,
						&bin->enemies[group->enemies[i]], 1);
				} else {
					enemyGroupListsAllocated[cmd->args[0].i].items[i] = (eACTID)manager->SpawnMissionObject(this,
						&bin->enemies[group->enemies[i]], 0);
				}
			}
		}
		WriteListenerFlags(cmd);
		break;
	}
	case CMD_WAKEENEMYGROUP: {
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
	case CMD_SENDAWAYENEMYGROUP: {
		CMissionObjectManager * manager = (CMissionObjectManager *)g_lpActMan->GetAction(eACTID_MISSIONOBJECTMANAGER);
		if (manager != NULL) {
			if (enemyGroupListsAllocated[cmd->args[0].i].items != NULL) {
				for (UINT i = 0; i < enemyGroupListsAllocated[cmd->args[0].i].count; i++) {
					manager->SendAway(enemyGroupListsAllocated[cmd->args[0].i].items[i]);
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
			delete[] enemyGroupListsAllocated[cmd->args[0].i].items;
			enemyGroupListsAllocated[cmd->args[0].i].items = NULL;
			enemyGroupListsAllocated[cmd->args[0].i].count = 0;
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_DESPAWNALLENEMYGROUPS:
		for (UINT group = 0; group < bin->enemyGroupListCount; group++) {
			if (enemyGroupListsAllocated[group].items != NULL) {
				for (UINT i = 0; i < enemyGroupListsAllocated[group].count; i++) {
					CActBase * act = g_lpActMan->GetAction(enemyGroupListsAllocated[group].items[i]);
					if (act != NULL) {
						act->SetDelete(act);
						act->SetDeleteChild(act->m_lpChild);
					}
				}
				delete[] enemyGroupListsAllocated[group].items;
				enemyGroupListsAllocated[group].items = NULL;
				enemyGroupListsAllocated[group].count = 0;
			}
		}
		WriteListenerFlags(cmd);
		break;
	case CMD_ADDCAR:
		AddCarToSet(cmd->args[0].i, 0, cmd->args[3].i, cmd->args[2].f, cmd->args[1].f);
		WriteListenerFlags(cmd);
		break;
	case CMD_REMOVECARSET:
		RemoveCarSet((eACTID)cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWTEXT1:
		if ((UINT)cmd->args[11].i > 1) {
			return;
		}
		if (g_Language.Get() == eLANGUAGE_JA) {
			ShowTextMessage(eMESSAGEWINDOW_BOARD, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		} else {
			ShowTextMessage(eMESSAGEWINDOW_BOARD, cmd->args[7].i, cmd->args[10].i, calls[index].args[g_Language.Get()].s, 0);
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
			ShowTextMessage(eMESSAGEWINDOW_BALLOON, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		} else {
			ShowTextMessage(eMESSAGEWINDOW_BALLOON, cmd->args[7].i, cmd->args[10].i, calls[index].args[g_Language.Get()].s, 0);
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
			ShowTextMessage(eMESSAGEWINDOW_CENTRE, 0, cmd->args[7].i, calls[index].args[g_Language.Get()].s, 0);
		} else {
			ShowTextMessage(eMESSAGEWINDOW_CENTRE, 0, cmd->args[9].i, calls[index].args[g_Language.Get()].s, 0);
		}
		showTextActive = 1;
		showTextPageCountdown = showTextPageFrames = cmd->args[8].i;
		currentShowText = cmd;
		showTextSequencing = cmd->args[10].i;
		showTextDelay = cmd->args[11].i;
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWSINGLETEXT1:
		ShowTextMessage(eMESSAGEWINDOW_BOARD, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		showText1Active = 1;
		showText1Ended = 0;
		showText1PageCountdown = showText1PageFrames = cmd->args[9].i;
		showText1Sequencing = SEQUENCE_END;
		showText1Delay = 0;
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWSINGLETRANSMISSION:
		ShowTextMessage(eMESSAGEWINDOW_BALLOON, cmd->args[7].i, cmd->args[8].i, calls[index].args[g_Language.Get()].s, 0);
		transmissionActive = 1;
		transmissionEnded = 0;
		transmissionPageCountdown = transmissionPageFrames = cmd->args[9].i;
		transmissionSequencing = SEQUENCE_END;
		transmissionDelay = 0;
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWSINGLETEXT:
		ShowTextMessage(eMESSAGEWINDOW_CENTRE, 0, cmd->args[7].i, calls[index].args[g_Language.Get()].s, 0);
		showTextActive = 1;
		showTextEnded = 0;
		showTextPageCountdown = showTextPageFrames = cmd->args[8].i;
		showTextSequencing = SEQUENCE_END;
		showTextDelay = 0;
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
	case CMD_SETBGMENABLED:
		g_SaveData.SetBgmEnabled(cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWCOUNTDOWN:
		ShowPlayerCountdown(cmd->args);
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWOVERLAY:
		ScriptShowOverlay(cmd->args);
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWDISC:
		ShowDisc(cmd);
		WriteListenerFlags(cmd);
		break;
	case CMD_HIDEDISC:
		HideDisc(cmd);
		WriteListenerFlags(cmd);
		break;
	case CMD_SHOWSCREENELEMENT:
		ShowScreenElement(cmd);
		WriteListenerFlags(cmd);
		break;
	case CMD_HIDESCREENELEMENT:
		HideScreenElement(cmd);
		WriteListenerFlags(cmd);
		break;
	case CMD_SETPAUSEOPTIONS:
		setPauseOptions(cmd);
		WriteListenerFlags(cmd);
		break;
	case CMD_PREVIEWCHARACTERS:
		new CharPreviewTexture(this, eACTID_CHARPREVIEWTEXTURE, eACTFLAG_CAMERA);
		new CharPreviewView(this, eACTID_CHARPREVIEWVIEW, eACTFLAG_CAMERA);
		WriteListenerFlags(cmd);
		break;
	case CMD_SETEVENTSEEN:
		g_SaveData.SetEventSeen(cmd->args[0].i);
		WriteListenerFlags(cmd);
		break;
	case CMD_PLAYPROFKCOMMENT:
		if (IsProfKSettingOn(0, ePROFKFIRST_AREADONE) != 0) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
			if (state != NULL) {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (player != NULL) {
					if ((Random() & 0x10) != 0) {
						playProfKClip(ePROFKCLIP_DONEWITHAREA, player->charID, 0);
					} else {
						playProfKClip(ePROFKCLIP_SAYSAYONARA, player->charID, 0);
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
int CMission::RunUntilBlockingCmd() {
	Cmd * calls = bin->immediateCmds.cmds;
	while (nextImmediateCmdIndex < bin->immediateCmds.count) {
		if (g_SaveData.CheckFlagConditions(calls[nextImmediateCmdIndex].header.conditions.flags,
				calls[nextImmediateCmdIndex].header.conditions.count)) {
			UINT index = nextImmediateCmdIndex;
			int opcode = calls[index].header.opcode;
			switch (opcode) {
			case CMD_WAITPLAYERFREE:
			case CMD_WAITFRAME:
			case CMD_OPENWINDOWMENU:
			case CMD_PLAYEVENT:
			case CMD_ASKYESNO1:
			case CMD_ASKYESNO0:
			case CMD_ASKYESNO2:
			case CMD_SHOWCOPSPAWN:
				currentBlockingCmd = calls + nextImmediateCmdIndex++;
				return opcode;
			case CMD_SHOWMISSIONSTART:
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
		case CMD_LOADCURRENTPLAYER:
			if (FileCheck(eFILETYPE_CURRENT_PLAYER, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_CURRENT_PLAYER, 0);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADCHARACTER:
			if (FileCheck(eFILETYPE_PLAYER, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_PLAYER, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADENEMY:
			if (FileCheck(eFILETYPE_ENEMY, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_ENEMY, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADSTAGEOBJ:
			if (FileCheck(eFILETYPE_STAGEOBJ, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_STAGEOBJ, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADCAROBJ:
			if (FileCheck(eFILETYPE_CAROBJ, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_CAROBJ, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADTALKEVENT:
			if (FileCheck(eFILETYPE_TALKEVENT, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_TALKEVENT, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADEVENT:
			if (FileCheck(eFILETYPE_EVENT, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_EVENT, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADSPRNORM:
			if (FileCheck(eFILETYPE_SPRNORM, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_SPRNORM, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADMISC:
			if (FileCheck(eFILETYPE_MISC, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_MISC, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADPEOPLE:
			if (FileCheck(eFILETYPE_PEOPLE, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_PEOPLE, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADCHARICON:
			if (FileCheck(eFILETYPE_CHARICON, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_CHARICON, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADEFFECT:
			if (FileCheck(eFILETYPE_EFFECT, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_EFFECT, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADMAP:
			if (FileCheck(eFILETYPE_MAP, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_MAP, calls[pendingNonblockingCmdIndex].args[0].i);
				hasPendingLoaderCmd = 0;
				pendingNonblockingCmdIndex = 0;
			}
			break;
		case CMD_LOADCURRENTCHARICON:
			if (FileCheck(eFILETYPE_CURRENT_CHARICON, calls[pendingNonblockingCmdIndex].args[0].i)) {
				g_SaveData.WriteStateFlags(calls[pendingNonblockingCmdIndex].header.writes.flags, calls[pendingNonblockingCmdIndex].header.writes.count);
				g_ResourceManager.RegisterResource(eFILETYPE_CURRENT_CHARICON, 0);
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
	int opcode = RunUntilBlockingCmd();
	if (opcode >= 0) {
		returnState = STATE_RUN_IMMEDIATE_CMDS;
		SetStateForCmd(opcode);
		return;
	}
	if (index > 0 && bin->immediateCmds.cmds[index - 1].header.opcode == CMD_PLAYEVENT) {
		SkipPlayerInputs();
	}
	nextState = STATE_RUN_CMDS;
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
			g_SaveData.WriteStateFlags(wait->header.writes.flags, wait->header.writes.count);
			pendingWaitCmd = NULL;
		}
	}
	runNonblockingCmds(bin->nonblockingCmds.cmds, bin->nonblockingCmds.count);
}

// Address: 0x0005BAD0
// The default state. Leaves if global 0x19B (exit) is set. Otherwise runs the listener and nonblocking commands and
// starts the next blocking one (return state 0xF). Goes to state 0x6D when a pad is missing and the bin asks to pause
// then.
void CMission::RunCmds() {
	if (g_lpActMan->GetGlobal(eGLOBAL_RESTARTMISSION) != 0) {
		nextState = STATE_RESTART_MISSION;
		return;
	}
	runListenerCmds(bin->listenerCmds.cmds, bin->listenerCmds.count);
	runNonblockingCmdsWithWait();
	// For tests: JSRF_BLOCKING=N starts blocking command N as soon as the mission can, whatever its conditions. Logs
	// all of the mission's blocking commands to choose from.
	static int s_forcedBlocking = getenv("JSRF_BLOCKING") ? atoi(getenv("JSRF_BLOCKING")) : -1;
	static bool s_listed;
	if (s_forcedBlocking >= 0) {
		Cmd * calls = bin->blockingCmds.cmds;
		if (!s_listed)
			for (UINT i = 0; i < bin->blockingCmds.count; i++)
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
		while (s_talkNext < bin->blockingCmds.count && calls[s_talkNext].header.opcode != 0xE7) s_talkNext++;
		if (s_talkNext < bin->blockingCmds.count) {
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
			Cmd * nb = bin->nonblockingCmds.cmds;
			for (UINT i = 0; i < bin->nonblockingCmds.count && !loading; i++)
				loading = nb[i].header.opcode >= CMD_LOADCURRENTPLAYER && nb[i].header.opcode <= CMD_LOADCURRENTCHARICON &&
				          g_SaveData.CheckFlagConditions(nb[i].header.conditions.flags, nb[i].header.conditions.count);
			if (loading) {
				s_loadWait++;
				ready = false;
			}
		}
		// Don't force an ending (E6) to a mission that isn't on the disc (2,10 to 2,25 and 6,35 to 6,50). Reading it
		// fails until the game stops.
		if (ready && forced < bin->blockingCmds.count && calls[forced].header.opcode == 0xE6) {
			MissionExit * exit = &bin->missionExits[calls[forced].args[0].i];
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
		else if (forced < bin->blockingCmds.count && calls[forced].header.opcode != 0xF6 && calls[forced].header.opcode != 0xF9) {
			HostLog("blocking command %u forced (JSRF_BLOCKING)", forced);
			// Clear the overlay, as CMissionWindow does when a scene opens (case 16). A race's markers would keep
			// drawing opponents the scene has freed.
			if (CMissionOverlay * overlay = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONOVERLAY))
				overlay->SetObjects(0xFFF80001, 0, 0);
			currentBlockingCmd = calls + forced;
			returnState = 0xF;
			SetStateForCmd(calls[forced].header.opcode);
			return;
		}
	}
	int opcode = startBlockingCall();
	if (opcode >= 0) {
		returnState = STATE_RUN_CMDS;
		SetStateForCmd(opcode);
		return;
	}
	if (FindUnpluggedController(&activeController) || FindPressedController(&activeController)) {
		if ((bin->missionFlags[1] & (eOVERLAYOBJECT_PAUSECITY | eOVERLAYOBJECT_PAUSEMISSION | eOVERLAYOBJECT_PAUSEUNCOVERED)) && inputsSkipped == 0) {
			if (g_lpActMan->GetAction(eACTID_PAUSESCREEN) == NULL) {
				nextState = STATE_OPEN_PAUSE_MENU;
			}
		}
	}
	UpdateProfKCommentary();
}

// Address: 0x0005BB90
// Runs the listener and nonblocking commands without the blocking ones. If the spawn menu opens, saves the return
// mission and spawn position and goes to state 0x6E, else to 0xF.
void CMission::OpenPauseMenu() {
	runListenerCmds(bin->listenerCmds.cmds, bin->listenerCmds.count);
	runNonblockingCmdsWithWait();
	if (SpawnMenuFromFlags(this, missionId)) {
		g_SaveData.SetReturnMissionNo(idDigits34);
		s_menuSpawn = g_lpActMan->GetGlobal(eGLOBAL_TAGSPAWNPOSINDEX);   // for MenuSpawn
		g_SaveData.SetSpawnPosIndex(s_menuSpawn);
		g_lpTagManager.updateSaveDataTagState();
		g_activeController = activeController;
		nextState = STATE_WAIT_PAUSE_MENU;
		return;
	}
	nextState = STATE_RUN_CMDS;
}

// Address: 0x0005BC20
// Runs the listener and nonblocking commands during a transition (global 0x1A1). Global 0x1AE goes to state 0x6F,
// 0x19C to director function 0x38 through state 0x63. Otherwise ends in state 0x6B if global 0x19B (exit) is set, or
// 0xF.
void CMission::WaitPauseMenu() {
	runListenerCmds(bin->listenerCmds.cmds, bin->listenerCmds.count);
	runNonblockingCmdsWithWait();
	if (g_lpActMan->GetGlobal(eGLOBAL_PAUSEMENUCLOSED) != 0) {
		if (g_lpActMan->GetGlobal(eGLOBAL_CHANGECHARACTER) != 0) {
			nextState = STATE_START_CAN_THROW;
			return;
		}
		// Return to Title in the pause screen (Input/PauseScreenInput.cpp). Like the versus menu's
		// (WaitUncoveredPauseClosed), it ends the mission and goes to sequence step 10, PrepareTitle.
		if (g_lpActMan->GetGlobal((eGLOBAL)0x19D) != 0) {
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			g_lpActMan->SetGlobal((eGLOBAL)0x199, 10);
			nextState = 0x63;
			return;
		}
		if (g_lpActMan->GetGlobal(eGLOBAL_RETURNTOVERSUSMENU) != 0) {
			g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_PrepareVsMenu);
			nextState = STATE_START_QUIT_EXIT;
			return;
		}
		if (g_lpActMan->GetGlobal(eGLOBAL_RESTARTMISSION) != 0) {
			g_lpActMan->setCoveredPauseNextFrame(FALSE);
			nextState = STATE_RESTART_MISSION;
			return;
		}
		g_lpActMan->setCoveredPauseNextFrame(FALSE);
		nextState = STATE_RUN_CMDS;
	}
}

