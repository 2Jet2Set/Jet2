/* JSRF Decompilation: JSRF/CFlockMember.cpp
Object 0x000D4470-0x000D516D: the mission object CFlockMember (vtable
0x001CE478, 0x3D0 bytes), one of a flock that the factory 0x000D4F40 makes for
a mission object, the sound callback that the factory stores in its owner, and the factory.

Evidence for the edges. The previous object, CTrailWalker (CTrailWalker),
ends with the state 0x000D4440 (0x000D446A); 0x000D4470 is the sound callback
that the factory 0x000D4F40 stores in its owner (0xE8), the counterpart of
RequestEventSound, and its jump tables (0x000D4558, 0x000D457C) end at 0x000D458F.
0x000D4590 is the constructor of CFlockMember, which the factory calls (it
allocates 0x3D0 bytes). This object holds the callback, the constructor, the
destructor 0x000D47B0 (stores both vtables, 0x001CE478 and 0x001CE46C at 0x44,
and jumps to ~CPathEnemy), the overrides of slots 16 (0x000D47D0), 17
(0x000D47F0, the body of CPathEnemy's, which the linker folds into this
copy) and 46 (0x000D4860), 59 vcall thunks (0x000D4B90 ...
0x000D4F30, 16 bytes each, for the tables of member pointers of
CPathEnemy; not written), the factory, and the scalar deleting destructor
0x000D5150 (slot 0). The function after it, 0x000D5170, is a state function of
CTrailWalker again (TrailWalkerStates).

Order. The callback, the factory that stores it, then the class. The factory
waits for the constructor behind it, so it comes out behind the thunks, which
end the first pass, and ahead of the scalar deleting destructor. Its data (0x00216A90-0x00216DC7: two tag
volumes, the parameters of the walk and of the state machine, the formations of
the flock, the collider) sits between the data of CTrailWalker (up to
0x00216A8F) and the state table of its later methods (0x00216DC8). Its
exception handler stubs are 0x00188B38 (constructor) and 0x00188B71 (factory).
*/

#include "CFlockMember.hpp"
#include "Files.hpp"

