/* JSRF Decompilation: JSRF/ThrowingWalkerSlots.cpp
Object 0x000DB840-0x000DC9EE: the state machine CThrowingWalker (vtable
0x001CE780, 0x15C bytes) of a mission object that walks a list of points and
turns toward the player, derived from CPointWalker, the sound callback that
its factory 0x000DC3D0 stores in the owner, and the factory.

Evidence for the edges. The previous object (CPlacedEffect, CPlacedEffect)
ends with its scalar deleting destructor 0x000DB820 (0x000DB83D). The function
at 0x000DB840 has no vtable or exception handler:
it is the callback that the factory 0x000DC3D0 stores in the owner (0xE8), a
switch on the event with the jump table 0x000DB8A4 and its byte index
0x000DB8C0, which end at 0x000DB8E4, the counterpart of PlayEventSound. Then
come the constructor 0x000DB8F0 (vtable 0x001CE780, exception handler
0x00188D68, shared with the destructor 0x000DBA90), the slots 0x000DBBA0,
0x000DBD80, 0x000DBF00 and 0x000DBF40, the table-only states of
the table at 0x0021779c (0x000DBFA0, 0x000DC030, 0x000DC120, 0x000DC160,
0x000DC1A0, 0x000DC1C0; the first three entries
are in the base object, the ninth, 0x00011C90, is the empty function), the
helper 0x000DC1F0, the slot 0x000DC290, the test 0x000DC360, the factory
0x000DC3D0 and the scalar deleting destructor 0x000DC470 (slot 4), then the
slots 0x000DC490 and 0x000DC750 and the states 0x000DC800 and 0x000DC8E0 (the
last ends at 0x000DC9EE). The slot 0x000DC490 calls the states from entry 8 of
the table by the mode (0x98). The next function, 0x000DC9F0, is the sound
callback of the next object (CBounceMachine, constructor 0x000DCBC0; its jump
tables are 0x000DCB6C and 0x000DCBA0). The data of this object is
0x00217508-0x002177CB: a tag mark and the tag, the parameters, the record, the
collider and the vectors of the effects.
*/

#include <string.h>
#include "CThrowingWalker.hpp"

#define ANGLES(o) ((int *)&(o)->angles)

