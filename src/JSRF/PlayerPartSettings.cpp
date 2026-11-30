/* JSRF Decompilation: JSRF/PlayerPartSettings.cpp
Object 0x0009C3C0-0x000A00BA (provisional, tools/objects.py U055/U056; the
switch tables at 0x000A00BC-0x000A011F belong to it): the class PointDrawAction
(vtable 0x001CD4A8) that CPlayer::CPlayer makes, then CPlayer methods: the
victory, death and defeat states, the use of an item, the loading of the
current player's files, the animations of the skating states and the animation
states of the movement table (AnimateMovement, AnimateMovementLean, AnimateMovementNoLoop), and
UpdatePose, the per-frame pose update that dispatches on that table.
Evidence for the start: 0x0009C3C0 is the constructor of PointDrawAction (stores
a new vtable and calls CActBase::CActBase), CPlayer::CPlayer (0x00084200) calls
it as a forward call, and the exception handler block it shares with useItem
(0x0018805B) differs from the one of the previous object.
Evidence for the end: the three switch tables of UpdatePose (0x000A00BC with
14 entries, 0x000A00F4 with two and the byte table at 0x000A00FC, 0x000A010C
with five) end at 0x000A0120, where the table accessors of PlayerStateTables start;
UpdatePose calls them as forward calls.
*/

#include "PlayerPartSettings.hpp"
#include "PlayerCameraModes.hpp" // TurnAngle

#define ABS(x) ((x) < 0 ? -(x) : (x))
void __stdcall DrawPointForAction(int point);

// Address: 0x0009C3C0
// Status: matching
PointDrawAction::PointDrawAction(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int point) : CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x100);
	this->point = point;
}

// Address: 0x0009C400
// Status: matching
PointDrawAction::~PointDrawAction() {
}

// Address: 0x0009C410
// Status: matching
void __stdcall DrawPointForAction(int point) {
	if (point != -1) {
		eACTID drawing = g_lpActMan->m_CurrentDrawActID;
		RegisteredPoint * p = g_pointRegistry.FindPoint(point);
		UINT i;
		if (p->enabled != 0) {
			i = 0;
			if (p->hitCount > 0) {
				DWORD * cursor = &p->hitValues[0];
				do {
					if (drawing == *cursor) {
						UpdatePlayerWindowSprite(drawing, point, 0);
						UpdatePlayerWindowSprite(drawing, point, 1);
						return;
					}
					i++;
					cursor++;
				} while (i < p->hitCount);
			}
		}
		if (p->enabled != 0) {
			i = 0;
			if (p->pickCount > 0) {
				DWORD * cursor = &p->pickValues[0];
				do {
					if (drawing == *cursor) {
						UpdatePlayerWindowSprite(drawing, point, 2);
						UpdatePlayerWindowSprite(drawing, point, 0);
						return;
					}
					i++;
					cursor++;
				} while (i < p->pickCount);
			}
		}
		UpdatePlayerWindowSprite(drawing, point, 2);
		UpdatePlayerWindowSprite(drawing, point, 3);
	}
}

// Address: 0x0009C4D0
// Status: matching
void CPlayer::victory() {
	this->movementState = MOVESTATE_VICTORY;
	this->layersDisabled = 1;
	this->flashTimer = 0;
	this->boostTimer = 0;
	this->heldItem = ITEM_NONE;
	this->opacity = 1.0f;
	this->invisible = 0;
	this->invincible = 0;
	StopLoopSounds();
	this->cameraMode = CAMMODE_VICTORY;
	this->requestedAnimation = 0x17;
	ClearOverlayState();
	((CPlayerInput *)getParentAction())->state = 10;
}

// Address: 0x0009C550
// Status: matching
void CPlayer::die(int animation) {
	this->movementState = MOVESTATE_DEAD;
	if (this->cameraActID > 0) {
		PlayDefeatVoice();
	}
	this->layersDisabled = 1;
	this->flashTimer = 0;
	this->boostTimer = 0;
	this->heldItem = ITEM_NONE;
	this->opacity = 1.0f;
	this->invisible = 0;
	this->invincible = 0;
	StopLoopSounds();
	((CPlayerInput *)getParentAction())->state = 11;
	this->cameraMode = CAMMODE_GAMEOVER;
	this->requestedAnimation = animation;
	dropBall();
	ClearOverlayState();
	if (this->hasBackTag != 0) {
		g_lpTagManager.SetTagActive(this->backTagId, 0);
	}
}

