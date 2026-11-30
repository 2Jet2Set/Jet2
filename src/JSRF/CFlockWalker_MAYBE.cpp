/* JSRF Decompilation: JSRF/CFlockWalker_MAYBE.cpp
Object 0x000F46B0-0x000F4C7D: the mission object CFlockWalker_MAYBE (vtable
0x001CF0E0, 0x3CC bytes), one of a flock that the factory 0x000F4A50 makes for
a mission object, the sound callback that the factory stores in its owner, and
the factory. It is the sibling of CBird (CBird) with other
parameters and other sounds.

Evidence for the edges. The previous object, RailModel (CRailSlider),
ends with its state function 0x000F4680 (0x000F46AB, then padding); 0x000F46B0
is the sound callback that the factory 0x000F4A50 stores in its owner (the
immediate at 0x000F4B14), with its jump table 0x000F47E0 and its byte index
0x000F4808 ending at 0x000F481B. 0x000F4820 is the constructor of
CFlockWalker_MAYBE (vtable 0x001CF0E0, second vtable 0x001CF0D8 at 0x44; exception
handler 0x001893D8), which the factory calls (it allocates 0x3CC bytes).
0x000F4A30 is the destructor (stores both vtables and jumps to ~CPathEnemy,
0x000C7240), 0x000F4A50 the factory (exception handler 0x00189411) and
0x000F4C60 the scalar deleting destructor (slot 0 of the vtable). The next
object starts at 0x000F4C80 with its own sound callback (HoverMember_MAYBE). Data
is 0x0021B2F0-0x0021B627: the mark and the tag, the parameters of the walk and
of the machine, the formations of the flock, the collider; the data of the
next object starts at 0x0021B628.
*/

#include "CFlockWalker_MAYBE.hpp"
#include "Files.hpp"

// The mark of the tag (an absolute pointer to it is in the tag) and the tag
// that the flock registers
// Address: 0x0021B2F0
static TagMarkSource g_walkerTagMark = {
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
	{ 0.0f, 24.055166f, 0.0f },
	{ 0.0f, 14.125756f, 0.0f }
};

