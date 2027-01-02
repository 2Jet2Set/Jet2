#include "../Menu/CUncoveredPauseMenu.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Stage/CStageRegions.hpp"
#include "Files.hpp"
#include "FileTypeReaders.hpp" // DemoEntry, DemoCamEntry (WideDemo.hpp)
#include "../Core/KeyframeAnimation.hpp"
#include "../Mission/CMission.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0007AB40
// Opens (frames 0 to 30), fades the text in, reads input and pulses the highlight, cross-fades between selections,
// then fades out and closes
void CUncoveredPauseMenu::Exec0UncoveredPause() {
	switch (this->state) {
	case STATE_NEW:
		this->selection = 1;
	case STATE_OPENS:
		this->frame += 1.0f;
		if (!(this->frame < 30.0f)) {
			this->frame = 29.0f;
			this->state = STATE_FADES_IN;
			this->alpha = 0;
		}
		break;
	case STATE_FADES_IN:
		this->alpha += (int)((0xFF - this->alpha) * 0.5f);   // a negative float cast to UINT is undefined, and came out 0
		if (this->alpha >= 0xFA) {
			this->state = STATE_READS_INPUT;
		}
		break;
	case STATE_READS_INPUT:
		if (!this->ShowReconnectMessage()) {
			if (this->mode == 0) {
				this->ReadInput();
			} else {
				this->ReadAllControllers();
			}
			this->angle += DegreesToAngle(90.0f) / 20;
			this->highlight[this->selection] = 63 + (int)((Cos(this->angle) + 1.0f) * 96.0f);
			this->highlight[this->selection] = ClampUnsigned(this->highlight[this->selection], 0, 0xFF);
		}
		break;
	case STATE_MOVES_SELECTION:
		this->fade += 0.1f;
		this->alpha = LerpColour(0xFF, 0, this->fade);
		this->alphaNext = LerpColour(0, 0xFF, this->fade);
		if (this->fade >= 1.0f) {
			this->state = STATE_READS_INPUT;
			this->selection = this->selectionNext;
			this->selectionNext = 0;
			this->fade = 0.0f;
			this->alphaNext = 0;
			this->alpha = 0xFF;
		}
		break;
	case STATE_FADES_OUT:
		this->alpha -= (UINT)(this->alpha * 0.5f);
		if (this->alpha < 10) {
			this->alpha = 0;
			this->state = STATE_CLOSES;
		}
		break;
	case STATE_CLOSES:
		this->frame -= 1.0f;
		if (this->frame <= 0.0f) {
			this->frame = 0.0f;
			this->state = STATE_ENDS;
		}
		break;
	case STATE_WAITS_FOR_MESSAGE:
		if (IsMessageBoxAbsent()) {
			this->state = STATE_READS_INPUT;
		}
		break;
	case STATE_ENDS:
		DELETE_ACTION(this);
		break;
	}
}

// Address: 0x0007AE10
CPlayDemo::CPlayDemo(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD unused) : CActBase(lpParent, ActID, ActFlag) {
	if (g_lpActMan->GetGlobal(eGLOBAL_ISENDING)) {
		this->file = (LoadedDemo *)FileGet(eFILETYPE_ENDING, 0, eENDINGDATA_DEMO, 0);
		this->faded = TRUE;
	} else {
		this->file = (LoadedDemo *)FileGet(eFILETYPE_TITLE, 0, eTITLEDATA_DEMO, 0);
		this->faded = FALSE;
		g_lpActMan->SetGlobal(eGLOBAL_CHARID_P1, this->file->charIds[0] - 1);
		g_lpActMan->SetGlobal(eGLOBAL_CHARID_P2, this->file->charIds[1] - 1);
		g_lpActMan->SetGlobal(eGLOBAL_CHARID_P3, this->file->charIds[2] - 1);
		g_lpActMan->SetGlobal(eGLOBAL_CHARID_P4, this->file->charIds[3] - 1);
	}
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, this->file->bytes[1]);
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, this->file->missionCode & 0xFF);
	MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
	this->index = 0;
	this->timer = 0;
	this->first = TRUE;
	this->loading = TRUE;
	this->waiting = TRUE;
}

