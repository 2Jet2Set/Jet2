/* JSRF Decompilation: JSRF/TouchTrigger.cpp
Object 0x000C6B90-0x000C723F: the mission objects CTouchTrigger (vtable
0x001CE078) and its four kinds CTouchTriggerLong, CTouchTriggerShort, CTouchTriggerLong2,
CTouchTriggerShort2 (vtables 0x001CE0B8, 0x001CE0F8, 0x001CE138, 0x001CE178, 0x40
bytes apart) with the function that makes one of a kind (0x000C70A0).

Evidence for the edges. CTouchTrigger has no constructor of its own (the four
constructors call CActBase::CActBase and store their vtable; the store of its
own vtable is not emitted), only the destructor 0x000C6B90, which stores
0x001CE078, frees the collider and calls ~CActBase; the scalar deleting
destructor 0x000C71F0 calls it. The method of the base (slot 1, 0x000C6BF0)
is shared by all five vtables. The four kinds have no destructor: their
implicit destructor (0x000C7210, a jump to 0x000C6B90) and scalar deleting
destructor (0x000C7220) are COMDATs that the linker folded into one body for
all four. The factory 0x000C70A0 calls the four constructors (the only
callers; its jump table sits at 0x000C71D8, in .text). The function before
0x000C6B90, 0x000C6B50, is slot 2 of the vtable 0x001CE030 of the class made
by the constructor 0x000C6690 (the previous object); the next function,
0x000C7240, is the destructor of a different class hierarchy
(CPathEnemy). The exception handler stubs 0x00188928 (destructor),
0x00188948 (shared by the constructors) and 0x0018898C (factory) are
consecutive. The data (the four spheres at 0x00216240) is the first data of
the object; it ends at 0x002162D0 where the data of CPathEnemy begins.
The first function of the object, 0x000C6B90, lies before the range that this
file was assigned (0x000C6BF0).
*/

#include "TouchTrigger.hpp"


// Address: 0x000C6B90
// Status: matching
CTouchTrigger::~CTouchTrigger() {
	if (this->query.collider != NULL) {
		g_collisionManager.freeCollider(this->query.collider);
	}
}

// Address: 0x000C6BF0
// Status: matching
void CTouchTrigger::Exec0Default() {
	if (--this->counter <= 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (player != NULL && player->invulnerableTimer == 0) {
		g_collisionManager.addColliderSphereQuery(&this->query);
	}
}

// The spheres of the colliders of the four kinds (radius 40, 20, 40, 20)
// Address: 0x00216240
static ColliderSpherePart g_touchSphereLong = { { 0.0f, 0.0f, 0.0f, 40.0f }, { 0.0f, 0.0f, 0.0f }, 6, 0x12 };
// Address: 0x00216264
static ColliderSpherePart g_touchSphereShort = { { 0.0f, 0.0f, 0.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, 6, 0x12 };
// Address: 0x00216288
static ColliderSpherePart g_touchSphereLong2 = { { 0.0f, 0.0f, 0.0f, 40.0f }, { 0.0f, 0.0f, 0.0f }, 6, 0x12 };
// Address: 0x002162AC
static ColliderSpherePart g_touchSphereShort2 = { { 0.0f, 0.0f, 0.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, 6, 0x12 };

// Address: 0x000C6C40
// Status: matching
// Starts effect 0x21 at the position, lasts 120 frames and plays sound 0x22.
CTouchTriggerLong::CTouchTriggerLong(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position)
	: CTouchTrigger(lpParent, ActID, Flags) {
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (manager != NULL) {
		this->handle = manager->CreateEffect(0x21, position, NULL);
	}
	this->counter = 0x78;
	ColliderSphere sphere = { &g_touchSphereLong, 1, { g_touchSphereLong.sphere.x, g_touchSphereLong.sphere.y, g_touchSphereLong.sphere.z, g_touchSphereLong.sphere.w } };
	this->query.collider = g_collisionManager.createColliderSphere(&sphere);
	this->query.mask1 = 0x40;
	this->query.mask2 = 1;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&position->x);
	g_collisionManager.setupSphereCollider(this->query.collider, &sphere);
	PopMatrix();
	g_missionPlayer->RequestSound(0x22, 3, position);
}

// Address: 0x000C6D60
// Status: matching
// Effect 0x20, 60 frames, no sound.
CTouchTriggerShort::CTouchTriggerShort(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position)
	: CTouchTrigger(lpParent, ActID, Flags) {
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (manager != NULL) {
		this->handle = manager->CreateEffect(0x20, position, NULL);
	}
	this->counter = 0x3C;
	ColliderSphere sphere = { &g_touchSphereShort, 1, { g_touchSphereShort.sphere.x, g_touchSphereShort.sphere.y, g_touchSphereShort.sphere.z, g_touchSphereShort.sphere.w } };
	this->query.collider = g_collisionManager.createColliderSphere(&sphere);
	this->query.mask1 = 0x40;
	this->query.mask2 = 1;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&position->x);
	g_collisionManager.setupSphereCollider(this->query.collider, &sphere);
	PopMatrix();
}

// Address: 0x000C6E70
// Status: matching
// Effect 0x23, 120 frames and sound 0x22.
CTouchTriggerLong2::CTouchTriggerLong2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position)
	: CTouchTrigger(lpParent, ActID, Flags) {
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (manager != NULL) {
		this->handle = manager->CreateEffect(0x23, position, NULL);
	}
	this->counter = 0x78;
	ColliderSphere sphere = { &g_touchSphereLong2, 1, { g_touchSphereLong2.sphere.x, g_touchSphereLong2.sphere.y, g_touchSphereLong2.sphere.z, g_touchSphereLong2.sphere.w } };
	this->query.collider = g_collisionManager.createColliderSphere(&sphere);
	this->query.mask1 = 0x40;
	this->query.mask2 = 1;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&position->x);
	g_collisionManager.setupSphereCollider(this->query.collider, &sphere);
	PopMatrix();
	g_missionPlayer->RequestSound(0x22, 3, position);
}

