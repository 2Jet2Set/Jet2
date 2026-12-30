/* An effect of eight strips that spread from one point and turn toward another */

#include <string.h>
#include "CHomingTrail.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x002166B8
// Collider sphere of the strips
static ColliderSpherePart g_trailSpherePart = { { { 0.0f, 0.0f, 0.0f }, 1.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SLAM, eENEMY_AKUMU };
// Address: 0x002166DC
static ColliderSphere g_trailSphere = { &g_trailSpherePart, 1, { { 0.0f, 0.0f, 0.0f }, 2.0f } };

// Address: 0x000D01A0
CHomingTrail::CHomingTrail(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position) : CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_AKUMU, 0, 0);
	this->texture = file->textureKeys[11];
	this->state = STATE_GROWS;
	this->start = *position;
	this->frames = 1;
	this->alpha = 1.0f;
	this->flags = 0;
	UINT angle = 0;
	CHomingTrailStrip * * slot = this->strips;
	for (; angle < DEG(360); angle += DEG(45)) {
		D3DVECTOR direction = { 0.0f, 0.707f, -0.707f };
		PushMatrix();
		RotateZ(angle + DEG(22.5));
		TransformNormal(&direction, &direction);
		PopMatrix();
		*slot = new CHomingTrailStrip(this, &direction, angle);
		slot++;
	}
}

// Address: 0x000CFA90
CHomingTrail::~CHomingTrail() {
	for (int i = 0; i < 8; i++) {
		delete this->strips[i];
	}
}

// Address: 0x000D02F0
void CHomingTrail::DrawListDefault(unsigned phase) {
	if (phase == eDRAWPHASE_BLENDED3 && this->frames > 1) {
		SET_LIGHTING(FALSE);
		SET_TEXTURE(0, g_textureSlots.getTexIndex(this->texture));
		g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
		g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
		for (int i = 0; i < 8; i++) {
			this->strips[i]->DrawStrip();
		}
		g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
		g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	}
}

// Address: 0x000CFB00
void CHomingTrail::SetEndpoints(D3DVECTOR * start, D3DVECTOR * end) {
	this->start = *start;
	this->end = *end;
}

// Address: 0x000CFB40
BOOL CHomingTrail::IsRunning() {
	if (!(this->flags & FLAG_ENDED)) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x000CFB50
void CHomingTrail::RequestStop() {
	if (this->state == STATE_GROWS) {
		this->state = STATE_FADES_OUT;
	}
	this->flags |= FLAG_STOP;
}

// Address: 0x000CFB70
// A strip that leaves the effect's start in the given direction. handle stays uninitialized if there is no effect
// manager (original bug).
CHomingTrailStrip::CHomingTrailStrip(CHomingTrail * owner, D3DVECTOR * direction, int phase) {
	this->owner = owner;
	this->points[0] = owner->start;
	vNormalized(&this->direction, direction);
	this->turnRate = 0;
	this->phase = phase;
	for (int i = 0; i < 10; i++) {
		this->queries[i].collider = g_collisionManager.createColliderSphere(&g_trailSphere);
		this->queries[i].mask1 = 1 << eCOLLIDERTYPE_SLAM;
		this->queries[i].mask2 = 1 << eCOLLIDERTYPE_MANIKIN;
		this->queries[i].results = NULL;
	}
	g_pMGameGLInterface->CreateBuffers(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1, 1200, 0, 0, &this->buffer);
	float inverse[4];
	vNegate((D3DVECTOR *)inverse, direction);
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager != NULL) {
		this->handle = manager->CreateEffect(eEFFECT_HOMINGTRAIL, &this->points[0], (D3DVECTOR *)inverse);
	}
}

// Address: 0x000D0410
// Moves the strip's start with the effect, extends it for 600 frames and queues colliders for at most ten points near
// the player
void CHomingTrailStrip::UpdateStrip() {
	this->points[0] = this->owner->start;
	if (this->owner->frames < 600) {
		if (g_frame) {
			this->SwayTurnRate();
			this->ExtendTrail();
		} else if (this->owner->state == 0 && this->owner->frames > 1) {
			// between frames, move the newest point and the effect at the strip's end
			D3DVECTOR * head = &this->points[this->owner->frames - 1];
			vAddProd(head, &this->direction, 1.6203704f * g_step);
			CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
			if (manager != NULL) {
				manager->SetPosition(this->handle, head);
			}
		}
	}
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	UINT count = 0;
	if (player != NULL && player->invulnerableTimer == 0 && this->owner->alpha > 0.5f) {
		for (UINT i = 0; i < this->owner->frames; i++) {
			if (vDistSquared(&g_missionPlayer->playerPosition, &this->points[i]) < 400.0f) {
				ColliderSphere * collider = this->queries[count].collider;
				ColliderSpherePart * part = collider->parts;
				collider->bounds.centre = this->points[i];
				part->sphere.centre = this->points[i];
				g_collisionManager.addColliderSphereQuery(&this->queries[count]);
				count++;
				if (count >= 10) {
					return;
				}
			}
		}
	}
}

// Address: 0x000D0530
int MakeHomingTrail(CActBase * parent, D3DVECTOR * position) {
	int ActID = g_lpActMan->GetFreeActionID(eACTID_EFFECT_MIN, eACTID_EFFECT_MAX);
	if (ActID >= 0) {
		new CHomingTrail(parent, (eACTID)ActID, eACTFLAG_BLENDED3, position);
		return ActID;
	}
	return -1;
}

