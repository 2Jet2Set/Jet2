/* JSRF Decompilation: JSRF/CHiddenHoverMember_MAYBE.cpp
Object 0x000E2A20-0x000E3085: the class CHiddenHoverMember_MAYBE (vtable 0x001CEAC0, 53
slots; second vtable 0x001CEAB4 at 0x44; 0x204 bytes), one of the objects that
the factory 0x000E2F60 makes for a mission object, the sound callback that the
factory stores in its owner and the factory. It derives from CHoverMember_MAYBE
(HoverMember_MAYBE, constructor 0x000F5E70, destructor 0x000F60C0) and overrides
the slots 16 (0x000E2BF0, the start: its own tag and collider) and 35
(0x000E2D60: the hit, like CHiddenBird_MAYBE::HandleContacts). Its
constructor is expanded in the factory (a call of 0x000F5E70 and the two
stores of the vtables); the destructor is the implicit one, 0x000E3080, a
jump to 0x000F60C0, with the scalar deleting
destructor 0x000E3060 (slot 0) calling it.

Evidence for the edges. The previous object, CHiddenBird_MAYBE,
ends with its scalar deleting destructor 0x000E2A00 (0x000E2A1D). 0x000E2A20
is the sound callback that the factory 0x000E2F60 stores in its owner (0xE8),
with its jump table 0x000E2B8C and its byte index 0x000E2BC0 ending at
0x000E2BE9. Then come the method 0x000E2BF0 (slot 16; it registers the tag
0x00218550 and the collider 0x002186D0), the method 0x000E2D60 (slot 35), the
factory 0x000E2F60 (exception handler 0x00188ECB; it calls the base
constructor 0x000F5E70 and stores both vtables), the scalar deleting
destructor 0x000E3060 and the destructor body 0x000E3080. The next object
starts at 0x000E3090 (CFlockBird_MAYBE). Its data is 0x002184A8-0x002186FF; the
vectors at 0x002186E8-0x002186FF (0.055, -5, -1.18 and 0.055, -6, -1.18) are
the places of the effects of the base class (CHoverMember_MAYBE::ThrowFromModel reads
the first of 0x0021B868), and the numbers at 0x00218608 and 0x00218664 are the
same as the base class's g_hoverConfig and g_hoverDelays (the base constructor
points to its own; nothing in the image reads these). The slots 1 to 34
(except 16) are those of the base class.
*/

#include "CHiddenHoverMember_MAYBE.hpp"
#include "Files.hpp"

