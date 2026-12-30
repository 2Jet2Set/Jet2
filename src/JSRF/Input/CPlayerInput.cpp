/* Feeds a player from the pad, autoskate, a computer route or a replay, and records input */

#include <string.h>
#include "../Event/PlayerCameraModes.hpp"
#include "PadHost.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"
#include "../Player/PlayerTick.hpp"

// In InputRecord::frames
enum { LAST_RECORD = 0x8000 };

inline void CopyVector(D3DVECTOR * dst, D3DVECTOR * src) {
	*dst = *src;
}

// Address: 0x00257C64
int g_searchNodeCount;
extern "C" int HostFreeCam(void);   // host/input.cpp
BOOL NetRaceHeld();   // Mission/NetRace.cpp

// Address: 0x000A6980
CPlayerInput::CPlayerInput(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, PlayerSetup * slot) :
	CActBase(lpParent, ActID, (eACTFLAG)Flags) {
	this->playerMember = slot->member;
	if (slot->screenIndex != 4) {
		this->cameraActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_PLAYERCAMERA_MIN, eACTID_PLAYERCAMERA_MAX);
	} else {
		this->cameraActID = eACTID_NOTINDEXED;
	}
	slot->cameraActID = this->cameraActID;
	this->childActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_PLAYER_MIN, eACTID_PLAYER_MAX);
	new CPlayer(this, this->childActID, (eACTFLAG)Flags, slot);
	this->state = slot->member->state;
	this->controller = slot->controller;
	this->cutsceneActive = 0;
	this->controllerIndex = slot->controllerIndex;
	this->team = slot->team;
	this->skipInput = FALSE;
	this->route = NULL;
	this->routeEntry = NULL;
	this->sectionRegion = NULL;
	this->pathGraph = -1;
	this->pathGoalNode = -1;
	this->followedPlayer = -1;
	this->willPlayVictoryDance = slot->willPlayVictoryDance;
	this->StartMemberState(slot->member);
	this->dialogueAnimation = g_lpActMan->GetGlobal((eGLOBAL)(this->controllerIndex + eGLOBAL_DIALOGUEANIMATION_BASE));
	this->freeStickAngle = 0;
	this->latestStickAngle = 0;
	this->previousStickAngle = 0;
	this->keepYawFrames = 0;
	TickRateConvert(*(const void * const *)this);
}

// Address: 0x000A6110
// Marks the last record of a recording (state 2) and frees the route section region
CPlayerInput::~CPlayerInput() {
	switch (this->state) {
	case ePLAYERINPUT_RECORD:
		this->record->frames |= LAST_RECORD;
		break;
	}
	if (this->sectionRegion != NULL) {
		g_routeSectionManager.RemoveRegion(this->sectionRegion);
		this->sectionRegion = NULL;
	}
}

// Address: 0x000A6B10
void CPlayerInput::RestartFromSlot(PlayerSetup * slot) {
	this->playerMember = slot->member;
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		this->state = slot->member->state;
		this->record = (InputRecord *)slot->member->inputRecord;
		this->willPlayVictoryDance = slot->willPlayVictoryDance;
		player->ResetAtStart(slot->member, this->willPlayVictoryDance);
		this->StartMemberState(slot->member);
	}
}

// Address: 0x000A6B70
// Whether the path still leads to the target: the goal is in the last node and the player is on the path. Drops the
// path if not.
BOOL CPlayerInput::IsPathStillValid(RouteTarget * target) {
	if (this->pathGraph >= 0) {
		switch (target->goalKind) {
		case RouteTarget::GOAL_OPPONENT:
			if (this->followedPlayer >= 0) {
				CPlayerInput * other = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(this->followedPlayer + eACTID_PLAYERINPUT_MIN));
				if (other != NULL) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(other->childActID);
					if (player != NULL && this->pathGraph >= 0) {
						PathGraph * graph = &target->graphs[this->pathGraph];
						if (IsInVolume(&player->position, &graph->nodes[this->pathGoalNode].volume) && this->IsOnPath(graph)) {
							this->pathGoal = player->position;
							return TRUE;
						}
					}
				}
			}
			break;
		case RouteTarget::GOAL_CARRIER: {
			int index;
			int team;
			if (g_CarriedBall.GetCarrier(&index, &team) && this->followedPlayer >= 0 && index == this->followedPlayer) {
				CPlayerInput * other = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(this->followedPlayer + eACTID_PLAYERINPUT_MIN));
				if (other != NULL) {
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(other->childActID);
					if (player != NULL) {
						PathGraph * graph = &target->graphs[this->pathGraph];
						if (IsInVolume(&player->position, &graph->nodes[this->pathGoalNode].volume) && this->IsOnPath(graph)) {
							this->pathGoal = player->position;
							return TRUE;
						}
					}
				}
			}
			break;
		}
		case RouteTarget::GOAL_BALL: {
			D3DVECTOR goal;
			if (g_CarriedBall.GetPosition(&goal) && this->pathGraph < (int)target->graphCount) {
				PathGraph * graph = &target->graphs[this->pathGraph];
				if (IsInVolume(&goal, &graph->nodes[this->pathGoalNode].volume) && this->IsOnPath(graph)) {
					this->pathGoal = goal;
					return TRUE;
				}
			}
			break;
		}
		}
	}
	this->pathGraph = -1;
	this->pathGoalNode = -1;
	this->followedPlayer = -1;
	return FALSE;
}

