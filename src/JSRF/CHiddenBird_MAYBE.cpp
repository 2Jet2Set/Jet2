/* JSRF Decompilation: JSRF/CHiddenBird_MAYBE.cpp
Object 0x000E2070-0x000E2A1F: the mission object CHiddenBird_MAYBE (vtable
0x001CE980, 0x3D0 bytes), one of a flock that the factory 0x000E27F0 makes for
a mission object, the sound callback that the factory stores in its owner, and
the factory. It is the sibling of CFlockMember (CFlockMember) and
CBird (CBird), with the overrides of slots 16 (0x000E2490) and
46 (0x000E24B0) like CFlockMember.

Evidence for the edges. The previous object, CBird, ends with the
scalar deleting destructor 0x000E2050 (0x000E206D). 0x000E2070 is the sound
callback that the factory 0x000E27F0 stores in its owner (0xE8), with its jump
table 0x000E21EC and its byte index 0x000E2224 ending at 0x000E2251.
0x000E2260 is the constructor of CHiddenBird_MAYBE (vtable 0x001CE980, second
vtable 0x001CE974 at 0x44; exception handler 0x00188E78), which the factory
calls (it allocates 0x3D0 bytes). 0x000E2470 is the destructor (stores both
vtables and jumps to ~CPathEnemy, 0x000C7240), 0x000E2490 and 0x000E24B0 the
overrides of slots 16 and 46, 0x000E27F0 the factory (exception handler
0x00188EB1) and 0x000E2A00 the scalar deleting destructor (slot 0 of the
vtable). The next object starts at 0x000E2A20 with its own sound callback.
Its data is 0x00218170-0x002184A7 (the mark and the tag, the parameters of the
walk and of the machine, the formations of the flock, the collider) and
continues with the data of the next object.
*/

#include "CHiddenBird_MAYBE.hpp"
#include "Files.hpp"

// The mark of the tag (an absolute pointer to it is in the tag) and the tag
// that the flock registers
// Address: 0x00218170
static TagMarkSource g_hiddenBirdTagMark = {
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
	{ 0.0f, 26.996f, 0.0f },
	{ 0.0f, 14.279749f, 0.0f }
};

