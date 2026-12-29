/* A ribbon through the points added to it (AddPoint). It fades out when it stops getting them. */

#include "CRibbon.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021B218
// Collider sphere of the bodies
static ColliderSpherePart g_ribbonBodyPart = { { 0.0f, 2.0f, 0.0f, 2.0f }, { 0.0f, 0.0f, 0.0f }, 9, 0xD };
// Address: 0x0021B23C
static ColliderSphere g_ribbonBody = { &g_ribbonBodyPart, 1, { 0.0f, 2.0f, 0.0f, 2.0f } };

// The parts of FileGet(eFILETYPE_ENEMY, 0xD, 0, 0) the ribbon uses
struct RibbonFile {
	CModel * *   models;       // 0x00
	UINT modelCount; void * partTextures; UINT partTexturesCount; void * textureKeys; UINT textureCount;
	AnimationTable * animation;    // 0x18
};
// Must match PeopleRecord of FileManager (getEnemy) member for member
#include <stddef.h>
#include "../Files/FileManager.hpp"
static_assert(offsetof(RibbonFile, models) == offsetof(PeopleRecord, models), "RibbonFile::models");
static_assert(offsetof(RibbonFile, modelCount) == offsetof(PeopleRecord, modelCount), "RibbonFile::modelCount");
static_assert(offsetof(RibbonFile, partTextures) == offsetof(PeopleRecord, partTextures), "RibbonFile::partTextures");
static_assert(offsetof(RibbonFile, partTexturesCount) == offsetof(PeopleRecord, partTexturesCount), "RibbonFile::partTexturesCount");
static_assert(offsetof(RibbonFile, textureKeys) == offsetof(PeopleRecord, textureKeys), "RibbonFile::textureKeys");
static_assert(offsetof(RibbonFile, textureCount) == offsetof(PeopleRecord, textureCount), "RibbonFile::textureCount");
static_assert(offsetof(RibbonFile, animation) == offsetof(PeopleRecord, animations), "RibbonFile::animation");

// Address: 0x000F37B0
CRibbon::CRibbon(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * firstPoint)
	: CActBase(lpParent, ActID, Flags) {
	RibbonFile * file = (RibbonFile *)FileGet(eFILETYPE_ENEMY, eENEMY_TRAIN, 0, 0);
	this->model = file->models[2];
	this->animation = file->animation->entries[0x12];
	this->frame = 0.0f;
	if (firstPoint != NULL) {
		this->points[0] = *firstPoint;
		this->count = 1;
	} else {
		this->count = 0;
	}
	this->flags = 0;
	this->scale = 1.0f;
	for (int i = 0; i < 75; i++) {
		this->bodies[i].collider = g_collisionManager.createColliderSphere(&g_ribbonBody);
		this->bodies[i].mask1 = 0x200;
		this->bodies[i].mask2 = 0x400;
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
	if (flags & 2) {
		this->scale = this->scale - 0.008333334f * g_step;
		if (this->scale < 0.0f) {
			this->scale = 0.0f;
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else if ((flags & 1) && g_frame) {
		this->flags = flags | 2;
	}
	if (this->scale > 0.5f) {
		UINT j = 0;
		for (UINT i = 0; i < this->count; i += 2) {
			*(D3DVECTOR *)&this->bodies[j].collider->parts->sphere = this->points[i];
			*(D3DVECTOR *)&this->bodies[j].collider->bounds = this->points[i];
			g_collisionManager.addColliderSphereQuery(&this->bodies[j]);
			j++;
		}
	}
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (g_frame) {
		this->flags |= 1;
	}
}

// Address: 0x000F3A20
void CRibbon::DrawListDefault(unsigned phase) {
	if (this->count >= 2) {
		switch (phase) {
		case 0xC: {
			D3DVECTOR place;
			vLerp(&place, &this->points[0], &this->points[this->count - 1], 0.5f);
			TransformVertex(&place.x, &place.x);
			this->m_fZ = place.z;
			break;
		}
		case 0xD: {
			float frame = this->frame;
			this->model->alphaOverride = this->scale;
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			for (UINT i = 1; i < this->count; i++) {
				D3DVECTOR mid = this->points[i];
				D3DVECTOR diff;
				vDiff(&diff, &mid, &this->points[i - 1]);
				int angle = ATan(diff.x, diff.z);
				vAddProd(&mid, &diff, 0.5f);
				PushMatrix();
				TranslateCoord(&mid.x);
				RotateY(angle + 0x4000);
				TranslateX(-1.0f);
				TranslateY(2.0f);
				this->model->Draw(this->animation, frame);
				PopMatrix();
				AdvanceMotionFrame(this->animation, &frame, 0.5f, FALSE);
			}
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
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
		case 0xC: {
			D3DVECTOR place;
			vLerp(&place, &this->points[0], &this->points[this->count - 1], 0.5f);
			TransformVertex(&place.x, &place.x);
			this->m_fZ = place.z;
			break;
		}
		case 0xD: {
			float frame = this->frame;
			this->model->alphaOverride = this->scale;
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			for (UINT i = 1; i < this->count; i++) {
				D3DVECTOR mid = this->points[i];
				D3DVECTOR diff;
				vDiff(&diff, &mid, &this->points[i - 1]);
				int angle = ATan(diff.x, diff.z);
				vAddProd(&mid, &diff, 0.5f);
				PushMatrix();
				TranslateCoord(&mid.x);
				RotateY(angle + 0x4000);
				TranslateX(-1.0f);
				TranslateY(2.0f);
				this->model->Draw(this->animation, frame);
				PopMatrix();
				AdvanceMotionFrame(this->animation, &frame, 0.5f, FALSE);
			}
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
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
	this->flags &= ~1;
}

// Address: 0x000F3DA0
int __cdecl CreateRibbon(D3DVECTOR * point) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	int id = g_lpActMan->GetFreeActionID(eACTID_EFFECT_MIN, eACTID_EFFECT_MAX);
	if (id >= 0) {
		new CRibbon(mission, (eACTID)id, (eACTFLAG)0x1000, point);
		return id;
	}
	return -1;
}