// Address: 0x000A6DC0
// Finds the shortest path from the node with from in it to a goal node with to in it
BOOL CPlayerInput::FindPath(RouteTarget * target, D3DVECTOR * from, D3DVECTOR * to) {
	UINT path[0x200];
	float best;
	this->pathNodeCount = 0;
	this->bestPathLength = 100000.0f;
	this->pathGraph = -1;
	this->remainingLengths = (float *)g_scratchPad;
	BOOL found = FALSE;
	for (UINT g = 0; g < target->graphCount; g++) {
		PathGraph * graph = &target->graphs[g];
		if (!this->IsOnGraph(graph) || !this->AreSectionsOpen(graph->sectionIndices, graph->sectionCount)) {
			continue;
		}
		for (UINT i = 0; i < graph->nodeCount; i++) {
			this->remainingLengths[i] = -1.0f;
		}
		for (UINT n = 0; n < graph->nodeCount; n++) {
			PathNode * node = graph->nodes + n;
			if (node->kind == ePATHNODE_GO && IsInVolume(to, &graph->nodes[n].volume)) {
				path[0] = n;
				if (this->SearchGraph(graph, &graph->nodes[n], from, path, 1, 0.0f, to, &best, g)) {
					found = TRUE;
				}
			}
		}
	}
	return found;
}
// Address: 0x000A6F20
// Finds a path to the target if there is none: to the ball (0), its carrier (1) or a random player of another team
// (2)
BOOL CPlayerInput::FindPathToTarget(RouteTarget * target) {
	UINT order[32];
	if (this->pathGraph < 0) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
		if (player != NULL) {
			D3DVECTOR from = player->position;
			switch (target->goalKind) {
			case RouteTarget::GOAL_OPPONENT: {
				UINT i;
				for (i = 0; i < 32; i++) {
					order[i] = i;
				}
				for (i = 0; i < 32; i++) {
					UINT j = (Random() >> 8) & 0x1F;
					UINT other = order[i];
					order[i] = order[j];
					order[j] = other;
				}
				for (i = 0; i < 32; i++) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(order[i] + eACTID_PLAYERINPUT_MIN));
					if (state != NULL && state->controllerIndex != this->controllerIndex && state->team != this->team) {
						CPlayer * other = (CPlayer *)g_lpActMan->GetAction(state->childActID);
						if (other != NULL) {
							g_searchNodeCount = 0;
							if (this->FindPath(target, &from, &other->position)) {
								this->followedPlayer = order[i];
								this->pathGoal = other->position;
								return TRUE;
							}
						}
					}
				}
				break;
			}
			case RouteTarget::GOAL_CARRIER: {
				int index;
				int team;
				if (g_CarriedBall.GetCarrier(&index, &team) && index != this->controllerIndex && team != this->team) {
					CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(index + eACTID_PLAYERINPUT_MIN));
					if (state != NULL) {
						CPlayer * other = (CPlayer *)g_lpActMan->GetAction(state->childActID);
						if (other != NULL && this->FindPath(target, &from, &other->position)) {
							this->followedPlayer = index;
							this->pathGoal = other->position;
							return TRUE;
						}
					}
				}
				break;
			}
			case RouteTarget::GOAL_BALL: {
				D3DVECTOR goal;
				if (g_CarriedBall.GetPosition(&goal) && this->FindPath(target, &from, &goal)) {
					this->pathGoal = goal;
					return TRUE;
				}
				break;
			}
			}
		}
	}
	return FALSE;
}

