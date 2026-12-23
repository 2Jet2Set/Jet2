/* A model beside the owner's player that points toward a target. In mode 1 it follows the current flag and also tilts
up or down. */

#include "CFlagMarker.hpp"
#include "../Files/Files.hpp"
#include "../Event/PlayerCamera.hpp"
#include "../Player/CPlayer.hpp"
#include "../Core/TickRate.hpp"
// Address: 0x001022C0
// Makes the model (mode 0 effect 0x78, mode 1 effect 0x79) and a CEffectModel that sets effectDone when it ends
CFlagMarker::CFlagMarker(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, int mode, UINT effectKind, D3DVECTOR * target) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->mode = mode;
	this->effectKind = effectKind;
	if (mode == 0) {
		if (target != NULL) {
			this->target.x = target->x;
			this->target.y = target->y;
			this->target.z = target->z;
		} else {
			this->target.x = 0.0f;
			this->target.y = 0.0f;
			this->target.z = 0.0f;
		}
	} else if (!CurrentFlagPosition(&this->target)) {
		this->target.x = 0.0f;
		this->target.y = 0.0f;
		this->target.z = 0.0f;
	}
	this->targetCopy.x = this->target.x;
	this->targetCopy.y = this->target.y;
	this->targetCopy.z = this->target.z;
	this->angleX = 0;
	this->angleY = 0;
	this->spares_MAYBE[0] = 0;
	this->spares_MAYBE[1] = 0;
	this->spares_MAYBE[2] = 0;
	this->spares_MAYBE[3] = 0;
	this->spares_MAYBE[4] = 0;
	this->spares_MAYBE[5] = 0;
	this->spares_MAYBE[6] = 0;
	this->spare_MAYBE = 0;
	this->origin.x = g_defaultPosition_MAYBE.x;
	this->origin.y = g_defaultPosition_MAYBE.y;
	this->origin.z = g_defaultPosition_MAYBE.z;
	this->state = 0;
	this->spare2_MAYBE = 0;
	this->effectDone = 0;
	this->effectId = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
	switch (this->mode) {
	case 0:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x78);
		new CEffectModel(this, this->effectId, (eACTFLAG)0x100, this->effectKind, &this->effectDone, 0, -1);
		break;
	case 1:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x79);
		new CEffectModel(this, this->effectId, (eACTFLAG)0x100, 0x27, &this->effectDone, 0, -1);
		break;
	}
}

// Address: 0x00102700
// States: 0 start, 1 and 6 fade in, 2 wait for the owner's flag 0x20000000 (mode 1), 3 and 4 fade out, 5 wait for the
// flag to clear, 7 delete once the effect is done
void CFlagMarker::Exec0Default() {
	TICK_EVERY(this);
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (this->mode == 1) {
		CurrentFlagPosition(&this->target);
	}
	switch (this->state) {
	case 0:
		this->alpha = 0.0f;
		this->state = 1;
	case 1:
	case 6:
		this->alpha += (1.0f / 30.0f) * g_step;
		if (this->alpha >= 1.0f) {
			this->alpha = 1.0f;
			this->state = 2;
			FaceCamera();
			return;
		}
		break;
	case 2:
		if (this->mode == 1 && owner != NULL && (owner->windowFlags & 0x20000000)) {
			this->state = 4;
			CEffectModel * effect = (CEffectModel *)g_lpActMan->GetAction(this->effectId);
			if (effect != NULL) {
				effect->SetFlagBits(0x20000000, TRUE);
				FaceCamera();
				return;
			}
		}
		break;
	case 3:
		this->alpha -= (1.0f / 30.0f) * g_step;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = 7;
			FaceCamera();
			return;
		}
		break;
	case 4:
		this->alpha -= (1.0f / 30.0f) * g_step;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = 5;
			FaceCamera();
			return;
		}
		break;
	case 5:
		if (this->mode == 1 && owner != NULL && !(owner->windowFlags & 0x20000000)) {
			this->state = 6;
			CEffectModel * effect = (CEffectModel *)g_lpActMan->GetAction(this->effectId);
			if (effect != NULL) {
				effect->SetFlagBits(0x20000000, FALSE);
				effect->SetFlagBits(0x10000000, TRUE);
				FaceCamera();
				return;
			}
		}
		break;
	case 7:
		if (this->effectDone != 0) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	}
	FaceCamera();
}

// Address: 0x00102480
CFlagMarker::~CFlagMarker() {
}

// Address: 0x00102490
// Draws the model 32 right and 12 below the origin, turned by angleY and, in mode 1, angleX
void CFlagMarker::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8:
		if (this->alpha > 0.0f) {
			g_pMGameGLInterface->SetDepthBias(-24.9f);
			PushIdentityMatrix();
			SetTranslateTransformedCoord((float *)&this->origin);
			TranslateX(32.0f);
			TranslateY(-12.0f);
			RotateY(this->angleY);
			if (this->mode == 1) {
				RotateX(this->angleX);
			}
			if (this->sprite != NULL) {
				if (this->alpha < 1.0f) {
					this->sprite->alphaOverride = this->alpha;
				}
				this->sprite->Draw(NULL, 0.0f);
				if (this->alpha < 1.0f) {
					this->sprite->alphaOverride = 1.0f;
				}
			}
			PopMatrix();
			g_pMGameGLInterface->SetDepthBias(0.0f);
		}
		break;
	case 7:
		this->m_fZ = 0.9f;
		break;
	}
}

// Address: 0x001025B0
// Turns the model from the player toward the target relative to the camera's heading (angleY), and in mode 1 by the
// height (angleX)
void CFlagMarker::FaceCamera() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(owner->cameraId);
		if (camera != NULL && camera->m_lpParent != NULL) {
			CPlayer * parent = (CPlayer *)camera->m_lpParent;
			D3DVECTOR delta;
			delta.x = this->target.x - parent->position.x;
			delta.y = this->target.y - parent->position.y;
			delta.z = this->target.z - parent->position.z;
			this->angleY = ATan(delta.x, delta.z);
			this->angleY -= ATan(camera->target.x - camera->pos.x, camera->target.z - camera->pos.z);
			if (this->mode == 1) {
				D3DVECTOR flat;
				flat.x = delta.x;
				flat.y = 0.0f;
				flat.z = delta.z;
				float length = vNorm(&flat);
				this->angleX = ATan(-delta.y, length);
			}
		}
	}
}

// Address: 0x001026B0
void CFlagMarker::StartFadeOut() {
	this->state = 3;
	CEffectModel * effect = (CEffectModel *)g_lpActMan->GetAction(this->effectId);
	if (effect != NULL) {
		effect->SetState(6);
	}
}
