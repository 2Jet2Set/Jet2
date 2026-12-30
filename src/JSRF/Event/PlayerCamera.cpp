/* PlayerCamera's update and the modes it runs. The rest is in PlayerCameraModes.cpp. */

#include "PlayerCameraModes.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Player/PlayerTick.hpp"

inline void CopyVector(D3DVECTOR * dst, D3DVECTOR * src) {
	*dst = *src;
}

// Moves v a fifth of the way to target in a 60 Hz frame
inline void ApproachVector(D3DVECTOR * v, D3DVECTOR * target) {
	float k = TickApproach(0.2f);
	v->x += (target->x - v->x) * k;
	v->y += (target->y - v->y) * k;
	v->z += (target->z - v->z) * k;
}

// Address: 0x000A5070
// Picks and runs the camera mode (the player's cameraMode unless a special camera is on) and fades the overlay
void PlayerCamera::Exec0Default() {
	this->SaveLastCamera();
	this->m_Viewport = g_viewportsByPlayerCount[g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED)][this->viewportIndex];
	CPlayer * player = (CPlayer *)this->getParentAction();
	UINT mode = player->cameraMode;
	if (player->lookingAround != 0) {
		mode = CAMMODE_FIRSTPERSON;
	}
	if (player->cameraRegionActive != 0) {
		mode = CAMMODE_CAMERAREGION;
	}
	if (player->sprayPlaying != 0 && player->sprayingTag != 0) {
		mode = CAMMODE_GRAFFITI;
	}
	if (mode != this->mode) {
		if (g_modeEnterFunctions[mode] != NULL) {
			(this->*g_modeEnterFunctions[mode])();
		}
		this->mode = mode;
	}
	if (g_modeExec0Functions[this->mode] != NULL) {
		(this->*g_modeExec0Functions[this->mode])();
	}
	if (this->fadeDone == 0) {
		int done = 0;
		for (int i = 0; i < 4; i++) {
			if (this->fadeColour[i] == this->fadeTarget[i]) {
				done++;
			}
			if (this->fadeColour[i] < this->fadeTarget[i]) {
				this->fadeColour[i] += this->fadeStep * g_tickStep;
				if (this->fadeColour[i] >= this->fadeTarget[i]) {
					this->fadeColour[i] = this->fadeTarget[i];
					done++;
				}
			}
			if (this->fadeColour[i] > this->fadeTarget[i]) {
				this->fadeColour[i] -= this->fadeStep * g_tickStep;
				if (this->fadeColour[i] <= this->fadeTarget[i]) {
					this->fadeColour[i] = this->fadeTarget[i];
					done++;
				}
			}
		}
		if (done == 4) {
			this->fadeDone = 1;
		}
		this->overlay = this->PackColour(this->fadeColour);
	}
}

// Address: 0x000A5390
// Lock-on camera (mode 9). lockOnYaw follows the lock-on point in steps of 0x222 once it's more than 0x71C off. The
// pitch follows the point's height with a dead zone of 0x38E, up to 60 degrees.
void PlayerCamera::LockOnCamera(D3DVECTOR * eye, D3DVECTOR * target) {
	UINT fov = g_cameraFov;
	CPlayer * player = (CPlayer *)this->getParentAction();
	CPlayer * lockon = (CPlayer *)this->getParentAction();
	int yaw = ATan(lockon->lockonCamPos.x - lockon->position.x, lockon->lockonCamPos.z - lockon->position.z);
	int diff = AngleDiff(this->lockOnYaw, yaw);
	if (diff < -DEG(10)) {
		int step = this->lockOnYaw - TickWhole(&g_cameraRest[this->viewportIndex & 3][0], DEG(3));
		int left = AngleDiff(step, yaw);
		if (left < -DEG(10)) {
			this->lockOnYaw = step;
		} else {
			this->lockOnYaw = left + step + DEG(10);
		}
	}
	if (diff > DEG(10)) {
		int step = this->lockOnYaw + TickWhole(&g_cameraRest[this->viewportIndex & 3][0], DEG(3));
		int left = AngleDiff(step, yaw);
		if (left > DEG(10)) {
			this->lockOnYaw = step;
		} else {
			this->lockOnYaw = left + step - DEG(10);
		}
	}
	D3DVECTOR eyeOffset = g_lockOnOffsets[0];
	eyeOffset.y = 0.0f;
	D3DVECTOR targetOffset = g_lockOnOffsets[1];
	targetOffset.y = 0.0f;
	D3DVECTOR e;
	D3DVECTOR t;
	PushIdentityMatrix();
	TranslateCoord(&player->position);
	RotateY(this->lockOnYaw);
	TransformVertex(&e, &eyeOffset);
	TransformVertex(&t, &targetOffset);
	PopMatrix();
	eye->x = e.x;
	eye->z = e.z;
	target->x = t.x;
	target->z = t.z;
	float dist = DistanceXZ(&player->position, &player->lockonCamPos);
	int pitch = ATan(g_lockOnOffsets[0].y + player->position.y - player->lockonCamPos.y, dist);
	if (ABS(pitch) < DEG(5)) {
		pitch = 0;
	} else {
		if (pitch > 0) {
			pitch -= DEG(5);
			if (pitch > DEG(60)) {
				pitch = DEG(60);
			}
		}
		if (pitch < 0) {
			pitch += DEG(5);
			if (pitch < -DEG(60)) {
				pitch = -DEG(60);
			}
		}
	}
	PushIdentityMatrix();
	TranslateCoord(&player->position);
	TranslateY(g_lockOnOffsets[0].y);
	RotateX(pitch);
	TransformVertex(&e, &eyeOffset);
	TransformVertex(&t, &targetOffset);
	PopMatrix();
	eye->y = e.y;
	target->y = t.y;
	this->fov = TurnAngle(this->fov, fov, TickWhole(&g_cameraRest[this->viewportIndex & 3][1], DEG(1)));
	this->roll = TurnAngle(this->roll, 0, TickWhole(&g_cameraRest[this->viewportIndex & 3][2], DEG(1)));
}