// Address: 0x000A71A0
// Input for a computer player: keeps or picks a route entry, then steers along its path (type 1) or its condition
// graph (type 0)
void CPlayerInput::FillComputerInput(InputRecord * input) {
	input->stickAngle = 0;
	input->stickMagnitude = 0;
	input->buttons = 0;
	input->frames = 1;
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player == NULL) {
		return;
	}
	if (this->routeEntry != NULL) {
		BOOL keep = TRUE;
		switch (this->routeEntry->type) {
		case RouteEntry::ENTRY_TARGET:
			if (!this->IsPathStillValid((RouteTarget *)this->routeEntry->content)) {
				keep = FALSE;
			}
			break;
		case RouteEntry::ENTRY_GRAPH:
			if (!this->IsConditionMet((PathGraph *)this->routeEntry->content)) {
				keep = FALSE;
			}
			break;
		}
		if (!keep) {
			this->routeEntry = NULL;
		}
	}
	if (this->routeEntry == NULL && this->route != NULL) {
		for (UINT i = 0; i < this->route->entryCount; i++) {
			if (this->routeEntry != NULL) {
				break;
			}
			switch (this->route->entries[i].type) {
			case RouteEntry::ENTRY_TARGET:
				if (this->FindPathToTarget((RouteTarget *)this->route->entries[i].content)) {
					this->routeEntry = &this->route->entries[i];
				}
				break;
			case RouteEntry::ENTRY_GRAPH:
				if (this->IsConditionMet((PathGraph *)this->route->entries[i].content)) {
					PathGraph * graph = (PathGraph *)this->route->entries[i].content;
					if (this->IsOnGraph(graph) && this->AreSectionsOpen(graph->sectionIndices, graph->sectionCount)) {
						this->routeEntry = &this->route->entries[i];
					}
				}
				break;
			}
		}
	}
	if (this->routeEntry == NULL) {
		return;
	}
	switch (this->routeEntry->type) {
	case RouteEntry::ENTRY_TARGET: {
		RouteTarget * target = (RouteTarget *)this->routeEntry->content;
		PathGraph * graph = &target->graphs[this->pathGraph];
		for (int k = 0; k < this->pathNodeCount; k++) {
			PathNode * node = &graph->nodes[this->pathNodes[k]];
			if (IsInVolume(&player->position, &node->volume)) {
				if (this->pathGoalNode == this->pathNodes[k] && node->kind == ePATHNODE_GO) {
					input->stickAngle = xyToAngle(this->pathGoal.x - player->position.x, this->pathGoal.z - player->position.z);
					input->stickMagnitude = (int)(node->stickMagnitude * 65535.0f);
					this->nodeFlags = node->flags;
				} else {
					switch (node->kind) {
					case ePATHNODE_END:
						this->routeEntry = NULL;
						break;
					case ePATHNODE_JUMP:
						input->stickAngle = xyToAngle(node->position.x - player->position.x, node->position.z - player->position.z);
						input->stickMagnitude = (int)(node->stickMagnitude * 65535.0f);
						switch (player->movementState) {
						case MOVESTATE_SKATE:
							if (!(player->frameCounter & 1)) {
								break; // every other frame, so that the button is pressed anew
							}
						default:
							input->buttons |= ePLAYERBUTTON_JUMP;
						}
						this->nodeFlags = node->flags;
						break;
					case ePATHNODE_GO:
						input->stickAngle = xyToAngle(node->position.x - player->position.x, node->position.z - player->position.z);
						input->stickMagnitude = (int)(node->stickMagnitude * 65535.0f);
						this->nodeFlags = node->flags;
						break;
					}
				}
				break;
			}
		}
		for (UINT n = 0; n < graph->nodeCount; n++) {
			if (IsInVolume(&player->position, &graph->nodes[n].volume)) {
				PathNode * node = &graph->nodes[n];
				if (this->AreSectionsOpen(node->sectionIndices, node->sectionCount) && node->kind == ePATHNODE_BOOST) {
					input->buttons |= ePLAYERBUTTON_BOOST;
					return;
				}
			}
		}
		break;
	}
	case RouteEntry::ENTRY_GRAPH: {
		PathGraph * graph = (PathGraph *)this->routeEntry->content;
		for (UINT n = 0; n < graph->nodeCount; n++) {
			PathNode * node = &graph->nodes[n];
			if (!IsInVolume(&player->position, &node->volume)) {
				continue;
			}
			switch (node->kind) {
			case ePATHNODE_JUMP:
				input->stickAngle = xyToAngle(node->position.x - player->position.x, node->position.z - player->position.z);
				input->stickMagnitude = (int)(node->stickMagnitude * 65535.0f);
				switch (player->movementState) {
				case MOVESTATE_SKATE:
					if (!(player->frameCounter & 1)) {
						break;
					}
				default:
					input->buttons |= ePLAYERBUTTON_JUMP;
				}
				this->nodeFlags = node->flags;
				break;
			case ePATHNODE_GO:
				input->stickAngle = xyToAngle(node->position.x - player->position.x, node->position.z - player->position.z);
				input->stickMagnitude = (int)(node->stickMagnitude * 65535.0f);
				this->nodeFlags = node->flags;
				break;
			case ePATHNODE_END:
				goto drop;
			default:
				continue;
			}
			for (UINT m = 0; m < graph->nodeCount; m++) {
				PathNode * button = &graph->nodes[m];
				if (button->kind == ePATHNODE_BOOST && IsInVolume(&player->position, &button->volume) && this->AreSectionsOpen(button->sectionIndices, button->sectionCount)) {
					input->buttons |= ePLAYERBUTTON_BOOST;
					return;
				}
			}
			return;
		}
	drop:
		this->routeEntry = NULL;
		break;
	}
	}
}