// The mark of the tag and the tag that the machine registers
// Address: 0x00217508
static TagMarkSource g_shotTagMark = {
	{ {
		{ -76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, 98.4694f },
		{ -76.259995f, -20.338135f, 98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ -76.259995f, 40.f, -98.4694f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 26.0f, 0.0f },
	{ 0.0f, 9.0f, 0.0f }
};

// Address: 0x002175B0
TagData g_shotTag = {
	{ {
		{ -76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ 76.259995f, -20.338135f, 98.4694f },
		{ -76.259995f, -20.338135f, 98.4694f },
		{ 76.259995f, -20.338135f, -98.4694f },
		{ -76.259995f, 40.f, -98.4694f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 26.0f, 0.0f },
	{ { (UINT)&g_shotTagMark }, 1 },
	(eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x00217668
ThrowingWalkerParams g_shotParams = {
	0.055555556f, 2.7777777f, 0.027777778f, 100.0f, 300.0f, 700.0f, 10.0f, 0xAAA, 1.3333334f, 0x10, 350.0f
};

// Address: 0x00217694
ThrowingWalkerRecord g_shotRecord = {
	0x6B, 1, 350.0f, 6, 0x6B, 1, 0x6B, 0x5A, 0
};

// The sphere of the collider: three parts of radius 20 along the z axis
// Address: 0x002176B8
static ColliderSpherePart g_shotColliderParts[3] = {
	{ { 0.0f, 0.0f, -30.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, 1, 7 },
	{ { 0.0f, 0.0f, 0.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, 1, 7 },
	{ { 0.0f, 0.0f, 30.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, 1, 7 }
};
// Address: 0x00217724
ColliderSphere g_shotCollider = { g_shotColliderParts, 3, { 0.0f, 8.0f, 0.0f, 11.0f } };

// The places of the throws, the effects of the first state and the effects of
// the second (in the model's space)
// Address: 0x0021773C
static D3DVECTOR g_shotPlaces[4] = {
	{ -36.691f, -5.68f, 8.737f },
	{ 36.691f, -5.68f, 8.737f },
	{ -31.3f, -5.68f, 7.657f },
	{ 31.3f, -5.68f, 7.657f }
};
// Address: 0x0021776C
static D3DVECTOR g_shotEffectPlacesA[2] = {
	{ -11.1991f, -6.6892f, -15.595f },
	{ 11.1991f, -6.6892f, -15.595f }
};
// Address: 0x00217784
static D3DVECTOR g_shotEffectPlacesB[2] = {
	{ -7.6264f, -1.0618f, 19.7616f },
	{ 7.6264f, -1.0618f, 19.7616f }
};

// The state functions by state number
// Address: 0x0021779C
ThrowingWalkerState g_shotStates[12] = {
	&CThrowingWalker::State0, &CThrowingWalker::State1, &CThrowingWalker::State2, &CThrowingWalker::State3,
	&CThrowingWalker::State4, &CThrowingWalker::State5, &CThrowingWalker::State6, &CThrowingWalker::State7,
	&CThrowingWalker::State8, &CThrowingWalker::State9, &CThrowingWalker::State10, &CThrowingWalker::State11
};

// Address: 0x000DC490
// Status: matching
// Plays the states of the mode and the effects of the owner.
void CThrowingWalker::Animate_MAYBE() {
	(this->*g_shotStates[8 + this->mode])();
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	RotateY(ANGLES(this->owner)[1] + 0x8000);
	RotateX(ANGLES(this->owner)[0]);
	RotateZ(ANGLES(this->owner)[2]);
	this->UpdateCollision();
	if (this->tag != -1 && !(this->owner->flags & 1)) {
		g_missionGeometry->RefreshTagPosition(this->tag);
	}
	if (this->state != 2) {
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
		if (effects != NULL) {
			D3DVECTOR normal;
			normal.x = 0.0f;
			normal.y = -1.0f;
			normal.z = 0.0f;
			D3DVECTOR * source = g_shotEffectPlacesA;
			int * handle = this->effectsA;
			for (int count = 2; count != 0; count--, handle++, source++) {
				D3DVECTOR vertex;
				TransformVertex(&vertex.x, &source->x);
				if (handle[0] < 0 || effects->IsOver(handle[0]) != 0) {
					handle[0] = effects->CreateEffect(0x30, &vertex, &normal);
					effects->SetBlend(handle[0], 1.0f);
				} else {
					effects->SetDirection(handle[0], &vertex);
				}
				if (handle[2] >= 0) {
					effects->DeleteEffect(handle[2]);
					handle[2] = -1;
				}
			}
		}
		this->owner->StopSoundHandle(&this->handleB);
		if (this->owner->IsSoundHandlePlaying(this->handleA)) {
			this->owner->PlaySoundAt(this->handleA, &this->owner->position);
		} else {
			this->handleA = this->owner->RunCallback(0x24, (int)&this->owner->position);
		}
		PopMatrix();
		return;
	}
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (effects != NULL) {
		D3DVECTOR normal;
		normal.x = 0.0f;
		normal.y = 0.0f;
		normal.z = 1.0f;
		D3DVECTOR * source = g_shotEffectPlacesB;
		int * handle = this->effectsB;
		for (int count = 2; count != 0; count--, handle++, source++) {
			D3DVECTOR vertex;
			TransformVertex(&vertex.x, &source->x);
			TransformNormal(&normal.x, &normal.x);
			if (handle[0] >= 0) {
				effects->SetDirection(handle[0], &vertex);
				effects->SetNormal(handle[0], &normal);
			} else {
				handle[0] = effects->CreateEffect(0x31, &vertex, &normal);
				effects->SetBlend(handle[0], 1.0f);
			}
			if (handle[-2] >= 0) {
				effects->DeleteEffect(handle[-2]);
				handle[-2] = -1;
			}
		}
	}
	this->owner->StopSoundHandle(&this->handleA);
	if (this->owner->IsSoundHandlePlaying(this->handleB)) {
		this->owner->PlaySoundAt(this->handleB, &this->owner->position);
	} else {
		this->handleB = this->owner->RunCallback(0x23, (int)&this->owner->position);
	}
	PopMatrix();
}

// Address: 0x000DC750
// Status: matching
// Puts the owner on the position, and catches the tag once it is hit.
void CThrowingWalker::Settle_MAYBE() {
	this->owner->position = this->position;
	if (!(this->owner->flags & 0x4000000)) {
		if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagFrame_MAYBE, &this->tagFraction)) {
			this->owner->flags |= 0x4000000;
			this->state = 5;
			this->owner->GiveBackCount(1);
			this->pointHeld = 1;
		} else {
			AddManagerPoint(this->owner->kind, &this->owner->position);
		}
		if (this->point != -1) {
			g_pointRegistry.SetPointPosition(this->point, &this->owner->position);
		}
	}
}

// Address: 0x000DC800
// Status: matching
// State 3: turns toward the player.
void CThrowingWalker::State3() {
	if (!(this->owner->flags & 0x1000000)) {
		int angles[3];
		*(Angles *)angles = *(Angles *)&this->owner->angles;
		D3DVECTOR direction;
		vDiff(&direction, &g_missionPlayer->playerPosition, &this->owner->position);
		this->TurnTowardPoint(angles, this->owner->playerDistance, &direction.x);
		if (this->mode == 0 && this->IsPlayerInAttackRange()) {
			int turn = angles[1] - ANGLES(this->owner)[1];
			turn = max(turn, -turn);
			if ((float)turn > 0.7f) {
				this->mode = 1;
			}
		}
		ANGLES(this->owner)[1] = angles[1];
	} else if (this->mode == 0 && this->IsPlayerInAttackRange()) {
		this->mode = 1;
	}
}

// Address: 0x000DC8E0
// Status: matching
// State 10 (mode 2): throws from one of four places every few frames.
void CThrowingWalker::State10() {
	if (this->IsPlayerInAttackRange()) {
		this->countdown--;
		if (this->countdown > 0) {
			return;
		}
		this->owner->flags |= 0x2000000;
		this->countdown = this->record->throwFrames_MAYBE;
		D3DVECTOR normal;
		normal.x = 0.0f;
		normal.y = 0.0f;
		normal.z = -1.0f;
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		RotateY(ANGLES(this->owner)[1] + 0x8000);
		D3DVECTOR vertex;
		TransformVertex(&vertex.x, &g_shotPlaces[this->table].x);
		TransformNormal(&normal.x, &normal.x);
		SpawnThrownShot(&vertex, &normal, this->owner->m_ActID);
		this->owner->RunCallback(0x25, (int)&vertex);
		PopMatrix();
		this->table++;
		if (this->table >= 4) {
			this->table = 0;
		}
	} else {
		this->mode = 3;
		this->countdown = this->record->rearmFrames_MAYBE;
	}
}