// Address: 0x000A5620
// Graffiti camera (mode 13): LockOnCamera with graffitiCamPos, graffitiYaw and g_graffitiOffsets
void PlayerCamera::GraffitiCamera(D3DVECTOR * eye, D3DVECTOR * target) {
	UINT fov = g_cameraFov;
	CPlayer * player = (CPlayer *)this->getParentAction();
	CPlayer * graffiti = (CPlayer *)this->getParentAction();
	int yaw = ATan(graffiti->graffitiCamPos.x - graffiti->position.x, graffiti->graffitiCamPos.z - graffiti->position.z);
	int diff = AngleDiff(this->graffitiYaw, yaw);
	if (diff < -DEG(10)) {
		int step = this->graffitiYaw - TickWhole(&g_cameraRest[this->viewportIndex & 3][0], DEG(3));
		int left = AngleDiff(step, yaw);
		if (left < -DEG(10)) {
			this->graffitiYaw = step;
		} else {
			this->graffitiYaw = left + step + DEG(10);
		}
	}
	if (diff > DEG(10)) {
		int step = this->graffitiYaw + TickWhole(&g_cameraRest[this->viewportIndex & 3][0], DEG(3));
		int left = AngleDiff(step, yaw);
		if (left > DEG(10)) {
			this->graffitiYaw = step;
		} else {
			this->graffitiYaw = left + step - DEG(10);
		}
	}
	D3DVECTOR eyeOffset = g_graffitiOffsets[0];
	eyeOffset.y = 0.0f;
	D3DVECTOR targetOffset = g_graffitiOffsets[1];
	targetOffset.y = 0.0f;
	D3DVECTOR e;
	D3DVECTOR t;
	PushIdentityMatrix();
	TranslateCoord(&player->position);
	RotateY(this->graffitiYaw);
	TransformVertex(&e, &eyeOffset);
	TransformVertex(&t, &targetOffset);
	PopMatrix();
	eye->x = e.x;
	eye->z = e.z;
	target->x = t.x;
	target->z = t.z;
	float dist = DistanceXZ(&player->position, &player->graffitiCamPos);
	int pitch = ATan(g_graffitiOffsets[0].y + player->position.y - player->graffitiCamPos.y, dist);
	if (ABS(pitch) < DEG(5)) {
		pitch = 0;
	} else {
		if (pitch > 0) {
			pitch -= DEG(5);
			if (pitch > DEG(60)) {
				pitch = DEG(60);
			}
		}
		if (pitch < 0) {
			pitch += DEG(5);
			if (pitch < -DEG(60)) {
				pitch = -DEG(60);
			}
		}
	}
	PushIdentityMatrix();
	TranslateCoord(&player->position);
	TranslateY(g_graffitiOffsets[0].y);
	RotateX(pitch);
	TransformVertex(&e, &eyeOffset);
	TransformVertex(&t, &targetOffset);
	PopMatrix();
	eye->y = e.y;
	target->y = t.y;
	this->fov = TurnAngle(this->fov, fov, TickWhole(&g_cameraRest[this->viewportIndex & 3][1], DEG(1)));
	this->roll = TurnAngle(this->roll, 0, TickWhole(&g_cameraRest[this->viewportIndex & 3][2], DEG(1)));
}

// Address: 0x000A58B0
// Modes 0 and 1
void PlayerCamera::EnterAnimation() {
	this->animationFrame = 0.0f;
	this->hasKeptYaw = 0;
}

