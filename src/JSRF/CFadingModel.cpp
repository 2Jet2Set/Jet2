/* JSRF Decompilation: JSRF/CFadingModel.cpp
Object 0x000C4510-0x000C4CEF: the effect actions CFadingModel (vtable
0x001CDDE0) and CBouncingParticle (vtable 0x001CDE20) and the two free functions
that make them (0x000C4B70, 0x000C4BE0). Evidence for the edges: the
constructors 0x000C4510 and 0x000C4850 store the vtables and have exception
handler blocks of their own (0x1887C8, shared); their slots (0x000C4670,
0x000C47F0 and 0x000C4960, 0x000C4C60, 0x000C4A10) lie between them and the
makers; both classes use the scalar deleting destructor 0x000121B0 shared
with other classes (no destructor of their own; it is CDrawBase's). The previous function,
0x000C44F0, is the scalar deleting destructor of CFlockState_MAYBE/CFlockChain_MAYBE
(MissionMachine); the next function, 0x000C4CF0, is the constructor of
CThrownObject (ThrownObject), whose scalar deleting destructor is 0x000C57E0.
Whether these two classes are one object with the following ones is not
settled: the free functions between them call the constructors of both.
*/

#include <string.h>
#include "CFadingModel.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"

struct SegmentHits;

// Address: 0x000C4510
// Status: matching
// Takes the model and the animation of the kind from the enemy file and, if
// the mission manager (action 0xE8) exists, starts the effect of the kind at
// the position of the matrix; kinds 2 and 3 start four and two more effects
// that follow the model.
CFadingModel::CFadingModel(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, UINT kind)
	: CActBase(lpParent, ActID, Flags) {
	void ** file = (void **)FileGet(eFILETYPE_ENEMY, g_fadingModelFiles[kind], 0, 0);
	this->progress = ((Progress **)file[0])[g_fadingModelModels[kind]];
	this->animation = (Motion *)((short **)file[6])[g_fadingModelAnimations[kind]];
	this->frame = 0.0f;
	this->fade = 1.0f;
	this->kind = kind;
	StoreMatrix(this->matrix);
	memset(this->handles, 0, sizeof(this->handles));
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (manager != NULL) {
		D3DVECTOR4 position;
		TransformVertex(&position.x, NULL);
		if (kind == 4) {
			position.y += 10.0f;
		}
		manager->CreateEffect(g_fadingModelEffects[kind], (D3DVECTOR *)&position, NULL);
		switch (kind) {
		case 3:
			for (int i = 0; i < 2; i++) {
				this->handles[i] = manager->CreateEffect(0x7D, (D3DVECTOR *)&position, NULL);
			}
			break;
		case 2:
			for (int i = 0; i < 4; i++) {
				this->handles[i] = manager->CreateEffect(0x7D, (D3DVECTOR *)&position, NULL);
			}
			break;
		}
	}
}

// Address: 0x000C4670
// Status: matching
// Plays the animation and deletes the action at its end; the last 30 frames
// fade the model out. The effects that follow the model are moved to its
// nodes.
void CFadingModel::Exec0Default() {
	if (!addModOrClamp(this->animation, &this->frame, 0.5f, TRUE)) {
		if ((float)this->animation->frames - 1.0f - this->frame <= 30.0f) {
			this->fade -= 1.0f / 60.0f;
			if (this->fade < 0.0f) {
				this->fade = 0.0f;
			}
		}
	} else {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
	if (this->handles[0] != 0) {
		CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
		if (manager != NULL) {
			this->progress->Animate(this->animation, this->frame);
			switch (this->kind) {
			case 3: {
				int nodes[2];
				nodes[0] = 3;
				nodes[1] = 4;
				for (UINT i = 0; i < 2; i++) {
					D3DVECTOR4 position;
					this->progress->LoadMeshMatrix(nodes[i]);
					TransformVertex(&position.x, NULL);
					manager->SetDirection(this->handles[i], (D3DVECTOR *)&position);
				}
				break;
			}
			case 2: {
				int nodes[4];
				nodes[0] = 1;
				nodes[1] = 2;
				nodes[2] = 3;
				nodes[3] = 4;
				for (UINT i = 0; i < 4; i++) {
					D3DVECTOR4 position;
					this->progress->LoadMeshMatrix(nodes[i]);
					TransformVertex(&position.x, NULL);
					manager->SetDirection(this->handles[i], (D3DVECTOR *)&position);
				}
				break;
			}
			}
		}
	}
}

// Address: 0x000C47F0
// Status: matching
void CFadingModel::DrawListDefault(unsigned phase) {
	MultiMatrix(this->matrix);
	switch (phase) {
	case 8:
		this->progress->alphaOverride = this->fade;
		this->progress->Draw((Motion *)*(DWORD *)&this->animation, this->frame);
		break;
	case 7: {
		D3DVECTOR position;
		TransformVertex(&position.x, NULL);
		this->m_fZ = position.z;
		break;
	}
	}
}

// Slots 12 and 15: bodies that the linker folded into other objects.
inline void CFadingModel::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CFadingModel::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000C4850
// Status: matching
// A particle at the position that moves along the direction (turned a
// quarter either way by the parity of the position).
CBouncingParticle::CBouncingParticle(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction, float heading_MAYBE)
	: CActBase(lpParent, ActID, Flags) {
	this->model = ((Progress **)(*(void ***)FileGet(eFILETYPE_ENEMY, 5, 0, 0)))[4];
	this->position = *position;
	this->tilt_MAYBE = 0;
	this->spin_MAYBE = 0;
	*(float *)&this->heading_MAYBE = heading_MAYBE;
	this->speed = 0.46296296f;
	this->gravity = 0.8333333f;
	this->life = 1.0f;
	this->bounced = 0;
	MGLROTATE rotation;
	rotation.axis[0] = 0.0f;
	rotation.axis[1] = 1.0f;
	rotation.axis[2] = 0.0f;
	rotation.angle = 0x4000;
	if ((int)this->position.x & 1) {
		rotation.angle = -0x4000;
	}
	PushIdentityMatrix();
	Rotate(&rotation);
	TransformNormal(&this->velocity.x, &direction->x);
	PopMatrix();
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = 0xFFFF;
}

// Address: 0x000C4960
// Status: matching
void CBouncingParticle::Exec0Default() {
	if (this->life <= 0.0f) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	} else if (this->bounced != 0) {
		this->life -= 1.0f / 120.0f;
		if (this->life < 0.0f) {
			this->life = 0.0f;
		}
	}
	this->position.x = this->velocity.x * this->speed + this->position.x;
	this->position.z = this->velocity.z * this->speed + this->position.z;
	this->position.y = this->position.y + this->gravity;
	this->gravity = this->gravity - 1.0f / 36.0f;
	g_collisionManager.makeAABB(&this->query.bounds, &this->position, 1, 4.0f);
	g_collisionManager.addQuery(&this->query, -1);
}