// The mark of the tag (an absolute pointer to it is in the tag) and the tag
// that the flock registers
// Address: 0x00216A90
static TagMarkSource g_flockTagMark = {
	{ {
		{ -30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, 30.0f },
		{ -30.0f, -40.0f, 30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ -30.0f, 40.0f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.06456f, 0.015944f },
	{ 0.0f, 14.56456f, 0.015944f }
};

// Address: 0x00216B38
static TagData g_flockTag = {
	{ {
		{ -30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ 30.0f, -40.0f, 30.0f },
		{ -30.0f, -40.0f, 30.0f },
		{ 30.0f, -40.0f, -30.0f },
		{ -30.0f, 40.0f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.06456f, 0.015944f },
	{ { (UINT)&g_flockTagMark }, 1 },
	eTAGTYPE_SS, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x00216BF0
static FlockRouteParams g_flockWalkParams = {
	0x12C, 0.9259259f, 1.1574074f, 0.1388889f, 0.023148147f, 0.015277779f, 40.0f, 20.0f, 20.0f, 10.0f, 3.0f,
	5.0f, 100.0f, 300.0f, 600.0f, 0.06388889f, 1.3888888f, 80.0f, 0x30, 0x1555, 0x38E, 0, 0xB4
};

// Address: 0x00216C4C
static FlockStateParams g_flockStateParams = { 0xF0, 0xB4, 0x258, 200.0f, NULL };

// The places of the members of a flock of 1 to 5 (one more than the members)
// Address: 0x00216C60
static D3DVECTOR g_flockFormation1[2] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 0.0f, 0.0f, 15.0f }
};
// Address: 0x00216C78
static D3DVECTOR g_flockFormation2[3] = {
	{ -10.0f, 0.0f, -10.0f },
	{ 10.0f, 0.0f, -10.0f },
	{ 0.0f, 0.0f, 15.0f }
};
// Address: 0x00216C9C
static D3DVECTOR g_flockFormation3[4] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 15.0f, 0.0f, 8.0f },
	{ -15.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x00216CCC
static D3DVECTOR g_flockFormation4[5] = {
	{ 8.0f, 0.0f, -10.0f },
	{ -23.0f, 0.0f, -4.0f },
	{ 23.0f, 0.0f, 2.0f },
	{ -8.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x00216D08
static D3DVECTOR g_flockFormation5[6] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 25.0f, 0.0f, -3.0f },
	{ -25.0f, 0.0f, -3.0f },
	{ 14.0f, 0.0f, 8.0f },
	{ -14.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x00216D50
static D3DVECTOR * g_flockFormations[5] = { g_flockFormation1, g_flockFormation2, g_flockFormation3, g_flockFormation4, g_flockFormation5 };

// Address: 0x00216D64
static int g_flockFlags_MAYBE = 0x2239;

// The sphere of the collider: two parts of radius 4 and a bound of 9
// Address: 0x00216D68
static ColliderSpherePart g_flockSphereParts[2] = {
	{ { 0.0f, 14.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 4 },
	{ { 0.0f, 4.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 4 }
};
// Address: 0x00216DB0
static ColliderSphere g_flockSphere = { g_flockSphereParts, 2, { 0.0f, 9.0f, 0.0f, 9.0f } };

// Inline: folded into 0x000B3DE0 (slot 15, inherited; the vtable needs a copy)
inline void CPathEnemy::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000D4470
// Status: matching
// The sound for an event of the owner (the callback that MakeFlock stores in
// it): the events 8, 16 and 17 pick one of a few at random.
int __cdecl PlayFlockSound(int event, int position) {
	int sound = g_missionGeometry->GetSoundGroup(4);
	int id;
	switch (event) {
	case 0:
		sound = 0x22;
		id = 0;
		break;
	case 1:
		sound = 0x22;
		id = 1;
		break;
	case 2:
		sound = 0x22;
		id = 2;
		break;
	case 8:
		id = (int)(g_missionPlayer->random->get() * 3.0f);
		break;
	case 12:
		id = 0xE;
		break;
	case 16:
		id = 0x14 - (int)(g_missionPlayer->random->get() * -5.0f);
		break;
	case 17:
		id = 0x19 - (int)(g_missionPlayer->random->get() * -3.0f);
		break;
	case 19:
		id = 0x1D;
		break;
	default:
		return -1;
	}
	if (id == -1) {
		return -1;
	}
	return g_missionPlayer->RequestSound(sound, id, (D3DVECTOR *)position);
}

// Address: 0x000D4F40
// Status: matching
// The node calls and copies go through the bird and the plain prev pointer:
// bird->Update (not through a converted node pointer, which loads the vtable
// after the pushes), prev = bird directly after it (node in ebx), and the
// position read as prev->position each time (a named position pointer makes
// the origin copy alias-conservative and swaps ebx and edi).
void MakeFlock(CFlock * owner) {
	CRouteWalker * walk = new CRouteWalker;
	CFlockState_MAYBE * state = new CFlockState_MAYBE;
	walk->params = (RouteWalkerParams *)&g_flockWalkParams;
	walk->owner = owner;
	state->owner = owner;
	state->params = (MissionStateParams *)&g_flockStateParams;
	g_flockStateParams.curveStep_MAYBE = (UINT *)&walk->params->curveWords_MAYBE[4];
	owner->walker = (CMissionMachine_MAYBE *)walk;
	owner->flockState_MAYBE = (CMissionMachine_MAYBE *)state;
	owner->formation = (DWORD)g_flockFormations[owner->memberCount - 1];
	owner->first = NULL;
	owner->callback = PlayFlockSound;
	int * angles = (int *)&owner->angles;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&owner->position.x);
	RotateZ(angles[2]);
	RotateY(angles[1] + 0x8000);
	RotateX(angles[0]);
	CPathNode * prev = NULL;
	for (UINT i = 0; i < (UINT)owner->memberCount; i++) {
		CFlockMember * bird = new CFlockMember(owner, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)0);
		bird->params = (EnemyParams *)walk;
		bird->AddToPath(prev, owner, i);
		prev = bird;
		TransformVertex(&prev->position.x, (float *)(owner->formation + i * sizeof(D3DVECTOR)));
		bird->drawPosition = prev->position;
		prev->origin = prev->position;
		prev->angles = *(Angles *)&owner->angles;
	}
	PopMatrix();
}

// The state tables, defined at the end of the file.
extern PathEnemyState g_flockStates[30];
extern PathEnemyState g_flockAnimationStates[30];

// Address: 0x000D4590
// Status: matching
CFlockMember::CFlockMember(CFlock * lpParent, eACTID ActID, eACTFLAG Flags)
	: CPathEnemy(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 4, 0, 0);
	this->model = (EnemyModel *)file->models[0];
	this->file = (AnimationTable *)file->animation;
	this->animationPhase = 0;
	this->animation_state = this->lastAnimationState = 6;
	this->animation = this->file->entries[0x3C / 4];
	this->secondFrame = 0.0f;
	this->frame = 0.0f;
	this->overlayFrame = 0.0f;
	this->blendFrame = 0.0f;
	this->state = 0;
	this->flags |= 0x101;
	*(D3DVECTOR4 *)&this->sphereCentre = *(D3DVECTOR4 *)((BYTE *)this->model->secondMesh + 0x54);
	this->typeFlags = g_flockFlags_MAYBE;
	this->states = g_flockStates;
	this->animationStates = g_flockAnimationStates;
	this->pose1 = (Motion *)NewAnimation(this->file->entries[0], 1);
	this->pose2 = NewAnimation(this->file->entries[0], 1);
	this->blendPose = NewAnimation(this->file->entries[0], 1);
	PoseTreeAtTime(this->model->meshes, this->pose1, 0, this->animation, 0.0f);
	this->collider = g_collisionManager.createColliderSphere(&g_flockSphere);
	this->colliderTemplate = &g_flockSphere;
	this->sweepFrom.w = 4.0f;
	this->sweepTo.w = 4.0f;
	if (lpParent->flags & 0x4000) {
		this->tag = g_lpTagManager.registerTag_MAYBE(&g_flockTag, -1, -1, TRUE, 0.5f, 1, this->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->flags |= 0x1000;
	}
	this->point = g_pointRegistry.AddMember(1, FALSE, -1, -1);
	if (this->point != -1) {
		g_pointRegistry.SetPointEnabled(this->point, FALSE);
	}
}

// Address: 0x000D47B0
// Status: matching
CFlockMember::~CFlockMember() {
}

// Address: 0x000D47D0
// Status: matching
void CFlockMember::Reset() {
	CPathEnemy::Reset();
	this->hitState_MAYBE = 1;
}

// Address: 0x000D47F0
// Status: matching
// Symbol: ?Start_MAYBE@CFlockMember@@UAEXXZ
// Slot 17, the body of CPathEnemy's (CPathEnemy). The linker keeps this
// copy, so the vtables of the whole family point here.
void CFlockMember::Start_MAYBE() {
	if (!(this->flags & 0x100)) {
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, 1);
		}
	}
	if (this->flags & 0x10) {
		this->state = 3;
		this->animation_state = 1;
		return;
	}
	if (!(this->flags & 1)) {
		this->state = 2;
		this->animation_state = 7;
		return;
	}
	this->HandleContacts();
}

// Slots 36 and 38: copies of slots 32 and 27 that the linker folded.
inline void CPathEnemy::LandRight_MAYBE() {
	if (this->animationPhase == 2) {
		this->state = 0x11;
		this->counter = 0;
	}
}

inline void CPathEnemy::LandLeft_MAYBE() {
	if (this->animationPhase == 2) {
		this->state = 0xC;
		this->counter = 0;
	}
}

// Address: 0x000D4860
// Status: matching
// The boost test goes into a BOOL first: tested inline, VC7 lays the boost
// block in front of the body of the hit of kind 0 with its own epilogues,
// where the original aligns the loop (mov edi, edi) and puts that body first,
// ending it with a jump to the loop epilogue (the returns are breaks). The side
// test is written as >= (BounceRight in the then-arm). Found by permute.py, reduced
// by llm_permute --tidy and by hand.
void CFlockMember::HandleContacts() {
	if (this->hitState_MAYBE == 0) {
		CPathEnemy::HandleContacts();
		return;
	}
	float speed = 0.0f;
	D3DVECTOR left;
	D3DVECTOR side;
	for (EnemyContact * hit = this->hits; hit != NULL; hit = hit->next) {
		if (hit->kind == 0) {
			if (this->owner->flags & 1) {
				this->owner->flags |= 0x800;
			}
			g_missionGeometry->ReflectContact(&this->direction, (ColliderResult *)hit, 0.1f, 1.0f);
			if (this->direction.x != 0.0f || this->direction.z != 0.0f) {
				this->direction.y = 0.0f;
				vNormalized(&this->direction, &this->direction);
				speed = g_missionPlayer->playerSpeed;
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction((eACTID)0x2C);
			BOOL boosting = player != NULL && player->boostTimer > 0;
			if (!boosting) {
				if (this->hitState_MAYBE == 0 && this->TryPickUpPlayer()) {
					break;
				}
				vProd(&this->direction, &hit->normal, -hit->depth);
				this->drawPosition.x += this->direction.x;
				this->flags |= 0x80;
				this->drawPosition.z += this->direction.z;
				break;
			}
			g_missionGeometry->DirectionFromAngles((int *)&this->angles, &left.x);
			float d = vDot(&this->direction, &left);
			this->speed = speed;
			if (d > 0.7f) {
				this->BounceForward();
			} else if (d < -0.7f) {
				this->BounceBackward();
			} else {
				vVecProd(&side, &left, &this->direction);
				if (side.y >= 0.0f) {
					this->BounceRight();
				} else {
					this->BounceLeft();
				}
			}
			if (this->speed > 2.3148148f) {
				this->speed = 2.3148148f;
			}
			g_missionGeometry->NudgeDirection(&g_missionPlayer->moveVector, &this->direction);
			this->flags = (this->flags & 0xFAFF7FFF) | 0x200000;
			PushIdentityMatrix();
			SetTranslateTransformedCoord(&this->position.x);
			this->model->Animate(this->pose1, 0.0f);
			this->model->LoadMeshMatrix(8);
			TransformVertex(&left.x, NULL);
			CEffectManager * sounds = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
			if (sounds != NULL) {
				sounds->CreateEffect(0x27, &left, NULL);
			}
			this->model->LoadMeshMatrix(0);
			SpawnFadingModel(0);
			EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 4, 0, 0);
			this->model = (EnemyModel *)file->models[1];
			this->flags &= ~0x1000;
			this->hitState_MAYBE = 0;
			this->model->LoadMeshMatrix(0xB);
			TransformVertex(&left.x, NULL);
			this->owner->RunCallback(0x10, (int)&left);
			this->owner->RunCallback(0x13, (int)&left);
			PopMatrix();
			return;
		}
		if (hit->kind == 1) {
			vProd(&this->direction, &hit->normal, hit->depth * -0.5f);
			this->drawPosition.x += this->direction.x;
			this->drawPosition.z += this->direction.z;
		}
	}
}

// Address: 0x000D5150
// Status: matching
// CFlockMember::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0018AFB0
// Status: matching
// Symbol: _$E1
// Address: 0x00257CF0
PathEnemyState g_flockStates[30] = {
	&CPathEnemy::Reset, &CPathEnemy::Start_MAYBE, &CPathEnemy::WaitForAnimEnd,
	&CPathEnemy::FollowPath, &CPathEnemy::StartHop, &CPathEnemy::Airborne,
	&CPathEnemy::AwaitLanding_MAYBE, &CPathEnemy::GetUp_MAYBE, &CPathEnemy::ReturnToPath_MAYBE,
	&CPathEnemy::FlyForwardSoft_MAYBE, &CPathEnemy::FlyForwardHard_MAYBE, &CPathEnemy::LandForward_MAYBE,
	&CPathEnemy::PauseForward_MAYBE, &CPathEnemy::RecoverForward_MAYBE, &CPathEnemy::FlyBackwardSoft_MAYBE,
	&CPathEnemy::FlyBackwardHard_MAYBE, &CPathEnemy::LandBackward_MAYBE, &CPathEnemy::PauseBackward_MAYBE,
	&CPathEnemy::RecoverBackward_MAYBE, &CPathEnemy::FlyRight_MAYBE, &CPathEnemy::LandRight_MAYBE,
	&CPathEnemy::FlyLeft_MAYBE, &CPathEnemy::LandLeft_MAYBE, &CPathEnemy::Held_MAYBE,
	&CPathEnemy::DropForward_MAYBE, &CPathEnemy::DropBackward_MAYBE, &CPathEnemy::Tagged_MAYBE,
	&CPathEnemy::Escape_MAYBE, &CPathEnemy::FallAway_MAYBE, &CPathEnemy::Vanish_MAYBE,
};

// Address: 0x0018B1A0
// Status: matching
// Symbol: _$E3
// Address: 0x00257DE0
PathEnemyState g_flockAnimationStates[30] = {
	&CPathEnemy::Stand_MAYBE, &CPathEnemy::Walk_MAYBE, &CPathEnemy::Hop_MAYBE,
	&CPathEnemy::PlayOnce19, &CPathEnemy::PlayLoop21, &CPathEnemy::PlayOnce20,
	&CPathEnemy::LookAround_MAYBE, &CPathEnemy::PlayOnce2, &CPathEnemy::PlayOnce27,
	&CPathEnemy::PlayOnce28, &CPathEnemy::PlayOnce29, &CPathEnemy::PlayOnce7,
	&CPathEnemy::PlayOnce22, &CPathEnemy::PlayOnce23, &CPathEnemy::PlayOnce24,
	&CPathEnemy::PlayOnce6, &CPathEnemy::PlayOnce33, &CPathEnemy::PlayOnce34,
	&CPathEnemy::PlayOnce35, &CPathEnemy::PlayOnce36, &CPathEnemy::GrabPlayer_MAYBE,
	&CPathEnemy::HoldPlayer_MAYBE, &CPathEnemy::PlayOnce29FromFrame11, &CPathEnemy::PlayOnce22Again,
	&CPathEnemy::Counterpart_MAYBE, &CPathEnemy::HoldLastFrame, &CPathEnemy::Drop_MAYBE,
	&CPathEnemy::PlayOnce13, &CPathEnemy::Bounce_MAYBE, &CPathEnemy::PlayOnce11,
};
