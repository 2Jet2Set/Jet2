/* A sprite at the screen position of a world point. It shrinks in from ten times its size, plays its animation, and
grows out again. */

#include "CTargetMarker.hpp"
#include "../Effect/LightStack.hpp"
#include "../Event/PlayerCamera.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x001067A0
// The marker follows position; with FLAG_STAYS it stays where position is now.
CTargetMarker::CTargetMarker(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId, D3DVECTOR * position, DWORD flags) :
	CActBase(lpParent, ActID, ActFlag) {
	this->flags = flags;
	this->frame = 0.0f;
	this->speed = 1.0f;
	this->ownerId = ownerId;
	if (!(flags & FLAG_STAYS)) {
		this->target = position;
	}
	this->position.x = position->x;
	this->position.y = position->y;
	this->position.z = position->z;
	this->state = STATE_NEW;
	this->SetColour(0xFFFFD600);
	this->alpha = 0.0f;
	this->offset.x = -32.0f;
	this->offset.y = 24.0f;
	this->offset.z = 1220.0f;
	this->scale = 10.0f;
	this->sprite = (CModel *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MODEL, 0x3A);
	if (this->sprite != NULL) {
		SET_MODEL_FLAG(this->sprite, eMODELFLAG_LIT, TRUE);
	}
	this->animation = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_MOTION, 5);
	this->alphaStep = 1.0f / 15.0f;
	g_pMGameGLInterface->SetMaterialPart(this->sprite->wholeMesh->parts[1].texture, eMATERIALPART_DIFFUSE, 0xFFFFD600);
}

// Address: 0x00106390
CTargetMarker::~CTargetMarker() {
}

