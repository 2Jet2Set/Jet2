/* A ribbon through the points added to it (AddPoint). It fades out when it stops getting them. */

#include "CRibbon.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021B218
// Collider sphere of the bodies
static ColliderSpherePart g_ribbonBodyPart = { { { 0.0f, 2.0f, 0.0f }, 2.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_BARRICADE, eENEMY_TRAIN };
// Address: 0x0021B23C
static ColliderSphere g_ribbonBody = { &g_ribbonBodyPart, 1, { { 0.0f, 2.0f, 0.0f }, 2.0f } };

// Address: 0x000F37B0
CRibbon::CRibbon(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * firstPoint)
	: CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_TRAIN, 0, 0);
	this->model = file->models[2];
	this->animation = file->animations[18];
	this->frame = 0.0f;
	if (firstPoint != NULL) {
		this->points[0] = *firstPoint;
		this->count = 1;
	} else {
		this->count = 0;
	}
	this->flags = 0;
	this->alpha = 1.0f;
	for (int i = 0; i < 75; i++) {
		this->bodies[i].collider = g_collisionManager.createColliderSphere(&g_ribbonBody);
		this->bodies[i].mask1 = 1 << eCOLLIDERTYPE_BARRICADE;
		this->bodies[i].mask2 = 1 << eCOLLIDERTYPE_MANIKIN;
		this->bodies[i].results = NULL;
	}
}

// Address: 0x000F38B0
CRibbon::~CRibbon() {
	for (int i = 0; i < 75; i++) {
		if (this->bodies[i].collider != NULL) {
			g_collisionManager.freeCollider(this->bodies[i].collider);
		}
	}
}

// Address: 0x000F3920
void CRibbon::Exec0Default() {
	TICK_EVERY(this);
	// Bit 0 means no point has come since the last frame (AddPoint clears it). Set and test it once a frame, or a
	// ribbon fed once a frame would start to fade between two points.
	UINT flags = this->flags;
	if (flags & FLAG_FADES) {
		this->alpha = this->alpha - 1.0f / 120.0f * g_step;
		if (this->alpha < 0.0f) {
			this->alpha = 0.0f;
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else if ((flags & FLAG_NO_NEW_POINT) && g_frame) {
		this->flags = flags | FLAG_FADES;
	}
	if (this->alpha > 0.5f) {
		UINT j = 0;
		for (UINT i = 0; i < this->count; i += 2) {
			this->bodies[j].collider->parts->sphere.centre = this->points[i];
			this->bodies[j].collider->bounds.centre = this->points[i];
			g_collisionManager.addColliderSphereQuery(&this->bodies[j]);
			j++;
		}
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (g_frame) {
		this->flags |= FLAG_NO_NEW_POINT;
	}
}

// Address: 0x000F3A20
void CRibbon::DrawListDefault(unsigned phase) {
	if (this->count >= 2) {
		switch (phase) {
		case eDRAWPHASE_DEPTH3: {
			D3DVECTOR place;
			vLerp(&place, &this->points[0], &this->points[this->count - 1], 0.5f);
			TransformVertex(&place, &place);
			this->m_fZ = place.z;
			break;
		}
		case eDRAWPHASE_SORTED3: {
			float frame = this->frame;
			this->model->alphaOverride = this->alpha;
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
			for (UINT i = 1; i < this->count; i++) {
				D3DVECTOR mid = this->points[i];
				D3DVECTOR diff;
				vDiff(&diff, &mid, &this->points[i - 1]);
				int angle = ATan(diff.x, diff.z);
				vAddProd(&mid, &diff, 0.5f);
				PushMatrix();
				TranslateCoord(&mid);
				RotateY(angle + DEG(90));
				TranslateX(-1.0f);
				TranslateY(2.0f);
				this->model->Draw(this->animation, frame);
				PopMatrix();
				AdvanceMotionFrame(this->animation, &frame, 0.5f, FALSE);
			}
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
			break;
		}
		}
	}
}

// Address: 0x000F3BB0
// As DrawListDefault, but it also advances the animation
void CRibbon::DrawListFreezeCam(unsigned phase) {
	if (this->count >= 2) {
		switch (phase) {
		case eDRAWPHASE_DEPTH3: {
			D3DVECTOR place;
			vLerp(&place, &this->points[0], &this->points[this->count - 1], 0.5f);
			TransformVertex(&place, &place);
			this->m_fZ = place.z;
			break;
		}
		case eDRAWPHASE_SORTED3: {
			float frame = this->frame;
			this->model->alphaOverride = this->alpha;
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
			for (UINT i = 1; i < this->count; i++) {
				D3DVECTOR mid = this->points[i];
				D3DVECTOR diff;
				vDiff(&diff, &mid, &this->points[i - 1]);
				int angle = ATan(diff.x, diff.z);
				vAddProd(&mid, &diff, 0.5f);
				PushMatrix();
				TranslateCoord(&mid);
				RotateY(angle + DEG(90));
				TranslateX(-1.0f);
				TranslateY(2.0f);
				this->model->Draw(this->animation, frame);
				PopMatrix();
				AdvanceMotionFrame(this->animation, &frame, 0.5f, FALSE);
			}
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
			{ extern float g_drawStep; AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }
			break;
		}
		}
	}
}

inline void CRibbon::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000F3D60
void CRibbon::AddPoint(D3DVECTOR * point) {
	if (this->count < 150) {
		this->points[this->count] = *point;
		this->count++;
	}
	this->flags &= ~FLAG_NO_NEW_POINT;
}

// Address: 0x000F3DA0
int __cdecl CreateRibbon(D3DVECTOR * point) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	int id = g_lpActMan->GetFreeActionID(eACTID_EFFECT_MIN, eACTID_EFFECT_MAX);
	if (id >= 0) {
		new CRibbon(mission, (eACTID)id, eACTFLAG_SORTED3, point);
		return id;
	}
	return -1;
}