// Address: 0x0021B398
static TagData g_walkerTag = {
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
	{ 0.0f, 24.055166f, 0.0f },
	{ { (UINT)&g_walkerTagMark }, 1 },
	(eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x0021B450
static FlockRouteParams g_walkerParams = {
	0x12C, 0.9259259f, 1.1574074f, 0.1388889f, 0.023148147f, 0.015277779f, 40.0f, 20.0f, 20.0f, 10.0f, 3.0f,
	5.0f, 100.0f, 300.0f, 600.0f, 0.05f, 1.3888888f, 80.0f, 0x30, 0x1555, 0x38E, 0, 0xB4
};

// Address: 0x0021B4AC
static FlockStateParams g_walkerStateParams = { 0xF0, 0xB4, 0x258, 200.0f, NULL };

// The places of the members of a flock of 1 to 5 (one more than the members)
// Address: 0x0021B4C0
static D3DVECTOR g_walkerFormation1[2] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 0.0f, 0.0f, 15.0f }
};
// Address: 0x0021B4D8
static D3DVECTOR g_walkerFormation2[3] = {
	{ -10.0f, 0.0f, -10.0f },
	{ 10.0f, 0.0f, -10.0f },
	{ 0.0f, 0.0f, 15.0f }
};
// Address: 0x0021B4FC
static D3DVECTOR g_walkerFormation3[4] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 15.0f, 0.0f, 8.0f },
	{ -15.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x0021B52C
static D3DVECTOR g_walkerFormation4[5] = {
	{ 8.0f, 0.0f, -10.0f },
	{ -23.0f, 0.0f, -4.0f },
	{ 23.0f, 0.0f, 2.0f },
	{ -8.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x0021B568
static D3DVECTOR g_walkerFormation5[6] = {
	{ 0.0f, 0.0f, -10.0f },
	{ 25.0f, 0.0f, -3.0f },
	{ -25.0f, 0.0f, -3.0f },
	{ 14.0f, 0.0f, 8.0f },
	{ -14.0f, 0.0f, 8.0f },
	{ 0.0f, 0.0f, 33.0f }
};
// Address: 0x0021B5B0
static D3DVECTOR * g_walkerFormations[5] = { g_walkerFormation1, g_walkerFormation2, g_walkerFormation3, g_walkerFormation4, g_walkerFormation5 };

// Address: 0x0021B5C4
static int g_walkerTypeFlags = 0x2239;

// The sphere of the collider: two parts of radius 4 and a bound of 9
// Address: 0x0021B5C8
static ColliderSpherePart g_walkerBodyParts[2] = {
	{ { 0.0f, 14.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 3 },
	{ { 0.0f, 4.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 3 }
};
// Address: 0x0021B610
static ColliderSphere g_walkerBody = { g_walkerBodyParts, 2, { 0.0f, 9.0f, 0.0f, 9.0f } };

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

// Address: 0x000F46B0
// Status: matching
// The sound for an event of the owner (the callback that CreateFlock stores in
// it): the events 10 and 16 pick one of a few at random.
int __cdecl FlockEventSound(int event, int position) {
	int sound = g_missionGeometry->GetSoundGroup(3);
	int id;
	switch (event) {
	case 10:
		id = 6 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 12:
		id = 0xC;
		break;
	case 16:
		id = 0x10 - (int)(g_missionPlayer->random->get() * -3.0f);
		break;
	case 17:
		id = 0x13;
		break;
	case 18:
		id = 0x19;
		break;
	case 0:
		sound = 0x22;
	case 8:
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
	default:
		return -1;
	}
	if (id == -1) {
		return -1;
	}
	return g_missionPlayer->RequestSound(sound, id, (D3DVECTOR *)position);
}

// State tables in the original data (not yet recovered as data definitions).
extern PathEnemyState g_walkerStateList[30];
extern PathEnemyState g_walkerAnimationStates[30];

// Address: 0x000F4820
// Status: matching
CFlockWalker_MAYBE::CFlockWalker_MAYBE(CFlock * lpParent, eACTID ActID, eACTFLAG Flags)
	: CPathEnemy(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 3, 0, 0);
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
	this->typeFlags = g_walkerTypeFlags;
	this->states = g_walkerStateList;
	this->animationStates = g_walkerAnimationStates;
	this->pose1 = (Motion *)NewAnimation(this->file->entries[0], 1);
	this->pose2 = NewAnimation(this->file->entries[0], 1);
	this->blendPose = NewAnimation(this->file->entries[0], 1);
	PoseTreeAtTime(this->model->meshes, this->pose1, 0, this->animation, 0.0f);
	this->collider = g_collisionManager.createColliderSphere(&g_walkerBody);
	this->colliderTemplate = &g_walkerBody;
	this->sweepFrom.w = 4.0f;
	this->sweepTo.w = 4.0f;
	if (lpParent->flags & 0x4000) {
		this->tag = g_lpTagManager.registerTag_MAYBE(&g_walkerTag, -1, -1, TRUE, 0.5f, 1, this->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
	}
	this->point = g_pointRegistry.AddMember(1, FALSE, -1, -1);
	if (this->point != -1) {
		g_pointRegistry.SetPointEnabled(this->point, FALSE);
	}
}

// Address: 0x000F4A30
// Status: matching
CFlockWalker_MAYBE::~CFlockWalker_MAYBE() {
}

// Address: 0x000F4A50
// Status: matching
// Makes the flock of a mission object.
// The node calls and copies go through the bird and the plain prev pointer:
// bird->Update (not through a converted node pointer, which loads the vtable
// after the pushes), prev = bird directly after it (node in ebx), and the
// position read as prev->position each time (a named position pointer makes
// the origin copy alias-conservative and swaps ebx and edi).
void CreateFlock(CFlock * owner) {
	CRouteWalker * walk = new CRouteWalker;
	CFlockState_MAYBE * state = new CFlockState_MAYBE;
	walk->params = (RouteWalkerParams *)&g_walkerParams;
	walk->owner = owner;
	state->owner = owner;
	state->params = (MissionStateParams *)&g_walkerStateParams;
	g_walkerStateParams.curveStep_MAYBE = (UINT *)&walk->params->curveWords_MAYBE[4];
	owner->walker = (CMissionMachine_MAYBE *)walk;
	owner->flockState_MAYBE = (CMissionMachine_MAYBE *)state;
	owner->formation = (DWORD)g_walkerFormations[owner->memberCount - 1];
	owner->first = NULL;
	owner->callback = FlockEventSound;
	int * angles = (int *)&owner->angles;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&owner->position.x);
	RotateZ(angles[2]);
	RotateY(angles[1] + 0x8000);
	RotateX(angles[0]);
	CPathNode * prev = NULL;
	for (UINT i = 0; i < (UINT)owner->memberCount; i++) {
		CFlockWalker_MAYBE * bird = new CFlockWalker_MAYBE(owner, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)0);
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

// Address: 0x000F4C60
// Status: matching
// CFlockWalker_MAYBE::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0018C1D0
// Status: matching
// Symbol: _$E1
// Address: 0x00258598
PathEnemyState g_walkerStateList[30] = {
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

// Address: 0x0018C3C0
// Status: matching
// Symbol: _$E3
// Address: 0x00258688
PathEnemyState g_walkerAnimationStates[30] = {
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