// Address: 0x000A76E0
// Reads the input for the current state, records or replays it, and gives the player the stick and buttons
void CPlayerInput::Exec0Default() {
	// Between 60 Hz frames only the pad of a player in play is read again. A frame whose input is skipped is skipped
	// on all its ticks, or the stick would flick on and off.
	CPlayer * skipper = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (this->m_ActID == eACTID_PLAYERINPUT_MIN && NetRaceHeld()) this->skipInput = TRUE;
	if (g_tick60 && skipper != NULL) {
		PlayerTickOf(skipper)->inputSkipped = this->skipInput;
	}
	if (!g_tick60 && (this->state != 0 || this->controller == -1 || this->cutsceneActive != 0 || this->skipInput != 0
		|| (skipper != NULL && PlayerTickOf(skipper)->inputSkipped))) {
		this->buttonMask &= ~0xFF0000;
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
		if (player != NULL) {
			PlayerTickPresses(player, 0);
		}
		return;
	}
	InputRecord input;
	memset(&input, 0, sizeof(input));
	this->nodeFlags = 0;
	this->buttonMask = 0;
	this->rightStickY = 0.0f;
	this->rightStickX = 0.0f;
	input.buttons = 0;
	if (this->cutsceneActive != 0) {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
		if (player != NULL && player->cameraMode != CAMMODE_CUTSCENE && g_lpActMan->GetGlobal(eGLOBAL_COUNTDOWN) == 0) {
			this->cutsceneActive = 0;
			player->EnterSkate(eLANDING_NONE);
		}
	} else {
		int animation = g_tick60 ? g_lpActMan->GetGlobal((eGLOBAL)(this->controllerIndex + eGLOBAL_CAMERAANIMATION_BASE)) : -1;
		if (animation >= 0) {
			this->cutsceneActive = 1;
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
			if (player != NULL) {
				player->EnterCutscene();
			}
			PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
			if (camera != NULL) {
				camera->animationIndex = animation;
			}
			g_lpActMan->SetGlobal((eGLOBAL)(this->controllerIndex + eGLOBAL_CAMERAANIMATION_BASE), -1);
		} else if (g_tick60 && g_lpActMan->GetGlobal(eGLOBAL_COUNTDOWN)) {
			this->cutsceneActive = 1;
		}
		if (this->cutsceneActive == 0 && this->skipInput == 0) {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
			if (g_tick60 && player != NULL && player->teleporterMember != NULL && player->teleporterMember->crossed != 0 && player->teleported == 0) {
				CopyVector(&this->autoskateTarget, &player->teleporterMember->end);
				this->playerMember->startPosition.x = player->teleporterMember->start.x;
				this->playerMember->startPosition.y = player->teleporterMember->start.y;
				this->playerMember->startPosition.z = player->teleporterMember->start.z;
				this->playerMember->startAngles[0] = 0;
				this->playerMember->startAngles[1] = xyToAngle(this->autoskateTarget.x - this->playerMember->startPosition.x, this->autoskateTarget.z - this->playerMember->startPosition.z);
				this->playerMember->startAngles[2] = 0;
				player->ResetAtStart(this->playerMember, this->willPlayVictoryDance);
				player->teleported = 1;
				player->teleportCameraPosition = player->teleporterMember->cameraPosition;
				this->state = ePLAYERINPUT_TELEPORTED;
			}
			switch (this->state) {
			case ePLAYERINPUT_PAD:
			case ePLAYERINPUT_RECORD:
				if (this->controller != -1) {
					PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
					CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
					UINT pad = g_padIndices[this->controller];
					if (player != NULL && camera != NULL) {
						if (camera->hasKeptYaw != 0) {
							if (this->keepYawFrames > 0) {
								if (g_tick60 && --this->keepYawFrames == 0) {
									camera->hasKeptYaw = 0;
								}
							} else {
								int angle = g_inputs[pad].lStickAngle + camera->keptYaw;
								if (ABS(AngleDiff(angle, this->freeStickAngle)) > 0xE38) {
									this->keepYawFrames = 6;
								}
							}
							if (ABS(AngleDiff(camera->keptYaw, camera->viewYaw)) < 0xE38) {
								camera->hasKeptYaw = 0;
							}
							if (g_inputs[pad].lStickMagnitude == 0.0f) {
								camera->hasKeptYaw = 0;
							}
							input.stickAngle = (WORD)this->previousStickAngle;
						} else {
							int viewYaw = camera->viewYaw;
							int angle = g_inputs[pad].lStickAngle + viewYaw;
							int turn = AngleDiff(viewYaw, angle);
							if (ABS(turn) < 0x2AAA) {
								float t = turn * (1.0f / 10922.0f);
								t = t < 0.0f ? -(t * t) : t * t;
								input.stickAngle = (WORD)viewYaw - (WORD)(int)(t * -10922.0f);
							} else {
								input.stickAngle = (WORD)angle;
							}
							this->freeStickAngle = angle;
							this->previousStickAngle = this->latestStickAngle;
							this->latestStickAngle = angle;
							this->keepYawFrames = 0;
						}
					}
					if (g_inputs[pad].lStickMagnitude == 0.0f) {
						input.stickAngle = 0;
					}
					input.stickMagnitude = (WORD)(int)(g_inputs[pad].lStickMagnitude * 65535.0f);
					UINT held = g_inputs[pad].heldButtonMask;
					input.buttons = 0;
					input.frames = 1;
					if (held & ePAD_A) {
						input.buttons = ePLAYERBUTTON_JUMP;
					}
					if (held & ePAD_B) {
						input.buttons |= ePLAYERBUTTON_BOOST;
					}
					if (held & ePAD_X) {
						input.buttons |= ePLAYERBUTTON_XTRICK;
					}
					if (held & ePAD_Y) {
						input.buttons |= ePLAYERBUTTON_YTRICK;
					}
					if (held & ePAD_RTRIGGER) {
						input.buttons |= ePLAYERBUTTON_SPRAY;
					}
					if (held & ePAD_LTHUMB) {
						input.buttons |= ePLAYERBUTTON_SLIDE;
					}
					if (g_inputs[pad].pressedButtonMask & ePAD_LTRIGGER) {
						this->buttonMask |= ePLAYERBUTTON_CAMERAPRESSED;
					}
					// Right stick dead zone: 0 below 0.25, 1 above 0.7, linear between
					float x = g_inputs[pad].rStickX2;
					if (x > 0.0f) {
						if (x < 0.25f) {
							x = 0.0f;
						} else if (x > 0.7f) {
							x = 1.0f;
						} else {
							x = (x - 0.25f) * 2.22222233f;
						}
					} else if (x < 0.0f) {
						if (x > -0.25f) {
							x = 0.0f;
						} else if (x < -0.7f) {
							x = -1.0f;
						} else {
							x = (x + 0.25f) * 2.22222233f;
						}
					}
					this->rightStickX = x;
					float y = g_inputs[pad].rStickY1;
					if (y > 0.0f) {
						if (y < 0.25f) {
							y = 0.0f;
						} else if (y > 0.7f) {
							y = 1.0f;
						} else {
							y = (y - 0.25f) * 2.22222233f;
						}
					} else if (y < 0.0f) {
						if (y > -0.25f) {
							y = 0.0f;
						} else if (y < -0.7f) {
							y = -1.0f;
						} else {
							y = (y + 0.25f) * 2.22222233f;
						}
					}
					this->rightStickY = y;
				}
				break;
			case ePLAYERINPUT_AUTOSKATE: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL) {
					if (vDist(&this->autoskateTarget, &player->position) < 5.0f) {
						this->state = ePLAYERINPUT_PAD;
					}
					input.stickAngle = xyToAngle(this->autoskateTarget.x - player->position.x, this->autoskateTarget.z - player->position.z);
					input.stickMagnitude = 0xFFFF;
					input.buttons = 0;
					input.frames = 1;
				}
				break;
			}
			case ePLAYERINPUT_TELEPORTED: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL) {
					if (vDist(&this->autoskateTarget, &player->position) < 5.0f) {
						this->state = ePLAYERINPUT_PAD;
						player->teleported = 0;
					}
					input.stickAngle = xyToAngle(this->autoskateTarget.x - player->position.x, this->autoskateTarget.z - player->position.z);
					input.stickMagnitude = 0xFFFF;
					input.buttons = 0;
					input.frames = 1;
				}
				break;
			}
			case ePLAYERINPUT_ROUTE:
				this->FillComputerInput(&input);
				break;
			case ePLAYERINPUT_VICTORY: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL && player->movementState != MOVESTATE_VICTORY) {
					player->victory();
				}
				break;
			}
			case ePLAYERINPUT_DEAD: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL && player->movementState != MOVESTATE_DEAD) {
					player->die(ePLAYERANIMATION_DIE);
				}
				break;
			}
			case ePLAYERINPUT_LOST: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL && player->movementState != MOVESTATE_LOSE) {
					player->lose();
				}
				break;
			}
			case ePLAYERINPUT_TALK: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL && player->movementState != MOVESTATE_TALK) {
					player->talk();
				}
				break;
			}
			case ePLAYERINPUT_TALKWAIT: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL && player->movementState != MOVESTATE_TALKWAIT) {
					player->EnterTalkWait(0);
				}
				break;
			}
			case ePLAYERINPUT_TALKTURN: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL && player->movementState != MOVESTATE_TALKTURN) {
					player->EnterTalkTurn();
				}
				break;
			}
			case ePLAYERINPUT_EVENT: {
				CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
				if (player != NULL && player->movementState != MOVESTATE_EVENT) {
					player->EnterEvent();
				}
				break;
			}
			}
		}
	}
	switch (this->state) {
	default: {
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
		if (player != NULL) {
			player->UseDefaultStats(FALSE);
		}
		break;
	}
	case ePLAYERINPUT_RECORD: {
		if (this->atRecordStart) {
			*this->record = input;
			this->recordFramesLeft = 1;
			this->record->frames = (WORD)this->recordFramesLeft;
			this->atRecordStart = FALSE;
		} else if (this->record->stickAngle == input.stickAngle && this->record->stickMagnitude == input.stickMagnitude
			&& this->record->buttons == input.buttons && this->record->frames < 0x7FFF) {
			this->record->frames = (this->record->frames & 0x7FFF) + 1;
		} else {
			this->record++;
			this->recordFramesLeft++;
			this->playerMember->recordOffset += sizeof(InputRecord);
			*this->record = input;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
		if (player != NULL) {
			player->UseDefaultStats(TRUE);
		}
		break;
	}
	case ePLAYERINPUT_REPLAY: {
		if (this->atRecordStart) {
			this->recordFramesLeft = this->record->frames & ~LAST_RECORD;
			input = *this->record;
			this->atRecordStart = FALSE;
		} else if (--this->recordFramesLeft == 0) {
			if (this->record->frames & LAST_RECORD) {
				UINT sequence = g_lpActMan->GetGlobal(eGLOBAL_MISSIONMODE);
				if (sequence >= eMISSIONMODE_KEYRECORDER && sequence <= eMISSIONMODE_KEYRECORDERMISSION) {
					this->SetDelete(this);
					this->SetDeleteChild(this->m_lpChild);
				} else {
					this->state = ePLAYERINPUT_REPLAYOVER;
				}
			} else {
				this->record++;
				this->recordFramesLeft = this->record->frames & ~LAST_RECORD;
				input = *this->record;
			}
		} else {
			input = *this->record;
		}
		CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
		if (player != NULL) {
			player->UseDefaultStats(TRUE);
		}
		break;
	}
	}
	if (HostFreeCam()) {   // the free camera has the pad
		input.stickMagnitude = 0;
		input.buttons = 0;
	}
	this->stickAngle = input.stickAngle;
	this->stickMagnitude = (int)input.stickMagnitude * 1.52590219e-05f;
	this->buttonMask |= input.buttons;
	UINT pressed = ~this->lastInput.buttons & input.buttons;
	if (pressed & ePLAYERBUTTON_JUMP) {
		this->buttonMask |= ePLAYERBUTTON_JUMPPRESSED;
	}
	if (pressed & ePLAYERBUTTON_BOOST) {
		this->buttonMask |= ePLAYERBUTTON_BOOSTPRESSED;
	}
	if (pressed & ePLAYERBUTTON_YTRICK) {
		this->buttonMask |= ePLAYERBUTTON_YTRICKPRESSED;
	}
	if (pressed & ePLAYERBUTTON_XTRICK) {
		this->buttonMask |= ePLAYERBUTTON_XTRICKPRESSED;
	}
	if (pressed & ePLAYERBUTTON_SPRAY) {
		this->buttonMask |= ePLAYERBUTTON_SPRAYPRESSED;
	}
	if (pressed & ePLAYERBUTTON_SLIDE) {
		this->buttonMask |= ePLAYERBUTTON_SLIDEPRESSED;
	}
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		// presses for what the player does only on the 60 Hz frames (PlayerTick.hpp)
		PlayerTickPresses(player, this->buttonMask);
	}
	if (player != NULL && g_tick60) {
		this->playerMember->state = ePLAYERINPUT_PAD;
		this->playerMember->startFlags = 0;
		this->playerMember->startSpeed = player->speedForwards;
		switch (player->movementState) {
		case MOVESTATE_DROWN:
		case MOVESTATE_PITTOSTART:
		case MOVESTATE_PIT:
			this->playerMember->startPosition.x = player->respawnPosition.x;
			this->playerMember->startPosition.y = player->respawnPosition.y;
			this->playerMember->startPosition.z = player->respawnPosition.z;
			this->playerMember->startAngles[0] = player->respawnAngles[0];
			this->playerMember->startAngles[1] = player->respawnAngles[1];
			this->playerMember->startAngles[2] = player->respawnAngles[2];
			break;
		default:
			this->playerMember->startPosition.x = player->position.x;
			this->playerMember->startPosition.y = player->position.y;
			this->playerMember->startPosition.z = player->position.z;
			this->playerMember->startAngles[0] = player->angles[0];
			this->playerMember->startAngles[1] = player->angles[1];
			this->playerMember->startAngles[2] = player->angles[2];
			break;
		}
		this->playerMember->movementState = MOVESTATE_UNDEF;
		this->playerMember->inputRecord = NULL;
		this->playerMember->path = NULL;
	}
	this->skipInput = FALSE;
	this->lastInput = input;
}