// Address: 0x001063A0
// States: 0 start, 2 scale from 10 down to 1 in growing steps, 3 loop the animation, 5 scale back up, 6 delete. Stays
// only while the owner shows its window (IsSpriteOn).
void CTargetMarker::Exec0Default() {
	TICK_EVERY(this);
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	switch (this->state) {
	case STATE_NEW:
		// start on a frame, since counter counts frames
		if (!g_frame) {
			break;
		}
		this->player = owner->GetViewportIndex();
		this->frame = 0.0f;
		this->counter = 0;
		this->state = STATE_SHRINKS;
	case STATE_SHRINKS:
		// counter counts frames, each tick moves its share of the step
		if (g_frame) {
			this->counter++;
		}
		this->scale = this->scale - ((float)(this->counter - 1) * 0.03f + 0.45f) * g_step;
		this->alpha += this->alphaStep * g_step;
		if (this->scale <= 1.0f) {
			this->alpha = this->scale = 1.0f;
			this->counter = 0xF;
			this->state = STATE_SHOWN;
		}
		break;
	case STATE_SHOWN:
		this->frame += this->speed * g_step;
		if (this->frame >= (float)this->animation->frames - 1.0f) {
			this->frame = (float)this->animation->frames - this->frame;
		}
		break;
	case STATE_GROWS:
		if (g_frame) {
			this->counter--;
		}
		this->scale += ((float)(this->counter + 1) * 0.03f + 0.45f) * g_step;
		this->alpha -= this->alphaStep * g_step;
		if (this->scale >= 10.0f) {
			this->scale = 10.0f;
			this->alpha = 0.0f;
			this->counter = 0;
			this->state = STATE_ENDS;
		}
		break;
	case STATE_ENDS:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
	if (!(this->flags & FLAG_STAYS)) {
		// check IsSpriteOn once a frame, follow the point every tick
		if (!g_frame || owner->IsSpriteOn(this->m_ActID) == 1) {
			if (this->target != NULL) {
				this->position.x = this->target->x;
				this->position.y = this->target->y;
				this->position.z = this->target->z;
			}
		} else {
			this->state = STATE_ENDS;
		}
	}
}

// Address: 0x001068E0
// Draws the sprite, tinted, at the projected point when it is in front of the camera and the owner shows it
// (or with FLAG_ALWAYS_SHOWN). A marker that follows a point ends when the owner lets it go.
void CTargetMarker::DrawListDefault(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(owner->cameraId);
	if (this->state != STATE_ENDS) {
		switch (phase) {
		case eDRAWPHASE_OPAQUE1:
		case eDRAWPHASE_SORTED1:
		case eDRAWPHASE_OPAQUE2:
		case eDRAWPHASE_SORTED2:
			if (!(this->flags & FLAG_STAYS) && owner->IsSpriteOn(this->m_ActID) == 0) {
				this->state = STATE_ENDS;
				return;
			}
			if ((owner->partFlags & eWINDOWPART_TARGETMARKERS) || (this->flags & FLAG_ALWAYS_SHOWN)) {
				if (this->sprite != NULL) {
					BOOL front = FALSE;
					D3DVECTOR position;
					PushIdentityMatrix();
					g_pMGameGLInterface->SetProjection(camera->finalFov, 1.0f, 4000.0f);
					LookAt(&camera->cameraPosition, &camera->cameraTarget, camera->cameraRoll);
					TransformVertex(&position, &this->position);
					if (position.z > 1.0f) {
						front = TRUE;
					}
					g_pMGameGLInterface->ProjectToScreen(this->screen, &position);
					PopMatrix();
					g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
					if (front) {
						g_pMGameGLInterface->SetDepthBias(-25.0f);
						PUSH_FRONT_LIGHT(0xFFFFFF);
						PushIdentityMatrix();
						TranslateCoord(&this->offset);
						this->PlaceSprite(&position);
						TranslateCoord(&position);
						Scale(this->scale, this->scale, 1.0f);
						if (this->alpha > 0.0f) {
							this->sprite->alphaOverride = this->alpha;
							g_pMGameGLInterface->SetMaterialPart(this->sprite->wholeMesh->parts[1].texture, eMATERIALPART_DIFFUSE, this->colour);
							this->sprite->Draw(this->animation, this->frame);
							g_pMGameGLInterface->SetMaterialPart(this->sprite->wholeMesh->parts[1].texture, eMATERIALPART_DIFFUSE, 0xFFFFD600);
							this->sprite->alphaOverride = -1.0f;
						}
						g_lightStack.PopPart();
						PopMatrix();
						g_pMGameGLInterface->SetDepthBias(0.0f);
					}
				}
			}
			break;
		case eDRAWPHASE_DEPTH1:
		case eDRAWPHASE_DEPTH2:
			this->m_fZ = 0.9f;
			break;
		}
	}
}

// Address: 0x00106580
void CTargetMarker::EndSprite() {
	this->state = STATE_ENDS;
}

// The constructor's place shows that it calls an inline member defined behind it; that it is this one is not certain.
inline void CTargetMarker::SetColour(DWORD colour) {
	this->colour = colour;
}

// Address: 0x00106590
// fast doubles the animation speed and tints the sprite red
void CTargetMarker::SetPace(BOOL fast) {
	if (this->state != STATE_ENDS) {
		if (fast) {
			this->speed = 2.0f;
			this->SetColour(0xFFFF1800);
		} else {
			this->speed = 1.0f;
			this->SetColour(0xFFFFD600);
		}
	}
}

// Address: 0x001065C0
// Where the sprite goes, as CPlayerBubble::PlaceSprite: its point on the 640x480 screen as an offset from the
// middle of the player's view.
void CTargetMarker::PlaceSprite(D3DVECTOR * out) {
	switch (g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED)) {
	default:
		out->x = this->screen[0] * 0.1f;
		out->y = this->screen[1] * -0.1f;
		break;
	case 4:
		switch (this->player) {
		case 0:
			out->x = this->screen[0] * 0.2f;
			out->y = this->screen[1] * -0.2f;
			break;
		case 1:
			out->x = (this->screen[0] - 320.0f) * 0.2f;
			out->y = this->screen[1] * -0.2f;
			break;
		case 2:
			out->x = this->screen[0] * 0.2f;
			out->y = (this->screen[1] - 240.0f) * -0.2f;
			break;
		case 3:
			out->x = (this->screen[0] - 320.0f) * 0.2f;
			out->y = (this->screen[1] - 240.0f) * -0.2f;
			break;
		}
		break;
	case 3:
		switch (this->player) {
		case 0:
			out->x = this->screen[0] * 0.2f;
			out->y = this->screen[1] * -0.2f;
			break;
		case 1:
			out->x = (this->screen[0] - 320.0f) * 0.2f;
			out->y = this->screen[1] * -0.2f;
			break;
		case 2:
			out->x = (this->screen[0] - 160.0f) * 0.2f;
			out->y = (this->screen[1] - 240.0f) * -0.2f;
			break;
		}
		break;
	case 2:
		switch (this->player) {
		case 0:
			out->x = this->screen[0] * 0.2f;
			break;
		case 1:
			out->x = (this->screen[0] - 320.0f) * 0.2f;
			break;
		}
		if (this->screen[1] < 240.0f) {
			out->y = (this->screen[1] + this->screen[1] - 240.0f) * -0.1f;
		} else {
			out->y = ((this->screen[1] - 240.0f) + (this->screen[1] - 240.0f) + 240.0f) * -0.1f;
		}
		break;
	}
	out->z = 0.0f;
}