// Address: 0x000C6F90
// Status: matching
// Effect 0x22, 60 frames, no sound.
CTouchTriggerShort2::CTouchTriggerShort2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position)
	: CTouchTrigger(lpParent, ActID, Flags) {
	CEffectManager * manager = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (manager != NULL) {
		this->handle = manager->CreateEffect(0x22, position, NULL);
	}
	this->counter = 0x3C;
	ColliderSphere sphere = { &g_touchSphereShort2, 1, { g_touchSphereShort2.sphere.x, g_touchSphereShort2.sphere.y, g_touchSphereShort2.sphere.z, g_touchSphereShort2.sphere.w } };
	this->query.collider = g_collisionManager.createColliderSphere(&sphere);
	this->query.mask1 = 0x40;
	this->query.mask2 = 1;
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&position->x);
	g_collisionManager.setupSphereCollider(this->query.collider, &sphere);
	PopMatrix();
}

// Address: 0x000C70A0
// Status: matching
// Makes the object of the kind (0 to 3); without a parent it belongs to the
// mission (action 9).
void MakeMissionObject(CActBase * parent, D3DVECTOR * position, UINT kind) {
	if (parent == NULL) {
		parent = g_lpActMan->GetAction(eACTID_MISSION);
	}
	switch (kind) {
	case 0:
		new CTouchTriggerLong(parent, (eACTID)-1, (eACTFLAG)0, position);
		break;
	case 1:
		new CTouchTriggerShort(parent, (eACTID)-1, (eACTFLAG)0, position);
		break;
	case 2:
		new CTouchTriggerLong2(parent, (eACTID)-1, (eACTFLAG)0, position);
		break;
	case 3:
		new CTouchTriggerShort2(parent, (eACTID)-1, (eACTFLAG)0, position);
		break;
	}
}

// 0x000C71F0 is the scalar deleting destructor of CTouchTrigger (slot 0 of
// its vtable). 0x000C7210 (a jump to the destructor above) and 0x000C7220 are
// the implicit destructor and scalar deleting destructor of the four kinds,
// which the linker folded into one body each; match.py accepts the vtable
// entries of the kinds as identical-code folds.

// Address: 0x000C71F0
// Status: matching
// CTouchTrigger::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000C7210
// Status: matching
// Symbol: ??1CTouchTriggerLong@@UAE@XZ
// The implicit destructor of the four kinds (a jump to ~CTouchTrigger), folded
// into one body.

// Address: 0x000C7220
// Status: matching
// Symbol: ??_GCTouchTriggerShort2@@UAEPAXI@Z
// The scalar deleting destructor of the four kinds, folded into one body.
// The copy kept
// lies behind the destructor kept, so it is not the first kind's: each
// kind's comes out ahead of its destructor.