// Address: 0x000A6190
void CPlayerInput::ResetState() {
	this->state = ePLAYERINPUT_PAD;
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		player->EnterSkate(eLANDING_NONE);
	}
}

// Address: 0x000A61C0
// Starts a replay (1), a recording (2) or the member's route (4)
void CPlayerInput::StartMemberState(PlayerStart * member) {
	switch (this->state) {
	case ePLAYERINPUT_REPLAY:
		this->record = (InputRecord *)member->inputRecord;
		break;
	case ePLAYERINPUT_RECORD:
		this->playerMember->recordOffset = 0;
		this->record = (InputRecord *)member->inputRecord;
		break;
	case ePLAYERINPUT_ROUTE:
		this->route = member->path;
		if (this->sectionRegion != NULL) {
			g_routeSectionManager.RemoveRegion(this->sectionRegion);
			this->sectionRegion = NULL;
		}
		if (this->route->sections != NULL) {
			this->sectionRegion = g_routeSectionManager.AddSectionRegion(this->route->sections, this->route->sectionCount, this->controllerIndex, this->team);
		}
		break;
	}
	memset(&this->lastInput, 0, sizeof(this->lastInput));
	this->atRecordStart = TRUE;
	this->nodeFlags = 0;
}

// Address: 0x000A6270
// Turns the player towards the point, in the player's tilted frame
void CPlayerInput::TurnTowards(D3DVECTOR * point, int state, int animation) {
	this->state = state;
	this->dialogueAnimation = animation;
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		D3DVECTOR local;
		D3DVECTOR d;
		vDiff(&d, point, &player->position);
		PushIdentityMatrix();
		RotateX(player->angles[0]);
		RotateZ(player->angles[2]);
		TransposeMatrix();
		TransformNormal(&local, &d);
		PopMatrix();
		player->talkAngle = ATan(local.x, local.z);
		player->drawAngles[0] = player->angles[0];
		player->drawAngles[2] = player->angles[2];
		player->speedForwards = 0.0f;
		player->verticalSpeed = 0.0f;
	}
}