// Address: 0x00218218
static TagData g_hiddenBirdTag = {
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
	{ 0.0f, 26.996f, 0.0f },
	{ { (UINT)&g_hiddenBirdTagMark }, 1 },
	(eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x002182D0
static FlockRouteParams g_hiddenBirdWalkParams = {
	0x12C, 0.9259259f, 1.1574074f, 0.1388889f, 0.023148147f, 0.015277779f, 40.0f, 20.0f, 20.0f, 10.0f, 3.0f,
	5.0f, 100.0f, 300.0f, 600.0f, 0.055555556f, 1.3888888f, 80.0f, 0x30, 0x1555, 0x38E, 0, 0xB4
};

// Address: 0x0021832C
static FlockStateParams g_hiddenBirdStateParams = { 0xF0, 0xB4, 0x258, 200.0f, NULL };

// The places of the members of a flock of 1 to 5 (one more than the members)
// Address: 0x00218340
static D3DVECTOR g_hiddenBirdFormation1[2] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 0.0f, 0.0f, 15.0f }
};
// Address: 0x00218358
static D3DVECTOR g_hiddenBirdFormation2[3] = {
	{ -10.0f, 0.0f, -10.0f },
	{ 10.0f, 0.0f, -10.0f },
	{ 0.0f, 0.0f, 15.0f }
};
// Address: 0x0021837C
static D3DVECTOR g_hiddenBirdFormation3[4] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 15.0f, 0.0f, 8.0f },
	{ -15.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x002183AC
static D3DVECTOR g_hiddenBirdFormation4[5] = {
	{ 8.0f, 0.0f, -10.0f },
	{ -23.0f, 0.0f, -4.0f },
	{ 23.0f, 0.0f, 2.0f },
	{ -8.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x002183E8
static D3DVECTOR g_hiddenBirdFormation5[6] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 25.0f, 0.0f, -3.0f },
	{ -25.0f, 0.0f, -3.0f },
	{ 14.0f, 0.0f, 8.0f },
	{ -14.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x00218430
static D3DVECTOR * g_hiddenBirdFormations[5] = { g_hiddenBirdFormation1, g_hiddenBirdFormation2, g_hiddenBirdFormation3, g_hiddenBirdFormation4, g_hiddenBirdFormation5 };

// Address: 0x00218444
static int g_hiddenBirdFlags_MAYBE = 0x2239;

// The sphere of the collider: two parts of radius 4 and a bound of 9
// Address: 0x00218448
static ColliderSpherePart g_hiddenBirdColliderParts[2] = {
	{ { 0.0f, 14.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 5 },
	{ { 0.0f, 4.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 5 }
};
// Address: 0x00218490
static ColliderSphere g_hiddenBirdCollider = { g_hiddenBirdColliderParts, 2, { 0.0f, 9.0f, 0.0f, 9.0f } };

// Inline: folded into 0x000B3DE0 (slot 15, inherited; the vtable needs a copy)
inline void CPathEnemy::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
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

// Address: 0x000E2070
// Status: matching
// The sound for an event of the owner (the callback that MakeHiddenBirds_MAYBE stores in
// it): the events 10 and 16 pick one of a few at random.
int __cdecl PlayHiddenBirdSound_MAYBE(int event, int soundPosition) {
	int sound = g_missionGeometry->GetSoundGroup(5);
	int id;
	switch (event) {
	case 8:
		id = 0;
		break;
	case 43:
		id = 5;
		break;
	case 10:
		id = 6 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 44:
		id = 0xB;
		break;
	case 12:
		id = 0xC;
		break;
	case 45:
		id = 0xF;
		break;
	case 16:
		id = 0x10 - (int)(g_missionPlayer->random->get() * -3.0f);
		break;
	case 17:
		id = 0x13;
		break;
	case 18:
		id = 0x14;
		break;
	case 0:
		id = 0x15;
		break;
	case 1:
		id = 0x16;
		break;
	case 2:
		id = 0x17;
		break;
	case 19:
		id = 0x18;
		break;
	default:
		return -1;
	}
	if (id == -1) {
		return -1;
	}
	return g_missionPlayer->RequestSound(sound, id, (D3DVECTOR *)soundPosition);
}

// State tables in the original data (not yet recovered as data definitions).
extern PathEnemyState g_hiddenBirdStates[];
extern PathEnemyState g_hiddenBirdAnimationStates[];

// Address: 0x000E2260
// Status: matching
CHiddenBird_MAYBE::CHiddenBird_MAYBE(CFlock * lpParent, eACTID ActID, eACTFLAG Flags)
	: CPathEnemy(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 5, 0, 0);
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
	this->typeFlags = g_hiddenBirdFlags_MAYBE;
	this->states = g_hiddenBirdStates;
	this->animationStates = g_hiddenBirdAnimationStates;
	this->pose1 = (Motion *)NewAnimation(this->file->entries[0], 1);
	this->pose2 = NewAnimation(this->file->entries[0], 1);
	this->blendPose = NewAnimation(this->file->entries[0], 1);
	PoseTreeAtTime(this->model->meshes, this->pose1, 0, this->animation, 0.0f);
	this->collider = g_collisionManager.createColliderSphere(&g_hiddenBirdCollider);
	this->colliderTemplate = &g_hiddenBirdCollider;
	this->sweepFrom.w = 4.0f;
	this->sweepTo.w = 4.0f;
	if (lpParent->flags & 0x4000) {
		this->tag = g_lpTagManager.registerTag_MAYBE(&g_hiddenBirdTag, -1, -1, TRUE, 1.0f, 1, this->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->flags |= 0x1000;
	}
	this->point = g_pointRegistry.AddMember(1, FALSE, -1, -1);
}

// Address: 0x000E2470
// Status: matching
CHiddenBird_MAYBE::~CHiddenBird_MAYBE() {
}

// Address: 0x000E2490
// Status: matching
void CHiddenBird_MAYBE::Reset() {
	CPathEnemy::Reset();
	this->hitState_MAYBE = 3;
}

// Address: 0x000E24B0
// Status: matching
// Same function as CFlockMember::HandleContacts (CFlockMember), written the same way, with the boost test in a BOOL and
// the first exit as a break; the end differs: this one plays the effect at the mark (SpawnParticle) instead of
// resetting the model first.
void CHiddenBird_MAYBE::HandleContacts() {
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
			this->model->LoadMeshMatrix(0xB);
			TransformVertex(&left.x, NULL);
			SpawnParticle(0, &left, &this->direction, *(float *)&this->angles.y);
			EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 5, 0, 0);
			this->model = (EnemyModel *)file->models[1];
			this->flags &= ~0x1000;
			this->hitState_MAYBE = 0;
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

// Address: 0x000E27F0
// Status: matching
// The node calls and copies go through the bird and the plain prev pointer:
// bird->Update (not through a converted node pointer, which loads the vtable
// after the pushes), prev = bird directly after it (node in ebx), and the
// position read as prev->position each time (a named position pointer makes
// the origin copy alias-conservative and swaps ebx and edi).
void MakeHiddenBirds_MAYBE(CFlock * owner) {
	CRouteWalker * walk = new CRouteWalker;
	CFlockState_MAYBE * state = new CFlockState_MAYBE;
	walk->params = (RouteWalkerParams *)&g_hiddenBirdWalkParams;
	walk->owner = owner;
	state->owner = owner;
	state->params = (MissionStateParams *)&g_hiddenBirdStateParams;
	g_hiddenBirdStateParams.curveStep_MAYBE = (UINT *)&walk->params->curveWords_MAYBE[4];
	owner->walker = (CMissionMachine_MAYBE *)walk;
	owner->flockState_MAYBE = (CMissionMachine_MAYBE *)state;
	owner->formation = (DWORD)g_hiddenBirdFormations[owner->memberCount - 1];
	owner->first = NULL;
	owner->callback = PlayHiddenBirdSound_MAYBE;
	int * angles = (int *)&owner->angles;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&owner->position.x);
	RotateZ(angles[2]);
	RotateY(angles[1] + 0x8000);
	RotateX(angles[0]);
	CPathNode * prev = NULL;
	for (UINT i = 0; i < (UINT)owner->memberCount; i++) {
		CHiddenBird_MAYBE * bird = new CHiddenBird_MAYBE(owner, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)0);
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

// Address: 0x000E2A00
// Status: matching
// CHiddenBird_MAYBE::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0018B770
// Status: matching
// Symbol: _$E1
// Address: 0x002581A0
PathEnemyState g_hiddenBirdStates[] = {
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

// Address: 0x0018B960
// Status: matching
// Symbol: _$E3
// Address: 0x002580B0
PathEnemyState g_hiddenBirdAnimationStates[] = {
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