// Address: 0x000A58C0
// EnterAnimation, drawing only child mask 4
void PlayerCamera::EnterGameOver() {
	this->animationFrame = 0.0f;
	this->m_dwDrawChildMask = 4;
	this->hasKeptYaw = 0;
}

// Address: 0x000A58E0
// Enters mode 3, the chase camera. Places the eye behind the player unless the last mode leaves it in place.
void FreeLookLost(PlayerCamera * camera);       // PlayerCameraModes.cpp
void FreeLookHandOver(PlayerCamera * camera);
void PlayerCamera::EnterChase() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	// The rail, wall, halfpipe and hand plant cameras leave the eye in place, so keep the view the player turned.
	// After other cameras it's lost.
	if (this->mode >= 4 && this->mode <= 7) {
		FreeLookHandOver(this);
	} else {
		FreeLookLost(this);
	}
	switch (this->mode) {
	case CAMMODE_CUTSCENE:
	case CAMMODE_WALLRIDE:
	case CAMMODE_GRIND:
	case CAMMODE_HALFPIPEAIR:
	case CAMMODE_HANDPLANT:
	case CAMMODE_NONE:
		break;
	case CAMMODE_LOCKON:
	case CAMMODE_CAMERAREGION:
		this->KeepViewYaw();
		break;
	case CAMMODE_FIRSTPERSON:
		if (player->placeCameraBehind != 0) {
			this->PlaceBehindPlayer(&this->pos, &this->target);
		}
		break;
	default:
		this->PlaceBehindPlayer(&this->pos, &this->target);
		if (this->hasKeptYaw == 0) {
			this->keptYaw = this->viewYaw;
			this->hasKeptYaw = 1;
		}
		break;
	}
	player->placeCameraBehind = 0;
}

// Address: 0x000A59B0
// Modes 3, 4, 5, 9 and 13: queries the stage collision in a box of 38 around the target
void PlayerCamera::QueryStage() {
	this->getParentAction();
	g_collisionManager.makeAABB(&this->stageQuery.bounds, &this->target, 1, 38.0f);
	this->stageQuery.mask = eSURFACEMASK_FLOORS | eSURFACEMASK_WALLS;
	g_collisionManager.addQuery(&this->stageQuery, -1);
}

// Address: 0x000A5A00
// Enters mode 9 with the yaw towards the lock-on point
void PlayerCamera::EnterLockOn() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	this->lockOnYaw = ATan(player->lockonCamPos.x - player->position.x, player->lockonCamPos.z - player->position.z);
	this->LockOnCamera(&this->pos, &this->target);
	if (this->hasKeptYaw == 0) {
		this->keptYaw = this->viewYaw;
		this->hasKeptYaw = 1;
	}
}

// Address: 0x000A5A70
// Keeps the current eye to blend from
void PlayerCamera::EnterCameraRegion() {
	this->regionEyeFrom = this->pos;
	this->regionBlend = 0.0f;
	if (this->hasKeptYaw == 0) {
		this->keptYaw = this->viewYaw;
		this->hasKeptYaw = 1;
	}
}

// Address: 0x000A5AC0
void PlayerCamera::EnterTalk() {
	this->PlaceBehindPlayer(&this->pos, &this->target);
	this->hasKeptYaw = 0;
}

// Address: 0x000A5AF0
// Enters mode 13 with the yaw towards the graffiti point
void PlayerCamera::EnterGraffiti() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	this->graffitiYaw = ATan(player->graffitiCamPos.x - player->position.x, player->graffitiCamPos.z - player->position.z);
	this->GraffitiCamera(&this->pos, &this->target);
	if (this->hasKeptYaw == 0) {
		this->keptYaw = this->viewYaw;
		this->hasKeptYaw = 1;
	}
}