// Address: 0x000C4A10
// Status: matching
void CBouncingParticle::DrawListDefault(unsigned phase) {
	if (this->life > 0.0f) {
		SetTranslateTransformedCoord(&this->position.x);
		RotateY(this->heading_MAYBE);
		RotateY(this->spin_MAYBE);
		RotateY(this->tilt_MAYBE);
		switch (phase) {
		case 8:
			this->model->alphaOverride = this->life;
			this->model->Draw(0, 0);
			break;
		case 7: {
			D3DVECTOR transformed;
			TransformVertex(&transformed.x, NULL);
			this->m_fZ = transformed.z;
			break;
		}
		}
	}
}

// Slots 12 and 15: bodies that the linker folded into other objects.
inline void CBouncingParticle::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CBouncingParticle::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000C4A90
// Status: matching
// Pushes the particle out of the contact and reflects its movement at the
// normal, losing 30% of its speed.
void CBouncingParticle::BounceOff(BounceHit * hit, BOOL stage) {
	D3DVECTOR * normal;
	if (stage) {
		vAdd(&this->position, &hit->stagePush);
		normal = &hit->stageNormal;
	} else {
		vAdd(&this->position, &hit->objectPush);
		normal = &hit->objectNormal;
	}
	D3DVECTOR direction = this->velocity;
	direction.x = direction.x * this->speed;
	direction.y = this->gravity;
	direction.z = direction.z * this->speed;
	float length = vNormalizedEx(&direction, &direction);
	float dot = vDot(&direction, normal);
	vAddProd(&direction, normal, dot * -2.0f);
	vMultNorm(&direction, &direction, length * 0.7f);
	this->gravity = direction.y;
	direction.y = 0.0f;
	this->speed = vNormalizedEx(&this->velocity, &direction);
}

// Address: 0x000C4B70
// Status: matching
void SpawnFadingModel(UINT kind) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	new CFadingModel(mission, (eACTID)-1, (eACTFLAG)0x100, kind);
}

// Address: 0x000C4BE0
// Status: matching
void SpawnParticle(int kind, D3DVECTOR * position, D3DVECTOR * direction, float heading_MAYBE) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	if (kind == 0) {
		new CBouncingParticle(mission, (eACTID)-1, (eACTFLAG)0x100, position, direction, heading_MAYBE);
	}
}

// Address: 0x000C4C60
// Status: matching
// Looks for a contact when the query has results and bounces off it.
void CBouncingParticle::Exec1Default() {
	if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
		SegmentHits probe;
		void * hit;
		if (g_collisionManager.TraceSphere(&this->query.results, &this->position, 4.0f, &probe, 0xFFFF, -1)) {
			int kind = g_collisionManager.NearestContact(&probe, &hit);
			if (kind == 0) {
				this->BounceOff((BounceHit *)hit, TRUE);
				this->bounced = 1;
			} else {
				this->BounceOff((BounceHit *)hit, FALSE);
				this->bounced = 1;
			}
		}
	}
}

// Address: 0x0021616C
int g_fadingModelEffects[6] = { 0x7c, 0x7b, 0x7b, 0x7b, 0x7c, 0x7b };

// Address: 0x00216184
int g_fadingModelAnimations[6] = { 0x28, 4, 0, 4, 2, 5 };

// Address: 0x0021619C
int g_fadingModelModels[6] = { 2, 3, 3, 4, 1, 4 };

// Address: 0x002161B4
int g_fadingModelFiles[6] = { 4, 9, 7, 6, 0xf, 2 };