// Address: 0x0007B850
CDemoCamera::CDemoCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DemoCamEntry * entries, DWORD entryCount) : CDrawBase(lpParent, ActID, ActFlag) {
	this->entries = entries;
	this->entry = 0;
	this->entryFrame = 0;
	this->keyTime = 0;
	this->ready = FALSE;
	this->entryCount = entryCount;
}

// A stall leaves the picture behind the song, and every cut after it late
double GetMusicSeconds();
void HostCatchUp(double late);   // host/device.cpp
static void KeepWithSong(int frame) {
	double late = GetMusicSeconds() - frame / 59.94;
	static bool behind;
	behind = late > (behind ? 0.02 : 0.1) && late < 10;
	if (behind) HostCatchUp(late);
}

// Address: 0x0007B8D0
// Waits for the mission and the music, then plays the demo file's entries. Each sets globals 0x14D-0x150, sets up the
// mission and creates a camera for its frames. The first also creates the title overlay (CEndingPicturesParent in the
// ending, else CTitleScreenHost unless global 9 is set). Fades out near the end of the last entry, then deletes
// itself.
void CPlayDemo::Exec0Default() {
	static int frame;
	UINT i;
	CActBase * act;
	if (this->waiting) {
		if (this->loading) {
			if (IsMissionLoaded()) {
				this->loading = FALSE;
				if (g_lpActMan->GetGlobal(eGLOBAL_ISENDING)) {
					setMusic(eSONG_ENDING_S, 0);
				} else {
					setMusic(eSONG_TITLE, 0);
				}
			}
		} else if (GetMusicState() == eSTREAMSTATE_PLAYS) {
			this->waiting = FALSE;
			frame = 0;
		}
		return;
	}
	KeepWithSong(frame++);
	if (this->timer > 0) {
		if (--this->timer == 0) {
			act = g_lpActMan->GetAction(eACTID_MISSION);
			if (act != NULL) {
				DELETE_ACTION(act);
			}
			act = g_lpActMan->GetAction(eACTID_DEMOCAMERA);
			if (act != NULL) {
				DELETE_ACTION(act);
			}
		} else if (this->index == this->file->count && this->timer <= 60 && !this->faded) {
			SetFadeEndColour(0xFF000000, 1/60.f);
			this->faded = TRUE;
		}
		return;
	}
	if (this->index < this->file->count) {
		g_lpActMan->SetGlobal(eGLOBAL_KEYRECORDSSET, 1);
		for (i = 0; i < 4; i++) {
			g_lpActMan->SetGlobalPointer((eGLOBAL)(eGLOBAL_KEYRECORD_BASE + i), this->file->entries[this->index].players[i]);
		}
		this->timer = this->file->entries[this->index].frames;
		if (this->first) {
			setupMssnFromBin(FALSE);
		} else {
			MissionCreate(g_lpActMan->GetGlobal(eGLOBAL_CHAPTER), g_lpActMan->GetGlobal(eGLOBAL_MISSIONDIGITS34), FALSE);
			setupMssnFromBin(TRUE);
		}
		new CDemoCamera(this, eACTID_DEMOCAMERA, eACTFLAG_CAMERA, this->file->entries[this->index].cameras, this->file->entries[this->index].cameraCount);
		if (this->first) {
			if (g_lpActMan->GetGlobal(eGLOBAL_ISENDING)) {
				new CEndingPicturesParent(this, eACTID_ENDINGPICTURESPARENT, (eACTFLAG)(eACTFLAG_CAMERA | eACTFLAG_NODRAWLIST | eACTFLAG_DRAWLAST));
			} else if (g_lpActMan->GetGlobal(eGLOBAL_DEMOWITHOUTTITLE) == 0) {
				new CTitleScreenHost(this, eACTID_TITLESCREENHOST, (eACTFLAG)(eACTFLAG_CAMERA | eACTFLAG_NODRAWLIST | eACTFLAG_DRAWLAST));
			}
			this->first = FALSE;
		}
		this->index++;
		return;
	}
	act = g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
	if (act != NULL) {
		DELETE_ACTION(act);
	}
	DELETE_ACTION(this);
}

// Address: 0x0007AF70
CPlayDemo::~CPlayDemo() {
}

// Address: 0x0007AF80
CDemoCamera::~CDemoCamera() {
}