// The mark of the tag (an absolute pointer to it is in the tag) and the tag
// that the object registers
// Address: 0x002184A8
static TagMarkSource g_hoverMemberTagMark = {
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

// Address: 0x00218550
static TagData g_hoverMemberTag = {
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
	{ { (UINT)&g_hoverMemberTagMark }, 1 },
	(eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 }
};

// Address: 0x00218608
// The numbers of the base class (see g_hoverConfig); not read by any code
HoverConfig g_hoverMemberConfig_MAYBE = {
	0x12C, 0.9259259f, 1.1574074f, 0.1388889f, 0.023148147f, 0.015277779f, 40.0f, 20.0f, 20.0f, 10.0f, 3.0f,
	5.0f, 100.0f, 300.0f, 600.0f, 0.055555556f, 1.3888888f, 80.0f, 0x30, 0x1555, 0x38E, 0, 0xB4
};

// Address: 0x00218664
HoverDelays g_hoverMemberDelays_MAYBE = { 120, 1, 100.0f, 6, 6, 1, 30, 90, 0 };

// The sphere of the collider: two parts of radius 4 and a bound of 9
// Address: 0x00218688
static ColliderSpherePart g_hoverMemberColliderParts[2] = {
	{ { 0.0f, 14.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0x19 },
	{ { 0.0f, 4.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0x19 }
};
// Address: 0x002186D0
static ColliderSphere g_hoverMemberCollider = { g_hoverMemberColliderParts, 2, { 0.0f, 9.0f, 0.0f, 9.0f } };

// Address: 0x002186E8
// The places of the effects (the first is the one of the base class)
D3DVECTOR g_hoverEffectPlaces_MAYBE[2] = {
	{ 0.055f, -5.0f, -1.18f },
	{ 0.055f, -6.0f, -1.18f }
};

// Inline: folded into 0x000B3DE0 (slot 15, inherited; the vtable needs a copy)
inline void CHoverMember_MAYBE::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000E2A20
// Status: matching
// The sound for an event of the owner (the callback that MakeObjectChain stores
// in it): the events 10 and 16 pick one of a few at random.
int __cdecl PlayObjectsSound(int event, int position) {
	int sound = g_missionGeometry->GetSoundGroup(5);
	int id;
	switch (event) {
	case 8:
		id = 0;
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
	case 19:
		id = 0x18;
		break;
	case 4:
		sound = 0x22;
		id = 4;
		break;
	case 5:
		sound = 0x22;
	case 43:
		id = 5;
		break;
	default:
		return -1;
	}
	if (id == -1) {
		return -1;
	}
	return g_missionPlayer->RequestSound(sound, id, (D3DVECTOR *)position);
}

// Address: 0x000E2BF0
// Status: matching
// Slot 16: as the base class, with its own tag and collider; it stays hidden
// (flag 0x1000) until it is hit.
void CHiddenHoverMember_MAYBE::State0() {
	if (this->owner->flags & 0x4000) {
		this->tag = g_lpTagManager.registerTag_MAYBE(&g_hoverMemberTag, -1, -1, TRUE, 1.0f, 1, this->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
	}
	this->target = this->startPosition;
	this->position = this->startPosition;
	this->angles.z = 0;
	this->angles.x = 0;
	this->lastAnimState = 0;
	this->animState = 0;
	this->animPhase = 0;
	this->blendFrom = 0;
	this->turnAnim = 0;
	*(DWORD *)&this->frame = 0;
	this->turnPoseTime = 0;
	this->blendFromFrame = 0;
	this->turnFrame = 0;
	*(DWORD *)&this->fall = 0;
	*(DWORD *)&this->speed = 0;
	this->pickupSpawned = 0;
	this->counter = 0;
	this->pointHeld = 0;
	this->angles.y = this->startHeading;
	this->state = 1;
	this->drawFade_MAYBE = 1.0f;
	this->fadeStep = 0;
	this->fadeLevel = 1.0f;
	this->flags |= 0x1000;
	this->hidden_MAYBE = 3;
	this->collider = g_collisionManager.createColliderSphere(&g_hoverMemberCollider);
	this->colliderTemplate = &g_hoverMemberCollider;
	this->sphereQuery.collider = this->collider;
	this->sphereQuery.mask1 = 2;
	this->sphereQuery.mask2 = 1;
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000E2D60
// Status: matching
// Slot 35: while hidden, looks for the contact of the collider that comes
// from the player (kind 0) and, when the player is boosting, throws the
// object away from it: like CHiddenBird_MAYBE::HandleContacts.
void CHiddenHoverMember_MAYBE::BounceOffStage() {
	if (this->hidden_MAYBE == 0) {
		CHoverMember_MAYBE::BounceOffStage();
		return;
	}
	EnemyContact * hit = (EnemyContact *)this->sphereQuery.results;
	while (hit != NULL) {
		if (hit->kind == 0) {
			g_missionGeometry->ReflectContact(&this->moveDirection, (ColliderResult *)hit, 0.1f, 1.0f);
			if (this->moveDirection.x != 0.0f || this->moveDirection.z != 0.0f) {
				this->moveDirection.y = 0.0f;
				vNormalized(&this->moveDirection, &this->moveDirection);
			}
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction((eACTID)0x2C);
			if (player != NULL && player->boostTimer > 0) {
				D3DVECTOR side;
				this->owner->speed = 0;
				vVecProd(&side, &this->step, &this->moveDirection);
				if (side.y >= 0.0f) {
					this->StartLaunch();
				} else {
					this->StartHighLaunch();
				}
				this->flags = (this->flags & 0xFCFF7FFF) | 0xA00000;
				PushIdentityMatrix();
				SetTranslateTransformedCoord(&this->position.x);
				this->model->Animate(this->currentPose, 0.0f);
				this->model->LoadMeshMatrix(9);
				TransformVertex(&side.x, NULL);
				CEffectManager * sounds = (CEffectManager *)g_lpActMan->GetAction((eACTID)0xE8);
				if (sounds != NULL) {
					sounds->CreateEffect(0x27, &side, NULL);
				}
				this->model->LoadMeshMatrix(0xB);
				TransformVertex(&side.x, NULL);
				SpawnParticle(0, &side, &this->moveDirection, *(float *)&this->angles.y);
				EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 5, 0, 0);
				this->model = (EnemyModel *)file->models[3];
				this->flags &= ~0x1000;
				this->hidden_MAYBE = 0;
				this->owner->RunCallback(0x10, (int)&side);
				this->owner->RunCallback(0x13, (int)&side);
				PopMatrix();
				return;
			}
			break;
		}
		hit = hit->next;
	}
	this->flags &= ~0x800000;
}

// Address: 0x000E2F60
// Status: matching
// Makes an object for each record of the mission object and hands the owner
// the sound callback.
void __cdecl MakeObjectChain(CFlock * owner, HoverRecords * record) {
	HoverRecord * entry = record->records;
	CPathNode * prev = NULL;
	for (UINT i = 0; i < record->count; i++, entry++) {
		CHiddenHoverMember_MAYBE * member = new CHiddenHoverMember_MAYBE(owner, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)0x100, entry);
		// The original does not test the new object for NULL before it takes the path node.
		CPathNode * node = (CPathNode *)((BYTE *)member + sizeof(CActBase));
		node->AddToPath(prev, owner, i);
		prev = node;
	}
	owner->callback = PlayObjectsSound;
}

// Address: 0x000E3060
// Status: matching
// CHiddenHoverMember_MAYBE::`scalar_deleting_destructor', generated with the vtable.