// Address: 0x000A5B60
// Moving cameras (modes 3, 4, 5, 9 and 13): computes the eye and target and moves a fifth of the way there per frame.
// Raises the eye (cameraHeight, up to 30) after 60 frames with nothing hit ahead of a grounded player, or when the
// player is below ground height. Pulls the eye in front of walls.
void PlayerCamera::UpdateMoving() {
	CPlayer * player = (CPlayer *)this->getParentAction();
	D3DVECTOR eye;
	D3DVECTOR target;
	switch (this->mode) {
	case CAMMODE_GRIND:
		this->GrindCamera(&eye, &target);
		break;
	case CAMMODE_WALLRIDE:
		this->WallrideCamera(&eye, &target);
		break;
	case CAMMODE_LOCKON:
		this->LockOnCamera(&eye, &target);
		break;
	case CAMMODE_GRAFFITI:
		this->GraffitiCamera(&eye, &target);
		break;
	default:
		this->ChaseCameraKeepDistance(&eye, &target);
		break;
	}
	SegmentHits hit;
	if (player->position.y == player->groundY && this->mode == CAMMODE_DEFAULT) {
		D3DVECTOR dir;
		dir.x = this->target.x - this->pos.x;
		dir.y = 0.0f;
		dir.z = this->target.z - this->pos.z;
		vNormalized(&dir, &dir);
		D3DVECTOR ahead;
		ahead.x = dir.x * 30.0f + player->position.x;
		ahead.y = player->position.y - 5.0f;
		ahead.z = dir.z * 30.0f + player->position.z;
		if (player->speedForwards >= KMH(20)) {
			this->framesAtEdge = 0;
		}
		if (g_collisionManager.TraceSegment(&this->stageQuery.results, &this->target, &ahead, &hit, eSURFACEMASK_FLOORS | eSURFACEMASK_WALLS, -1)) {
			if (player->groundY > player->position.y) {   // never here
				this->cameraHeight += 0.5f * g_tickStep;
				if (this->cameraHeight > 30.0f) {
					this->cameraHeight = 30.0f;
				}
			} else {
				this->cameraHeight -= 0.5f * g_tickStep;
				if (this->cameraHeight < 0.0f) {
					this->cameraHeight = 0.0f;
				}
			}
			this->framesAtEdge = 0;
		} else {
			if (g_tick60) {
				this->framesAtEdge++;
			}
			if (this->framesAtEdge > 60) {
				this->cameraHeight += 0.5f * g_tickStep;
				if (this->cameraHeight > 30.0f) {
					this->cameraHeight = 30.0f;
				}
			}
		}
	} else if (player->groundY - 5.0f > player->position.y) {
		this->cameraHeight += 0.5f * g_tickStep;
		if (this->cameraHeight > 30.0f) {
			this->cameraHeight = 30.0f;
		}
	} else {
		this->cameraHeight -= 0.5f * g_tickStep;
		if (this->cameraHeight < 0.0f) {
			this->cameraHeight = 0.0f;
		}
	}
	if (player->placeCameraBehind != 0 && this->mode != CAMMODE_GRAFFITI) {
		this->PlaceBehindPlayer(&this->pos, &this->target);
		this->finalEye = this->pos;
		this->finalTarget = this->target;
		eye = this->pos;
		target = this->target;
		if (this->hasKeptYaw == 0) {
			this->keptYaw = this->viewYaw;
			this->hasKeptYaw = 1;
		}
		player->placeCameraBehind = 0;
	}
	ApproachVector(&this->target, &target);
	CopyVector(&this->finalTarget, &this->target);
	D3DVECTOR last;
	CopyVector(&last, &this->pos);
	ApproachVector(&this->pos, &eye);
	CopyVector(&this->finalEye, &this->pos);
	this->finalEye.y += this->cameraHeight;
	void * found;
	if (this->eyePushedIn != 0) {
		if (g_collisionManager.TraceSegment(&this->stageQuery.results, &this->finalTarget, &this->finalEye, &hit, eSURFACEMASK_FLOORS | eSURFACEMASK_WALLS, -1)) {
			if (g_collisionManager.NearestContact(&hit, &found)) {
				this->finalEye = ((SegmentObjectHit *)found)->point;
			} else {
				this->finalEye = ((SegmentStageHit *)found)->point;
			}
		} else {
			this->eyePushedIn = 0;
		}
	} else if (g_collisionManager.TraceSegment(&this->stageQuery.results, &last, &this->pos, &hit, eSURFACEMASK_FLOORS | eSURFACEMASK_WALLS, -1)
		&& g_collisionManager.TraceSegment(&this->stageQuery.results, &this->finalTarget, &this->finalEye, &hit, eSURFACEMASK_FLOORS | eSURFACEMASK_WALLS, -1)) {
		this->eyePushedIn = 1;
		if (g_collisionManager.NearestContact(&hit, &found)) {
			if (found != NULL) {
				this->finalEye = ((SegmentObjectHit *)found)->point;
			}
		} else if (found != NULL) {
			this->finalEye = ((SegmentStageHit *)found)->point;
		}
	}
	this->eyeDistanceXZ = DistanceXZ(&this->pos, &this->target);
	this->finalRoll = this->roll;
	this->finalFov = this->fov;
}

// Address: 0x000A60D0
void PlayerCamera::SetScreenViewport() {
	D3DRECT * viewport = &g_viewportsByPlayerCount[g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED)][this->viewportIndex];
	g_pMGameGLInterface->setViewport(viewport);
}

// Address: 0x000A6100
void PlayerCamera::ExecMoving() {
	this->UpdateMoving();
}