// Address: 0x000D05C0
void CHomingTrail::Exec0Default() {
	TICK_EVERY(this);
	switch (this->state) {
	case STATE_ENDS:
		this->flags |= FLAG_ENDED;
		if (this->flags & FLAG_STOP) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		this->state++;
		break;
	case STATE_FADES_OUT:
		for (int i = 0; i < 8; i++) {
			this->strips[i]->UpdateStrip();
		}
		this->alpha -= (1.0f / 60.0f) * g_step;
		if (this->alpha <= 0.0f) {
			this->alpha = 0.0f;
			this->state = STATE_ENDS;
		}
		break;
	case STATE_GROWS:
		for (int i = 0; i < 8; i++) {
			this->strips[i]->UpdateStrip();
		}
		// one point per frame
		if (g_frame) {
			this->frames++;
			if (this->frames >= 600) {
				this->frames = 600;
				this->state = STATE_FADES_OUT;
			}
		}
		break;
	}
}

// Address: 0x000CFC70
CHomingTrailStrip::~CHomingTrailStrip() {
	if (this->handle >= 0) {
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (manager != NULL) {
			manager->DeleteEffect(this->handle);
		}
	}
	if (this->buffer != NULL) {
		this->buffer->Release();
	}
	for (int i = 0; i < 10; i++) {
		if (this->queries[i].collider != NULL) {
			g_collisionManager.freeCollider(this->queries[i].collider);
		}
	}
}

// Address: 0x000CFCE0
// Draws the strip as a ribbon, two vertices per point
void CHomingTrailStrip::DrawStrip() {
	HomingTrailVertex * vertex = (HomingTrailVertex *)g_scratchPad;
	DWORD colour = ((int)(this->owner->alpha * 255.0f) << 24) | 0xFFFFFF;
	D3DVECTOR previous;
	PushMatrix();
	TranslateCoord(&this->points[0]);
	TransformVertex(&previous, NULL);
	PopMatrix();
	for (UINT i = 1; i < this->owner->frames; i++) {
		D3DVECTOR current;
		PushMatrix();
		TranslateCoord(&this->points[i]);
		TransformVertex(&current, NULL);
		PopMatrix();
		D3DVECTOR side;
		vDiff(&side, &current, &previous);
		if (vNormalizedEx(&side, &side) > 0.0f) {
			D3DVECTOR normal;
			vNormalized(&normal, &previous);
			vVecProd(&side, &side, &normal);
			vNormalized(&side, &side);
		} else {
			side.x = 1.0f;
			side.y = 0.0f;
			side.z = 0.0f;
		}
		vProd(&side, &side, 2.0f);
		vSum(&vertex->position, &previous, &side);
		float u = (float)i;
		vertex->u = u;
		vertex->v = 0.0f;
		vertex->colour = colour;
		vertex++;
		vDiff(&vertex->position, &previous, &side);
		vertex->u = u;
		vertex->v = 1.0f;
		vertex->colour = colour;
		vertex++;
		if (i < this->owner->frames - 1) {
			previous = current;
		} else {
			vCopy(&vertex->position, &current);
			vertex->u = u;
			vertex->v = 0.0f;
			vertex->colour = colour;
			vertex++;
			vCopy(&vertex->position, &current);
			vertex->u = u;
			vertex->v = 1.0f;
			vertex->colour = colour;
			vertex++;
		}
	}
	if (this->buffer->LockVertices((BYTE * *)&vertex, 0) >= 0) {
		memcpy(vertex, g_scratchPad, this->owner->frames * sizeof(HomingTrailVertex) * 2);
		this->buffer->UnlockVertices();
	}
	PushIdentityMatrix();
	g_pMGameGLInterface->setWorldTransform(0, (D3DMATRIX *)-1);
	this->buffer->SelectVertexShader();
	this->buffer->SetStreamSource(0);
	this->buffer->DrawTriangleStrip(this->owner->frames * 2 - 2);
	PopMatrix();
}

// Address: 0x000CFFE0
// Turns the direction toward the effect's end, then adds a point 1.62 further along it
void CHomingTrailStrip::ExtendTrail() {
	UINT frames = this->owner->frames;
	D3DVECTOR toEnd;
	vDiff(&toEnd, &this->owner->end, &this->points[frames - 1]);
	if (vNormalizedEx(&toEnd, &toEnd) > 0.0f) {
		float dot = vDot(&toEnd, &this->direction);
		if (FAbs(dot) < 0.999f) {
			MGLROTATE rotation;
			vVecProd(&rotation.axis, &this->direction, &toEnd);
			vNormalized(&rotation.axis, &rotation.axis);
			int angle = ACos(dot) & 0xFFFF;
			rotation.angle = g_missionGeometry->MoveAngleTowards(0, angle, this->turnRate);
			PushMatrix();
			Rotate(&rotation);
			TransformNormal(&this->direction, &this->direction);
			PopMatrix();
		}
	}
	this->points[frames] = this->points[frames - 1];
	D3DVECTOR * next = &this->points[frames];
	// Only this tick's part of the way, UpdateStrip moves it the rest. The last point gets the full length at once.
	vAddProd(next, &this->direction, frames + 1 >= 600 ? KMH(35) : 1.6203704f * g_step);
	vNegate(&toEnd, &this->direction);
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (manager != NULL) {
		if (next != NULL) {
			manager->SetPosition(this->handle, next);
		}
		manager->SetDirection(this->handle, &toEnd);
	}
}

// Address: 0x000D0140
// Sways the direction once the strip is longer than 30 points
void CHomingTrailStrip::SwayTurnRate() {
	if ((double)this->owner->frames > 30.0) {
		this->turnRate = DEG(2) + (int)(Cos(this->phase) * DEG(1));
		this->phase += DEG(1.5);
	}
}
