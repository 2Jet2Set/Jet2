/* A model beside the owner's player that points toward a target. In mode 1 it follows the current flag and also tilts
up or down. */

#include "CDirectionArrow.hpp"
#include "../Files/Files.hpp"
#include "../Event/PlayerCamera.hpp"
#include "../Player/CPlayer.hpp"
#include "../Core/TickRate.hpp"
// Address: 0x001022C0
// Makes the model (mode 0 effect 0x78, mode 1 effect 0x79) and a CCaption that sets captionDone when it ends
CDirectionArrow::CDirectionArrow(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, int mode, UINT captionKind, D3DVECTOR * target) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->mode = mode;
	this->captionKind = captionKind;
	if (mode == MODE_EXIT) {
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
	this->unused_0x80[0] = 0;
	this->unused_0x80[1] = 0;
	this->unused_0x80[2] = 0;
	this->unused_0x80[3] = 0;
	this->unused_0x80[4] = 0;
	this->unused_0x80[5] = 0;
	this->unused_0x80[6] = 0;
	this->unused_0x44 = 0;
	this->origin.x = g_spriteOrigins[1][0].x;
	this->origin.y = g_spriteOrigins[1][0].y;
	this->origin.z = g_spriteOrigins[1][0].z;
	this->state = STATE_SET_UP;
	this->unused_0xA8 = 0;
	this->captionDone = 0;
	this->captionId = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
	switch (this->mode) {
	case MODE_EXIT:
		this->sprite = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x78);
		new CCaption(this, this->captionId, eACTFLAG_SORTED2, this->captionKind, &this->captionDone, 0, -1);
		break;
	case MODE_FLAG:
		this->sprite = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x79);
		new CCaption(this, this->captionId, eACTFLAG_SORTED2, eCAPTION_FLAG, &this->captionDone, 0, -1);
		break;
	}
}

// Address: 0x00102700
// States: 0 start, 1 and 6 fade in, 2 wait for the owner's flag 0x20000000 (mode 1), 3 and 4 fade out, 5 wait for the
// flag to clear, 7 delete once the effect is done
void CDirectionArrow::Exec0Default() {
	TICK_EVERY(this);
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (this->mode == MODE_FLAG) {
		CurrentFlagPosition(&this->target);
	}
	switch (this->state) {
	case STATE_SET_UP:
		this->alpha = 0.0f;
		this->state = STATE_FADE_IN;
	case STATE_FADE_IN:
	case STATE_COME_BACK:
		this->alpha += (1.0f / 30.0f) * g_step;
		if (this->alpha >= 1.0f) {
			this->alpha = 1.0f;
			this->state = STATE_SHOWN;
			PointAtTarget();
			return;
		}
		break;
	case STATE_SHOWN:
		if (this->mode == MODE_FLAG && owner != NULL && (owner->windowFlags & CMissionWindow::WINDOW_EXIT_SHOWN)) {
			this->state = STATE_GIVE_WAY;
			CCaption * caption = (CCaption *)g_lpActMan->GetAction(this->captionId);
			if (caption != NULL) {
				caption->SetFlagBits(CCaption::DRAW_FADES_OUT, TRUE);
				PointAtTarget();
				return;
			}
		}
		break;
	case STATE_FADE_OUT:
		this->alpha -= (1.0f / 30.0f) * g_step;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = STATE_WAIT_FOR_CAPTION;
			PointAtTarget();
			return;
		}
		break;
	case STATE_GIVE_WAY:
		this->alpha -= (1.0f / 30.0f) * g_step;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = STATE_AWAY;
			PointAtTarget();
			return;
		}
		break;
	case STATE_AWAY:
		if (this->mode == MODE_FLAG && owner != NULL && !(owner->windowFlags & CMissionWindow::WINDOW_EXIT_SHOWN)) {
			this->state = STATE_COME_BACK;
			CCaption * caption = (CCaption *)g_lpActMan->GetAction(this->captionId);
			if (caption != NULL) {
				caption->SetFlagBits(CCaption::DRAW_FADES_OUT, FALSE);
				caption->SetFlagBits(CCaption::DRAW_FADES_IN, TRUE);
				PointAtTarget();
				return;
			}
		}
		break;
	case STATE_WAIT_FOR_CAPTION:
		if (this->captionDone != 0) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	}
	PointAtTarget();
}

// Address: 0x00102480
CDirectionArrow::~CDirectionArrow() {
}

// Address: 0x00102490
// Draws the model 32 right and 12 below the origin, turned by angleY and, in mode 1, angleX
void CDirectionArrow::DrawListDefault(unsigned phase) {
	switch (phase) {
	case eDRAWPHASE_OPAQUE1:
	case eDRAWPHASE_SORTED1:
	case eDRAWPHASE_OPAQUE2:
	case eDRAWPHASE_SORTED2:
		if (this->alpha > 0.0f) {
			g_pMGameGLInterface->SetDepthBias(-24.9f);
			PushIdentityMatrix();
			TranslateCoord(&this->origin);
			TranslateX(32.0f);
			TranslateY(-12.0f);
			RotateY(this->angleY);
			if (this->mode == MODE_FLAG) {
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
	case eDRAWPHASE_DEPTH2:
		this->m_fZ = 0.9f;
		break;
	}
}

// Address: 0x001025B0
// Turns the model from the player toward the target relative to the camera's heading (angleY), and in mode 1 by the
// height (angleX)
void CDirectionArrow::PointAtTarget() {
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
			if (this->mode == MODE_FLAG) {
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
void CDirectionArrow::StartFadeOut() {
	this->state = STATE_FADE_OUT;
	CCaption * caption = (CCaption *)g_lpActMan->GetAction(this->captionId);
	if (caption != NULL) {
		caption->SetState(CCaption::STATE_FADE_OUT);
	}
}