// Address: 0x000A6340
void CPlayerInput::SetDialogueState(int State, int animation) {
	this->state = State;
	this->dialogueAnimation = animation;
}

// Address: 0x000A6360
void CPlayerInput::setAutoskate(D3DVECTOR * target) {
	this->state = ePLAYERINPUT_AUTOSKATE;
	this->autoskateTarget = *target;
}

// Address: 0x000A6390
void CPlayerInput::setWillPlayVictoryDance(BOOL bVal) {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		player->willPlayVictoryDance = bVal;
	}
}

// Address: 0x000A63C0
void CPlayerInput::RequestVictoryAnimation() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		player->victoryAnimationRequested = 1;
	}
}

// Address: 0x000A63F0
void CPlayerInput::SkipInput() {
	this->skipInput = TRUE;
}

// Address: 0x000A6400
// Condition of a route entry: always (0), FlagsTaken equals the value (1), our team carries the ball (2) or another
// team does (3)
BOOL CPlayerInput::IsConditionMet(PathGraph * condition) {
	switch (condition->condition) {
	case ePATHCONDITION_ALWAYS:
		return TRUE;
	case ePATHCONDITION_FLAGSTAKEN:
		if (FlagsTaken() == condition->conditionValue) {
			return TRUE;
		}
		break;
	case ePATHCONDITION_OWNBALL:
		if (g_CarriedBall.IsCarriedByTeam(this->team)) {
			return TRUE;
		}
		break;
	case ePATHCONDITION_OTHERBALL: {
		int player;
		int team;
		if (g_CarriedBall.GetCarrier(&player, &team) && team != this->team) {
			return TRUE;
		}
		break;
	}
	}
	return FALSE;
}