// Address: 0x0007AF90
// Steps the camera along the path. The eye and target are the entry's own or come from its animation. Entry flags:
// bit 0 moves with the player `mode` (below 4), bit 2 turns with them, bit 1 calls EnableDemoShadows, bits
// 4-7 aim at the average position of the players they select, bit 8 loops the animation.
#define ENTRY (this->entries[this->entry])
#define PLAYER_ID(manager, slot) (((CPlayerSlots *)(manager))->stateIDs[slot])
#define PLAYER_POS(act) (((CPlayer *)(act))->position)
void CDemoCamera::Exec0Default() {
	DemoCameraPose camera;
	D3DVECTOR sum;
	UINT counted;
	UINT mask;
	BOOL average;
	BOOL averaged;
	BOOL followed;
	BOOL followedOk;

	// Runs every tick because the followed players move every tick. Entries are counted in 60 Hz frames, so cuts land
	// on a frame.
	TICK_EVERY(this);
	this->ready = FALSE;
	this->SaveLastCamera();
	camera = ENTRY.pose;
	counted = 0;
	mask = 0;
	average = FALSE;
	averaged = FALSE;
	followed = FALSE;
	followedOk = FALSE;
	PushIdentityMatrix();

	if (ENTRY.mode < 4) {
		followed = TRUE;
		CActBase * manager = g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		if (manager) {
			CActBase * player = g_lpActMan->GetAction(PLAYER_ID(manager, ENTRY.mode));
			if (player) {
				CActBase * target = g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
				if (target) {
					if (ENTRY.flags & eDEMOCAMFLAG_ATPLAYER) TranslateCoord(&PLAYER_POS(target));
					if (ENTRY.flags & eDEMOCAMFLAG_SHADOWS) g_lpActMan->EnableDemoShadows();
					if (ENTRY.flags & 8) {
						__asm nop   // the original has only a nop here
					}
					if (ENTRY.flags & eDEMOCAMFLAG_TURNS) RotateY(((CPlayer *)target)->angles[1]);
					followedOk = TRUE;
				}
			}
		}
	}

	if (ENTRY.keys) {
		if (ENTRY.flags & eDEMOCAMFLAG_REPEATS) {
			float length = (float)ENTRY.keys->frames;
			if (length <= this->keyTime) this->keyTime -= length;
		} else {
			float last = (float)(ENTRY.keys->frames - 1);
			if (last <= this->keyTime) this->keyTime = last;
		}
		CameraBlock in;
		in.position.x = ENTRY.pose.eye.x;
		in.position.y = ENTRY.pose.eye.y;
		in.position.z = ENTRY.pose.eye.z;
		in.target.x = ENTRY.pose.target.x - ENTRY.pose.eye.x;
		in.target.y = ENTRY.pose.target.y - ENTRY.pose.eye.y;
		in.target.z = ENTRY.pose.target.z - ENTRY.pose.eye.z;
		in.roll = ENTRY.pose.roll;
		in.fov = ENTRY.pose.fov;
		CameraBlock out;
		SampleCameraAnim(&in, ENTRY.keys, this->keyTime, &out);
		camera.eye.x    = out.position.x;
		camera.eye.y    = out.position.y;
		camera.eye.z    = out.position.z;
		camera.target.x = out.target.x;
		camera.target.y = out.target.y;
		camera.target.z = out.target.z;
		camera.fov = out.fov;
		camera.roll = out.roll;
		this->keyTime += 0.5f * g_step;
	} else {
		TransformVertex(&camera.eye, &ENTRY.pose.eye);
		TransformVertex(&camera.target, &ENTRY.pose.target);
	}

	if (ENTRY.flags & (eDEMOCAMFLAG_LOOKSATP1 | eDEMOCAMFLAG_LOOKSATP2 | eDEMOCAMFLAG_LOOKSATP3 | eDEMOCAMFLAG_LOOKSATP4)) {
		average = TRUE;
		mask = 0;
		sum.x = 0;
		sum.y = 0;
		sum.z = 0;
		counted = 0;
		CActBase * manager = g_lpActMan->GetAction(eACTID_PLAYERSLOTS);
		if (manager) {
			if (ENTRY.flags & eDEMOCAMFLAG_LOOKSATP1) {
				CActBase * player = g_lpActMan->GetAction(PLAYER_ID(manager, 0));
				if (player) {
					CActBase * target = g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
					if (target) {
						sum.x = PLAYER_POS(target).x;
						sum.y = PLAYER_POS(target).y;
						sum.z = PLAYER_POS(target).z;
						counted = 1;
						mask = eDEMOCAMFLAG_LOOKSATP1;
					}
				}
			}
			if (ENTRY.flags & eDEMOCAMFLAG_LOOKSATP2) {
				CActBase * player = g_lpActMan->GetAction(PLAYER_ID(manager, 1));
				if (player) {
					CActBase * target = g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
					if (target) {
						counted++;
						mask |= eDEMOCAMFLAG_LOOKSATP2;
						sum.x += PLAYER_POS(target).x;
						sum.y += PLAYER_POS(target).y;
						sum.z += PLAYER_POS(target).z;
					}
				}
			}
			if (ENTRY.flags & eDEMOCAMFLAG_LOOKSATP3) {
				CActBase * player = g_lpActMan->GetAction(PLAYER_ID(manager, 2));
				if (player) {
					CActBase * target = g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
					if (target) {
						counted++;
						mask |= eDEMOCAMFLAG_LOOKSATP3;
						sum.x += PLAYER_POS(target).x;
						sum.y += PLAYER_POS(target).y;
						sum.z += PLAYER_POS(target).z;
					}
				}
			}
			if (ENTRY.flags & eDEMOCAMFLAG_LOOKSATP4) {
				CActBase * player = g_lpActMan->GetAction(PLAYER_ID(manager, 3));
				if (player) {
					CActBase * target = g_lpActMan->GetAction(((CPlayerInput *)player)->childActID);
					if (target) {
						counted++;
						mask |= eDEMOCAMFLAG_LOOKSATP4;
						sum.x += PLAYER_POS(target).x;
						sum.y += PLAYER_POS(target).y;
						sum.z += PLAYER_POS(target).z;
					}
				}
			}
			if (mask == (ENTRY.flags & (eDEMOCAMFLAG_LOOKSATP1 | eDEMOCAMFLAG_LOOKSATP2 | eDEMOCAMFLAG_LOOKSATP3 | eDEMOCAMFLAG_LOOKSATP4))) averaged = TRUE;
			if (counted > 0) {
				float scale = 1.0f / (float)counted;
				camera.target.x = sum.x * scale;
				camera.target.y = sum.y * scale;
				camera.target.z = sum.z * scale;
				camera.target.y += 12.0f;
			}
		}
	}
	PopMatrix();

	this->ready = TRUE;
	if (average && !averaged) this->ready = FALSE;
	if (followed && !followedOk) this->ready = FALSE;
	this->pose = camera;

	if (g_frame) {
		this->entryFrame++;
	}
	while (g_frame && this->entryFrame > ENTRY.frames) {
		if (this->entry < this->entryCount - 1) {
			this->entry++;
			this->keyTime = 0;
		} else {
			this->entry = this->entryCount - 1;
			break;
		}
	}

	this->cameraPosition.x = this->pose.eye.x;
	this->cameraPosition.y = this->pose.eye.y;
	this->cameraPosition.z = this->pose.eye.z;
	this->cameraTarget.x = this->pose.target.x;
	this->cameraTarget.y = this->pose.target.y;
	this->cameraTarget.z = this->pose.target.z;
	this->cameraFov = this->pose.fov;
	this->cameraRoll = this->pose.roll;
}
#undef ENTRY
#undef PLAYER_ID
#undef PLAYER_POS

// Address: 0x0007B750
// Draws the scene in pass 0x13 once the camera is ready
void CDemoCamera::DrawListDefault(unsigned phase) {
	D3DRECT viewport = { 0, 0, 640, 480 };
	this->getParentAction();
	if (phase == eDRAWPHASE_CAMERA && this->ready) {
		SET_RENDER_TARGET(-1);
		g_pMGameGLInterface->setViewport(&viewport);
		g_pMGameGLInterface->SetProjection(this->pose.fov, 1.0f, 5000.0f);
		LookAt(&this->pose.eye, &this->pose.target, this->pose.roll);
		g_stageRegions.UpdateVisibleRegions(&this->cameraPosition);
		g_lightStack.LoadLightSettings(&this->cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
	}
}