// Address: 0x0009C600
// Status: matching
void CPlayer::lose() {
	this->movementState = MOVESTATE_LOSE;
	if (this->cameraActID > 0) {
		PlayDefeatVoice();
	}
	this->layersDisabled = 1;
	this->flashTimer = 0;
	this->boostTimer = 0;
	this->heldItem = ITEM_NONE;
	this->opacity = 1.0f;
	this->invisible = 0;
	this->invincible = 0;
	StopLoopSounds();
	this->cameraMode = CAMMODE_GAMEOVER;
	this->requestedAnimation = 0x15;
	ClearOverlayState();
	((CPlayerInput *)getParentAction())->state = 12;
}

// Uses the item the player holds (fromButton is 1 when the button is pressed: without it only an
// item of the boost, the can and the dash is used; returns whether the boost
// was started). Without an item (heldItem -1) the button spends the cans of
// a boost; with the lock-on of a point of type 0 or 1 it turns the player to
// it. Each item then does its own thing, or throws, and leaves the player
// holding nothing.
// All exits are one "goto done" (the original prologue and lazy pushes). The
// throw at the target of the point jumps into the throw at the nearest player
// (target = point->owner; goto): that is what lets VC7 share one "push 1;
// mov ecx, esi; call ThrowBomb" tail among those two throws, BOMB1 and the
// ball, where a separate call per throw hoists "mov ecx, esi" above the pushes.
// found is cleared before target is set (store order), and vsItemPicture is read
// into a local before its test: without it VC7 rematerializes edi = -1 before
// ebp = 0 on the loop break edge (found by tools/permute.py).
// Address: 0x0009C690
// Status: matching
int CPlayer::useItem(int fromButton) {
	int started = 0;
	RegisteredPoint * point;
	D3DVECTOR toTarget;
	D3DVECTOR local;
	PlayerCamera * cam;
	int target;
	BOOL found;
	if (this->heldItem < ITEM_BOOSTDASH) {
		if (fromButton == 0) {
			goto done;
		}
		if (!(getSomeButtonOrStateMask() & 0x20000)) {
			if (!parentStateIsFour() || (UINT)this->lockOnFrames <= 300 || this->autoBoostDelay != 0 || !(ParentNodeFlags() & 1)) {
				goto done;
			}
		}
		if (this->boostTimer != 0 || this->throwCooldown != 0 || !cansGreaterOrEqual(this->stats->cansToBoost)) {
			goto done;
		}
		subtractCans(this->stats->cansToBoost);
		this->boostTimer = this->params[8];
		started = 1;
		this->sliding = 0;
		this->braking = 0;
		this->boostTargetPoint = -1;
		if (this->lockedOn_MAYBE == 0 || this->lockOnPointId == -1) {
			goto done;
		}
		if (this->movementState != MOVESTATE_SKATE && this->movementState != MOVESTATE_UNDEF) {
			goto done;
		}
		point = g_pointRegistry.FindPoint(this->lockOnPointId);
		if (point == NULL) {
			goto done;
		}
		switch (point->type) {
		case 0:
			this->boostTargetPoint = this->lockOnPointId;
		case 1: {
			toTarget.x = this->lockonCamPos.x - this->position.x;
			toTarget.y = this->lockonCamPos.y - this->position.y;
			toTarget.z = this->lockonCamPos.z - this->position.z;
			PushIdentityMatrix();
			RotateX(this->angleX);
			RotateZ(this->angleZ);
			TransposeMatrix();
			TransformNormal(&local.x, &toTarget.x);
			PopMatrix();
			this->angleY = ATan(local.x, local.z);
			this->lockDashed = 1;
			break;
		}
		}
		if (parentStateIsFour()) {
			this->autoBoostDelay = 600;
		}
		goto done;
	}
	found = FALSE;
	target = -1;
	if (this->heldItem == ITEM_BALL && parentStateIsFour() && this->targeted != 0 && (ParentNodeFlags() & 8) && (UINT)this->ballHoldFrames > 0xB4) {
		for (int i = 0; i < 4; i++) {
			CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction((eACTID)(i + 0xC));
			if (state != NULL) {
				CPlayer * other = (CPlayer *)g_lpActMan->GetAction(state->childActID);
				if (other != NULL && other->team == this->team && other->controllerIndex != this->controllerIndex && other->movementState != MOVESTATE_DEAD && vDist(&other->position, &this->position) < 350.0f) {
					target = state->childActID;
					found = TRUE;
					break;
				}
			}
		}
	}
	if (this->heldItem == ITEM_BALL && parentStateIsFour() && (ParentNodeFlags() & 8) && (UINT)this->ballHoldFrames > 0xB4 && this->lockOnPointId != -1) {
		point = g_pointRegistry.FindPoint(this->lockOnPointId);
		if (point != NULL && this->team == point->team) {
			target = point->owner;
			goto throwAtTarget;
		}
	}
	if (found) {
	throwAtTarget:
		if (ThrowBomb(1, target)) {
			this->heldItem = ITEM_NONE;
		}
		goto done;
	}
	if (!(getSomeButtonOrStateMask() & 0x20000)) {
		if (this->itemDelay != 0 || !parentStateIsFour() || !(ParentNodeFlags() & 0x20)) {
			goto done;
		}
	}
	int c04 = this->vsItemPicture;
	if (c04 != 0) {
		goto done;
	}
	switch (this->heldItem) {
	case ITEM_BOOSTDASH:
	case ITEM_CROSSHAIR:
		this->heldItem = ITEM_NONE;
		break;
	case ITEM_INVINCIBILITY:
		new CPickupEffect(this, (eACTID)-1, (eACTFLAG)0, 0x15, 0xB);
		this->powerupTimer = 600;
		this->invincible = 1;
		this->invisible = 0;
		this->heldItem = ITEM_NONE;
		PlayInvincibleEnable();
		break;
	case ITEM_MINE:
		if (PlaceMine()) {
			this->heldItem = ITEM_NONE;
		}
		break;
	case ITEM_BOMB1:
		if (ThrowBomb(0, -1)) {
			this->heldItem = ITEM_NONE;
		}
		break;
	case ITEM_BOMB2:
		if (ThrowBomb(0, -1)) {
			this->heldItem = ITEM_BOMB1;
			if (parentStateIsFour()) {
				this->itemDelay = 0x78;
			}
		}
		break;
	case ITEM_BOMB3:
		if (ThrowBomb(0, -1)) {
			this->heldItem = ITEM_BOMB2;
			if (parentStateIsFour()) {
				this->itemDelay = 0x78;
			}
		}
		break;
	case ITEM_INVISIBLE:
		this->powerupTimer = 600;
		this->invincible = 0;
		this->invisible = 1;
		this->heldItem = ITEM_NONE;
		PlayInvisibleEnable();
		break;
	case ITEM_CAN1: {
		cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			UseCanPowerUp(cam->textOverlayID_MAYBE, 1);
		}
		this->heldItem = ITEM_NONE;
		break;
	}
	case ITEM_CAN20: {
		cam = (PlayerCamera *)g_lpActMan->GetAction(this->cameraActID);
		if (cam != NULL) {
			UseCanPowerUp(cam->textOverlayID_MAYBE, 0x14);
		}
		this->heldItem = ITEM_NONE;
		break;
	}
	case ITEM_BALL:
		if (parentStateIsFour()) {
			break;
		}
		if (ThrowBomb(1, -1)) {
			this->heldItem = ITEM_NONE;
		}
		break;
	}
done:
	return started;
}

// PointDrawAction::`scalar_deleting_destructor', generated with the vtable.
// Address: 0x0009CBC0
// Status: matching