// Address: 0x000A6490
BOOL CPlayerInput::IsOnPath(PathGraph * graph) {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		for (UINT i = 0; i < this->pathNodeCount; i++) {
			PathNode * node = &graph->nodes[this->pathNodes[i]];
			if (IsInVolume(&player->position, &node->volume)) {
				return TRUE;
			}
		}
	}
	return FALSE;
}

// Address: 0x000A6510
// Depth-first search from node to the node with from in it. path holds the first depth nodes and length their length.
// A path shorter than bestPathLength replaces the current one. remainingLengths caches each node's remaining length
// (negative: not searched, 0: no way). *best gets the shortest one.
BOOL CPlayerInput::SearchGraph(PathGraph * graph, PathNode * node, D3DVECTOR * from, UINT * path, UINT depth, float length, D3DVECTOR * to, float * best, int graphIndex) {
	BOOL found = FALSE;
	float shortest = 0.0f;
	g_searchNodeCount++;
	if (depth < 0x200) {
		if (IsInVolume(from, &node->volume)) {
			float dist = vDist(from, to);
			*best = dist;
			dist += length;
			if (dist < this->bestPathLength) {
				for (UINT i = 0; i < depth; i++) {
					this->pathNodes[i] = path[i];
				}
				this->pathGoalNode = path[0];
				this->bestPathLength = dist;
				this->pathNodeCount = depth;
				this->pathGraph = graphIndex;
				return TRUE;
			}
			return FALSE;
		}
		for (UINT j = 0; j < node->neighbourCount; j++) {
			UINT k;
			for (k = 0; k < depth; k++) {
				if (path[k] == node->neighbours[j]) {
					break;
				}
			}
			if (k < depth) {
				continue;
			}
			path[depth] = node->neighbours[j];
			if (this->remainingLengths[path[depth]] != 0.0f) {
				float next = vDist(&graph->nodes[path[depth]].position, to) + length;
				if (this->remainingLengths[path[depth]] < 0.0f) {
					float rest;
					PathNode * child = &graph->nodes[path[depth]];
					if (this->SearchGraph(graph, child, from, path, depth + 1, next, &child->position, &rest, graphIndex)) {
						found = TRUE;
						if (rest == 0.0f) {
							this->remainingLengths[path[depth]] = 0.0f;
						} else {
							this->remainingLengths[path[depth]] = rest;
							if (shortest == 0.0f) {
								shortest = rest;
							} else if (shortest > rest) {
								shortest = rest;
							}
						}
					} else {
						this->remainingLengths[path[depth]] = 0.0f;
					}
				} else {
					float total = next + this->remainingLengths[path[depth]];
					if (total < this->bestPathLength) {
						float rest;
						shortest = this->remainingLengths[path[depth]];
						if (this->pathGraph == graphIndex) {
							UINT n = path[depth];
							for (k = 0; k < this->pathNodeCount; k++) {
								if (this->pathNodes[k] == n) {
									break;
								}
							}
							if (k < this->pathNodeCount) {
								for (UINT m = k; m < this->pathNodeCount; m++) {
									path[depth + m - k] = this->pathNodes[m];
								}
								this->pathNodeCount += depth - k;
								for (UINT m2 = 0; m2 < this->pathNodeCount; m2++) {
									this->pathNodes[m2] = path[m2];
								}
								this->pathGoalNode = path[0];
								this->bestPathLength = total;
								found = TRUE;
								continue;
							}
							PathNode * child = &graph->nodes[n];
							if (this->SearchGraph(graph, child, from, path, depth + 1, next, &child->position, &rest, graphIndex)) {
								found = TRUE;
							}
						} else {
							PathNode * child = &graph->nodes[path[depth]];
							if (this->SearchGraph(graph, child, from, path, depth + 1, next, &child->position, &rest, graphIndex)) {
								found = TRUE;
							}
						}
					}
				}
			}
		}
	}
	if (found) {
		*best = shortest;
	} else {
		*best = 0.0f;
	}
	return found;
}

// Address: 0x000A68D0
// Whether the player is in a goal node (kind 0 or 1)
BOOL CPlayerInput::IsOnGraph(PathGraph * graph) {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(this->childActID);
	if (player != NULL) {
		for (UINT i = 0; i < graph->nodeCount; i++) {
			if (graph->nodes[i].kind <= ePATHNODE_JUMP && IsInVolume(&player->position, &graph->nodes[i].volume)) {
				return TRUE;
			}
		}
	}
	return FALSE;
}

// Address: 0x000A6950
inline BOOL CPlayerInput::AreSectionsOpen(int * sectionIndices, int sectionCount) {
	if (this->sectionRegion != NULL) {
		return !g_routeSectionManager.AreSectionsClosed(this->sectionRegion, sectionIndices, sectionCount);
	}
	return TRUE;
}

// Address: 0x000A6AF0
// CPlayerInput::`scalar deleting destructor', generated with the vtable.

// By CPlayerInput::controller. 4 is the active controller, as g_activeControllerInput lies behind g_inputs.
// Address: 0x00215770
UINT g_padIndices[8] = { 0, 1, 2, 3, 4, 0, 0, 0 };
