/* JSRF Decompilation: JSRF/CPlayer.cpp
Object 0x000432E0-0x0004493D (provisional name): PickupList, which copies the
pickups of a mission bin into an array of collectible objects, the action
class CCollectible, the spawned graffiti soul class CSpawnedGraffitiSoul,
CMysteryTapeCollectView, a draw-tree view, and the functions that spawn them.

Object boundaries. Within one object VC7 shares an exception handler block
(.text$x unwind funclets plus funcinfo) between functions whose blocks are
identical; identical blocks in different objects stay separate (checked on
ActSequence: its ten functions share one block, while the identical
~CActBase blocks of 0x0007AE10, ActSequence and 0x0007D5D0 are three
copies). Here one ~CActBase block (0x00187228) is shared by 0x000432E0,
0x00043710, 0x00043860, 0x00043C00, 0x00044250 and 0x000448B0, one
~CDrawBase block (0x00187248) by 0x00043950 and 0x00044660, one
operator-delete block (0x0018726B) by 0x00043B80 and the three spawners.
The previous object (CGraffitiSoulSpawnView and CGraffitiSoulCollectView,
0x00042820-0x00042CBD) has its own copies of the ~CDrawBase and delete blocks
(0x001871E8, 0x0018720B), and the next (0x00044940, 0x00044AE0) its own
~CActBase block (0x00187288), so the object lies strictly between them. Its
end is the scalar deleting destructor 0x00044920 of CSpawnedGraffitiSoul, whose
vtable only 0x00044250 and 0x000448B0 store. The functions 0x00042CC0-0x00042EE0
(a vertex/index batch buffer class whose global is at 0x001F90C0, used by
FileManager and Tag code) have no EH and no tie to this object; they are left
out and are most likely a separate object. The scalar deleting destructors
0x00043EA0, 0x00044580 and 0x00044720 are generated here because this object
defines the constructors and destructors that store their vtables.

Order. The file is written class by class and the compiler turns it inside
out: a function defined ahead of something it uses waits for the end of the
object. So the first fifteen functions of the object (0x000432E0-0x00043B80)
are the ones that use nothing defined behind them, and the rest follow in
source order: the constructors that call an inline member defined later
(GetModels, the list's Add) or are the first to need ~CDrawBase, the draw
functions (the first is defined ahead of GetFadeInView, the other two call
Appear), the list's removal (Erase), each scalar deleting destructor behind its
constructor, and the spawners behind the constructors they call. ~CSpawnedGraffitiSoul
waits one pass more, for the removal, and its scalar deleting destructor one
more again.
*/

#include "CPlayer.hpp"
#include "SaveData.hpp"
#include "../MUSASHI/MMatrix.hpp"
#include "CStageRegions.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"
#include "Language.hpp"
#include "TrtSoundXbox.hpp"
#include "../MUSASHI/CMGameGL.hpp"
extern GraffitiSoulList g_graffitiSoulList;
extern D3DRECT g_fullScreenRect;

extern UINT g_pickupColliderTag;
// Address: 0x001F90EC
// Viewport of CMysteryTapeCollectView: the full 640x480 screen. Not static:
// with internal linkage the compiler hoists the copy above the vtable store,
// which the original keeps first.
D3DRECT g_fullScreenRect = { 0, 0, 640, 480 };

// Address: 0x001F90FC
static ColliderSpherePart g_pickupColliderPart = { { 0.0f, 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0 };

// Address: 0x001F9120
// Template for the pickup colliders: one sphere of radius 3
ColliderSphere g_colliderSphereTemplatePickup = { &g_pickupColliderPart, 1, { 0.0f, 0.0f, 0.0f, 3.0f } };

// Address: 0x0018ADB0
// Status: matching
// Symbol: _$E1
// Address: 0x0018C9D0
// Status: matching
// Symbol: _$E2
// Address: 0x001F9138
GraffitiSoulList g_graffitiSoulList = { NULL, &g_graffitiSoulList.head, 0 };

// Address: 0x00231CD0
Progress * g_miscFile1Pointers[18] = { 0 };

// Address: 0x00231D18
Motion * g_miscFile4Pointers[9] = { 0 };

// Address: 0x00231D3C
// Running tag for pickup colliders, wraps after 0xFFFFFF
UINT g_pickupColliderTag = {0};

inline void Appear(CActBase * act, BOOL * seen, float * fade);

// Address: 0x00043C00
// Status: matching
PickupList::PickupList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, OffCnt * pickupList) :
	CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0xC);
	this->count = pickupList->count;
	this->allocatedPickups = new Pickup[this->count];

	for (UINT i = 0; i < this->count; i++) {
		// Position and type are copied as one MissionBinPickup; field-by-field
		// copies allocate the registers differently.
		*(MissionBinPickup *)&this->allocatedPickups[i] = ((MissionBinPickup *)pickupList->offset.p)[i];

		this->allocatedPickups[i].regionHandle = g_stageRegions.FindRegion(&this->allocatedPickups[i].position, -1);
		this->allocatedPickups[i].model0Frame = 0.0f;
		this->allocatedPickups[i].model1Frame = 0.0f;
		this->allocatedPickups[i].visible = TRUE;
		this->allocatedPickups[i].scale = 0.05f;
		this->allocatedPickups[i].drawn = FALSE;
		this->allocatedPickups[i].light = g_lightStack.LightValue(&this->allocatedPickups[i].position, -1);

		PushMatrix();
		this->allocatedPickups[i].query.collider = g_collisionManager.createColliderSphere(&g_colliderSphereTemplatePickup);
		SetTranslateTransformedCoord(&this->allocatedPickups[i].position.x);
		g_collisionManager.setupSphereCollider(this->allocatedPickups[i].query.collider, &g_colliderSphereTemplatePickup);

		switch (this->allocatedPickups[i].type) {
			case 0:
			case 1:
				this->allocatedPickups[i].query.mask1 = 0x4000;
				this->allocatedPickups[i].query.mask2 = 0x2000;
				this->allocatedPickups[i].query.collider->parts->type = 0xE;
				break;
			case 2:
			case 3:
				this->allocatedPickups[i].query.mask1 = 0x10000;
				this->allocatedPickups[i].query.mask2 = 0x8000;
				this->allocatedPickups[i].query.collider->parts->type = 0x10;
				break;
			case 4:
				this->allocatedPickups[i].query.mask1 = 0x100000;
				this->allocatedPickups[i].query.mask2 = 0x80000;
				this->allocatedPickups[i].query.collider->parts->type = 0x14;
				break;
			case 5:
				this->allocatedPickups[i].query.mask1 = 0x100000;
				this->allocatedPickups[i].query.mask2 = 0x80000;
				this->allocatedPickups[i].query.collider->parts->type = 0x14;
				break;
		}

		UINT tag = g_pickupColliderTag++ << 8;
		if (g_pickupColliderTag > 0xFFFFFF) {
			g_pickupColliderTag = 0;
		}
		this->allocatedPickups[i].query.collider->parts->subtype = this->allocatedPickups[i].type | tag;
		PopMatrix();
	}

	this->GetModels();
}

// The models and animations of the pickups, from the Misc file.
inline void PickupList::GetModels() {
	UINT j;
	for (j = 0; j < 18; j++) {
		g_miscFile1Pointers[j] = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, j);
	}
	for (j = 0; j < 9; j++) {
		g_miscFile4Pointers[j] = (Motion *)FileGet(eFILETYPE_MISC, 0, 4, j);
	}
}

// Address: 0x000432E0
// Status: matching
PickupList::~PickupList() {
	if (this->allocatedPickups != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			if (this->allocatedPickups[i].query.collider != NULL) {
				g_collisionManager.freeCollider(this->allocatedPickups[i].query.collider);
			}
		}
		delete[] this->allocatedPickups;
	}
}

// Address: 0x00043370
// Status: matching
// Registers the collider of every visible pickup that was drawn last frame.
void PickupList::Exec0Default() {
	for (UINT i = 0; i < this->count; i++) {
		if (this->allocatedPickups[i].visible && this->allocatedPickups[i].drawn) {
			g_collisionManager.addColliderSphereQuery(&this->allocatedPickups[i].query);
		}
	}
}

// Address: 0x000433C0
// Status: matching
// Animates visible pickups and hides those that were touched: cans come back
// after global 0x19F seconds (two minutes when it is 0), vs. items after two
// seconds, the others after two minutes. A hidden pickup counts down and
// reappears at scale 0.05, then grows back to 1. Cases 0 and 1 (and 2 and 3)
// are separate blocks, as in the original. The hide timer is a switch with
// case 5 first: the original tests type <= 1, then lays out case 5 before
// cases 0-1 and the default, which an if/else-if chain does not produce.
void PickupList::Exec1Default() {
	for (UINT i = 0; i < this->count; i++) {
		if (this->allocatedPickups[i].visible) {
			switch (this->allocatedPickups[i].type) {
				case 0:
					addModOrClamp(g_miscFile4Pointers[0], &this->allocatedPickups[i].model0Frame, 0.5f, FALSE);
					break;
				case 1:
					addModOrClamp(g_miscFile4Pointers[0], &this->allocatedPickups[i].model0Frame, 0.5f, FALSE);
					break;
				case 2:
					addModOrClamp(g_miscFile4Pointers[2], &this->allocatedPickups[i].model0Frame, 0.5f, FALSE);
					break;
				case 3:
					addModOrClamp(g_miscFile4Pointers[2], &this->allocatedPickups[i].model0Frame, 0.5f, FALSE);
					break;
				case 4:
					addModOrClamp(g_miscFile4Pointers[1], &this->allocatedPickups[i].model0Frame, 0.5f, FALSE);
					break;
				case 5:
					addModOrClamp(g_miscFile4Pointers[5], &this->allocatedPickups[i].model0Frame, 0.5f, FALSE);
					addModOrClamp(g_miscFile4Pointers[6], &this->allocatedPickups[i].model1Frame, 0.5f, FALSE);
					break;
			}

			if (this->allocatedPickups[i].drawn && this->allocatedPickups[i].query.results != NULL) {
				switch (this->allocatedPickups[i].type) {
					case 5:
						this->allocatedPickups[i].hideFrames = 120;
						this->allocatedPickups[i].visible = FALSE;
						break;
					case 0:
					case 1:
						this->allocatedPickups[i].hideFrames = g_lpActMan->GetGlobal((eGLOBAL)0x19F) * 60;
						if (this->allocatedPickups[i].hideFrames == 0) {
							this->allocatedPickups[i].hideFrames = 7200;
						}
						this->allocatedPickups[i].visible = FALSE;
						break;
					default:
						this->allocatedPickups[i].hideFrames = 7200;
						this->allocatedPickups[i].visible = FALSE;
						break;
				}
			}

			this->allocatedPickups[i].scale += 1.0f / 30.0f;
			if (this->allocatedPickups[i].scale > 1.0f) {
				this->allocatedPickups[i].scale = 1.0f;
			}
		} else if (this->allocatedPickups[i].hideFrames > 0) {
			this->allocatedPickups[i].hideFrames--;
		} else {
			this->allocatedPickups[i].visible = TRUE;
			this->allocatedPickups[i].scale = 0.05f;
		}
		this->allocatedPickups[i].drawn = FALSE;
	}
}

// Address: 0x00043EC0
// Status: matching
// Phase 0 draws the model of each visible pickup by type, phase 1 the
// second model of drawn vs. items (type 5).
// Case 5 tests the fade of model 0 but draws model 12, as in the original.
void PickupList::DrawListDefault(unsigned phase) {
	UINT i;

	switch (phase) {
		case 0:
			g_pMGameGLInterface->SetNormalizeNormals(TRUE);
			g_pMGameGLInterface->SetAlphaTestEnable(FALSE);
			for (i = 0; i < this->count; i++) {
				if (this->allocatedPickups[i].visible == FALSE ||
				    !g_stageRegions.IsRegionMarked(this->allocatedPickups[i].regionHandle)) {
					continue;
				}
				PushMatrix();
				SetTranslateTransformedCoord(&this->allocatedPickups[i].position.x);
				Scale(this->allocatedPickups[i].scale, this->allocatedPickups[i].scale, this->allocatedPickups[i].scale);
				switch (this->allocatedPickups[i].type) {
					case 0:
						if (GetFadeInView(&g_miscFile1Pointers[0]->alphaOverride)) {
							g_miscFile1Pointers[0]->stage1AlphaOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[0]->Draw(g_miscFile4Pointers[0], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case 1:
						if (GetFadeInView(&g_miscFile1Pointers[1]->alphaOverride)) {
							g_miscFile1Pointers[1]->stage1AlphaOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[1]->Draw(g_miscFile4Pointers[0], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case 2:
						if (GetFadeInView(&g_miscFile1Pointers[3]->alphaOverride)) {
							g_miscFile1Pointers[3]->stage1AlphaOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[3]->Draw(g_miscFile4Pointers[2], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case 3:
						if (GetFadeInView(&g_miscFile1Pointers[3]->alphaOverride)) {
							g_miscFile1Pointers[3]->stage1AlphaOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[3]->Draw(g_miscFile4Pointers[2], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case 4:
						if (GetFadeInView(&g_miscFile1Pointers[2]->alphaOverride)) {
							g_miscFile1Pointers[2]->stage1AlphaOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[2]->Draw(g_miscFile4Pointers[1], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case 5:
						if (GetFadeInView(&g_miscFile1Pointers[0]->alphaOverride)) {
							g_miscFile1Pointers[12]->stage1AlphaOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[12]->Draw(g_miscFile4Pointers[5], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
				}
				PopMatrix();
			}
			g_pMGameGLInterface->SetNormalizeNormals(FALSE);
			g_pMGameGLInterface->SetAlphaTestEnable(TRUE);
			break;

		case 1:
			g_pMGameGLInterface->SetNormalizeNormals(TRUE);
			for (i = 0; i < this->count; i++) {
				if (this->allocatedPickups[i].visible == FALSE ||
				    !g_stageRegions.IsRegionMarked(this->allocatedPickups[i].regionHandle)) {
					continue;
				}
				PushMatrix();
				SetTranslateTransformedCoord(&this->allocatedPickups[i].position.x);
				Scale(this->allocatedPickups[i].scale, this->allocatedPickups[i].scale, this->allocatedPickups[i].scale);
				if (this->allocatedPickups[i].type == 5 && this->allocatedPickups[i].drawn) {
					g_miscFile1Pointers[13]->stage1AlphaOffset = this->allocatedPickups[i].light;
					g_miscFile1Pointers[13]->Draw(g_miscFile4Pointers[6], this->allocatedPickups[i].model1Frame);
				}
				PopMatrix();
			}
			g_pMGameGLInterface->SetNormalizeNormals(FALSE);
			break;
	}
}

// Address: 0x000435B0
// Status: matching
// One body, called as a thiscall on PickupList, CCollectible and CSpawnedGraffitiSoul
// objects and not using this. The unit is compiled without /Gy, so the linker
// cannot have folded per-class copies: it is one member of the only common
// base, CActBase, defined in this object.
// Tests whether the current matrix origin (radius 5) is visible and within
// 500 units; writes a fade that falls from 1 at 450 to 0 at 500. The first
// test is written !(z > 500): the original branches on je after test ah,0x41,
// which z <= 500 does not produce (it gives jp).
int CActBase::GetFadeInView(float * out) {
	D3DVECTOR4 v = { 0.0f, 0.0f, 0.0f, 5.0f };

	TransformVertex(&v.x, NULL);
	if (!(v.z > 500.0f)) {
		if (g_pMGameGLInterface->SphereVisibility(&v)) {
			if (v.z < 450.0f) {
				*out = 1.0f;
				return TRUE;
			}
			*out = (500.0f - v.z) * 0.02f;
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x00044250
// Status: matching
// Appends the soul to the list at 0x001F9138 and tags its collider with the
// node id.
CSpawnedGraffitiSoul::CSpawnedGraffitiSoul(CActBase * parent, eACTID index, eACTFLAG bitfieldValue, GraffitiSoul * soul) :
	CActBase(parent, index, bitfieldValue) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x1004);
	this->soul = *soul;
	this->regionHandle = g_stageRegions.FindRegion(&soul->position_MAYBE, -1);
	this->animFrame = 0.0f;
	this->inView = FALSE;
	this->light = g_lightStack.LightValue(&soul->position_MAYBE, -1);

	this->nodeId = g_graffitiSoulList.Add(soul);
	this->soulId = soul->soulId_MAYBE;

	PushMatrix();
	this->query.collider = g_collisionManager.createColliderSphere(&g_colliderSphereTemplatePickup);
	SetTranslateTransformedCoord(&soul->position_MAYBE.x);
	g_collisionManager.setupSphereCollider(this->query.collider, &g_colliderSphereTemplatePickup);
	this->query.mask1 = 0x40000;
	this->query.mask2 = 0x20000;
	this->query.collider->parts->type    = 0x12;
	this->query.collider->parts->subtype = this->nodeId;
	PopMatrix();

	this->model = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 4);
	this->secondModel = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 5);
	this->animation = FileGet(eFILETYPE_MISC, 0, 4, 3);
}

// Address: 0x000448B0
// Status: matching
// Removes this soul's node from the list at 0x001F9138 and frees the collider.
CSpawnedGraffitiSoul::~CSpawnedGraffitiSoul() {
	g_graffitiSoulList.RemoveNode(this->nodeId);
	g_collisionManager.freeCollider(this->query.collider);
}

// Address: 0x00043660
// Status: matching
void CSpawnedGraffitiSoul::Exec0Default() {
	this->uncollected = g_SaveData.IsSoulSpawnedUncollected(this->soulId);
	if (this->uncollected && this->inView) {
		g_collisionManager.addColliderSphereQuery(&this->query);
		addModOrClamp((Motion *)this->animation, &this->animFrame, 0.5f, FALSE);
	}
}

// Address: 0x000436C0
// Status: matching
void CSpawnedGraffitiSoul::Exec1Default() {
	this->inView = FALSE;
}

// Address: 0x00044400
// Status: matching
// Phase 0 updates the fade, phase 12 stores the view depth, phase 13 draws both
// models.
void CSpawnedGraffitiSoul::DrawListDefault(unsigned phase) {
	if (this->uncollected == FALSE) {
		return;
	}
	if (phase == 0) {
		if (!g_stageRegions.IsRegionMarked(this->regionHandle)) {
			return;
		}
		PushMatrix();
		SetTranslateTransformedCoord(&this->soul.position_MAYBE.x);
		Appear(this, &this->inView, &this->fade);
		PopMatrix();
	} else if (this->inView != FALSE) {
		switch (phase) {
			case 13:
				PushMatrix();
				SetTranslateTransformedCoord(&this->soul.position_MAYBE.x);
				this->model->stage1AlphaOffset = this->light;
				this->model->alphaOverride = this->fade;
				this->model->Draw((Motion *)this->animation, this->animFrame);
				this->secondModel->stage1AlphaOffset = this->light;
				this->secondModel->alphaOverride = this->fade;
				this->secondModel->Draw((Motion *)this->animation, this->animFrame);
				PopMatrix();
				break;
			case 12: {
				D3DVECTOR v;
				TransformVertex(&v.x, &this->soul.position_MAYBE.x);
				this->m_fZ = v.z;
				break;
			}
		}
	}
}

// Address: 0x000436D0
// Status: matching
// Returns the node with the given id, or NULL. A __thiscall member:
// the caller CPlayer::TakePickups passes &g_graffitiSoulList in ecx.
GraffitiSoulNode * GraffitiSoulList::FindNode(UINT id) {
	GraffitiSoulNode * node;

	for (node = this->head; node != NULL; node = node->next) {
		if (node->id == id) {
			return node;
		}
	}
	return NULL;
}

// Appends a node for a soul and returns its id.
inline UINT GraffitiSoulList::Add(GraffitiSoul * soul) {
	GraffitiSoulNode * node = new GraffitiSoulNode;
	node->id       = this->counter;
	node->soul     = *soul;
	node->next     = NULL;
	*this->tail = node;
	node->prevLink = this->tail;
	this->tail = &node->next;
	this->counter++;
	return node->id;
}

// Address: 0x00044520
// Status: matching
// Unlinks and frees the node with the given id.
void GraffitiSoulList::RemoveNode(UINT id) {
	GraffitiSoulNode * node;

	for (node = this->head; node != NULL; node = node->next) {
		if (node->id == id) {
			this->Erase(node);
			return;
		}
	}
}

// Unlinks a node and frees it.
inline void GraffitiSoulList::Erase(GraffitiSoulNode * node) {
	*node->prevLink = node->next;
	if (node->next != NULL) {
		node->next->prevLink = node->prevLink;
	} else {
		this->tail = node->prevLink;
	}
	delete node;
}

// Address: 0x00043700
// Status: matching
// Language::Get: mov eax, [ecx]; ret. A trivial getter with
// 112 callers across the game; identical-code folding kept this object's copy,
// so any first-dword getter compiled here produces it. Which getter of this
// object survived the fold is not known.
eLANGUAGE Language::Get() {
	return this->id;
}

// Address: 0x00043710
// Status: matching
CCollectible::CCollectible(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, MysteryTapePlacement * param) :
	CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x1004);
	this->position = param->position;
	this->flagIndex = param->flagIndex;
	this->regionHandle = g_stageRegions.FindRegion(&this->position, -1);
	this->light = g_lightStack.LightValue(&this->position, -1);
	this->model = (Progress *)FileGet(eFILETYPE_MISC, 0, 1, 0x11);
	this->animation = FileGet(eFILETYPE_MISC, 0, 4, 8);
	this->animFrame = 0.0f;

	PushMatrix();
	this->query.collider = g_collisionManager.createColliderSphere(&g_colliderSphereTemplatePickup);
	SetTranslateTransformedCoord(&this->position.x);
	g_collisionManager.setupSphereCollider(this->query.collider, &g_colliderSphereTemplatePickup);
	PopMatrix();
	this->query.mask1 = 0x1000000;
	this->query.mask2 = 0x800000;
	this->query.collider->parts->type    = 0x18;
	this->query.collider->parts->subtype = this->flagIndex;

	this->notCollected = !g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, this->flagIndex);
	this->inView = FALSE;
}

// Address: 0x00043860
// Status: matching
CCollectible::~CCollectible() {
	g_collisionManager.freeCollider(this->query.collider);
}

// Address: 0x000438C0
// Status: matching
// Drops out once the flag is set; registers the collider while drawn.
void CCollectible::Exec0Default() {
	if (this->notCollected) {
		if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_SPECIAL, this->flagIndex)) {
			this->notCollected = FALSE;
		}
		if (this->notCollected && this->inView) {
			g_collisionManager.addColliderSphereQuery(&this->query);
		}
	}
}

// Address: 0x00043910
// Status: matching
// Animates the model, or deletes the object once its flag is set.
void CCollectible::Exec1Default() {
	if (this->notCollected) {
		this->inView = FALSE;
		addModOrClamp((Motion *)this->animation, &this->animFrame, 0.5f, FALSE);
		return;
	}
	this->SetDelete(this);
	this->SetDeleteChild(this->m_lpChild);
}

// Address: 0x000445A0
// Status: matching
// Same shape as CSpawnedGraffitiSoul::DrawListDefault with one model.
void CCollectible::DrawListDefault(unsigned phase) {
	if (this->notCollected == FALSE) {
		return;
	}
	if (phase == 0) {
		if (!g_stageRegions.IsRegionMarked(this->regionHandle)) {
			return;
		}
		PushMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		Appear(this, &this->inView, &this->fade);
		PopMatrix();
	} else if (this->inView != FALSE) {
		switch (phase) {
			case 13:
				PushMatrix();
				SetTranslateTransformedCoord(&this->position.x);
				this->model->stage1AlphaOffset = this->light;
				this->model->Draw((Motion *)this->animation, this->animFrame);
				PopMatrix();
				break;
			case 12: {
				D3DVECTOR v;
				TransformVertex(&v.x, &this->position.x);
				this->m_fZ = v.z;
				break;
			}
		}
	}
}

// Asks once whether the object is near enough to be drawn.
inline void Appear(CActBase * act, BOOL * seen, float * fade) {
	if (*seen == FALSE) {
		*seen = act->GetFadeInView(fade);
	}
}

// Address: 0x00044660
// Status: matching
CMysteryTapeCollectView::CMysteryTapeCollectView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD dwTapeID) :
	CDrawBase(lpParent, ActID, Flags) {
	this->m_Viewport    = g_fullScreenRect;
	this->m_lpvMiscFile = FileGet(eFILETYPE_MISC, 0, 5, 1);
	this->animFrame      = 0;
	this->soundPlayed      = 0;
	this->m_dwTapeID    = dwTapeID;
	g_lpActMan->setFreezeCamNextFrame(TRUE);
}

// Address: 0x00043950
// Status: matching
// Calls ~CActBase (0x11000) directly: CDrawBase's destructor is implicit and
// inlined here (its out-of-line copy at 0x121D0 serves the unwind block).
// Marks the tape and its five sub-flags (0x20 + 5 * tape + i) collected.
CMysteryTapeCollectView::~CMysteryTapeCollectView() {
	g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_SPECIAL, this->m_dwTapeID, 1);
	for (UINT i = 0; i < 5; i++) {
		g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_SPECIAL, this->m_dwTapeID * 5 + 0x20 + i, 1);
	}
	g_lpActMan->setFreezeCamNextFrame(FALSE);
}

// Address: 0x000439F0
// Status: matching
// Plays the collect sound once, then places the view's camera from the
// misc-file animation relative to the first player, deleting the view when
// the animation ends. Also slot 10 of CGraffitiSoulCollectView's vtable
// (identical-code fold). Without a misc file the default block is used,
// copied whole although only its first eight values are set (as in the
// original).
void CMysteryTapeCollectView::Exec0FreezeCam() {
	if (this->soundPlayed == FALSE) {
		playSound(eSFXFILE_P_CMN, 0x17, NULL);
		this->soundPlayed = TRUE;
	}
	this->copySomeVectors();

	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_SOMEPLAYERSTATE_MIN);
	if (state == NULL) {
		return;
	}
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(state->childActID);
	if (player == NULL) {
		return;
	}

	CameraBlock in;
	CameraBlock out;

	PushIdentityMatrix();
	SetTranslateTransformedCoord(&player->position.x);
	RotateX(player->someAngleYZ);
	RotateZ(player->someAngleXY);
	RotateY(player->someAngleXZ + 0x8000);

	void * file = this->m_lpvMiscFile;
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.direction.x = 0.0f;
	in.direction.y = 0.0f;
	in.direction.z = 1.0f;
	in.roll    = 0x3555;
	in.fov    = 0;
	if (file != NULL) {
		SampleCameraAnim(&in, (CameraAnim *)file, this->animFrame, &out);
		if (AdvanceFrame((CameraAnim *)file, &this->animFrame, 1.0f, 1)) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else {
		out = in;
	}
	PopMatrix();

	this->unknown0x44[0] = out.position.x;
	this->unknown0x44[1] = out.position.y;
	this->unknown0x44[2] = out.position.z;
	this->unknown0x5C[0] = out.direction.x;
	this->unknown0x5C[1] = out.direction.y;
	this->unknown0x5C[2] = out.direction.z;
	this->unknown0x74    = out.fov;
	this->unknown0x7C    = out.roll;
}

// Slot 12 of the vtable: CopSpawnView's method, folded into it at 0x0001E1A0.
void CMysteryTapeCollectView::DrawListFreezeCam(unsigned phase) {
	switch (phase) {
	case 0x14:
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->unknown0x74, 1.0f, 5000.0f);
		g_lpActMan->DrawChildren();
		break;
	case 0x13:
		if (g_texIndex != -1) {
			g_texIndex = -1;
			g_pMGameGLInterface->setRenderTargetFromArray(-1);
		}
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->unknown0x74, 1.0f, 5000.0f);
		LookAt(this->unknown0x44, this->unknown0x5C, this->unknown0x7C);
		g_stageRegions.UpdateVisibleRegions((D3DVECTOR *)this->unknown0x44);
		g_lightStack.LoadLightSettings((D3DVECTOR *)this->unknown0x44);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
		break;
	}
}

// Address: 0x00043B80
// Status: matching
// Spawns an CCollectible on the next free action ID in the range
// 0x15B4..0x19B4, as spawnPickupList does. Returns the ID. The parameters follow the constructor call.
int SpawnMysteryTape(CActBase * parent, MysteryTapePlacement * param) {
	int ActID = g_lpActMan->GetFreeActionID((eACTID)0x15B4, (eACTID)0x19B4);
	if (ActID >= 0) {
		new CCollectible(parent, (eACTID)ActID, eACTFLAG_NONE, param);
	}
	return ActID;
}

// Address: 0x00043EA0
// Status: matching
// PickupList::`scalar_deleting_destructor', compiler-generated here because this
// object constructs PickupList and so emits its vtable; the destructor body is
// at 0x000432E0, in the code before this object's first function.

// Address: 0x00044580
// Status: matching
// CCollectible::`scalar_deleting_destructor', generated with the vtable of
// the constructor 0x00043710; the destructor body is at 0x00043860.

// Address: 0x00044720
// Status: matching
// CMysteryTapeCollectView::`scalar_deleting_destructor', generated here with
// the vtable of the constructor above; the destructor body is at 0x00043950.

// Address: 0x00044740
// Status: matching
// Spawns a PickupList on the next free action ID in the range 0x15B4..0x19B4.
// Returns the ID, or eACTID_NOTINDEXED if none is free.
eACTID spawnPickupList(CActBase * parent, OffCnt * pickupList) {
	eACTID ActID = (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x15B4, (eACTID)0x19B4);
	if ((int)ActID >= 0) {
		new PickupList(parent, ActID, eACTFLAG_NONE, pickupList);
	}
	return ActID;
}

// Address: 0x000447C0
// Status: matching
// Spawns an CSpawnedGraffitiSoul for a graffiti soul on the next free action ID in
// the range 0x15B4..0x19B4, as spawnPickupList does. The first
// parameter is the mission, taken as its base CActBase because CMission is not
// declared yet.
int SpawnSoul(CActBase * mssn, GraffitiSoul * soul) {
	int ActID = g_lpActMan->GetFreeActionID((eACTID)0x15B4, (eACTID)0x19B4);
	if (ActID >= 0) {
		new CSpawnedGraffitiSoul(mssn, (eACTID)ActID, eACTFLAG_NONE, soul);
	}
	return ActID;
}

// Address: 0x00044840
// Status: matching
// Creates a CMysteryTapeCollectView as a child of the mission action.
void createMysteryTapeCollectView(DWORD dwTapeID) {
	CActBase * lpParent = g_lpActMan->GetAction(eACTID_MISSION);
	if (lpParent != NULL) {
		new CMysteryTapeCollectView(lpParent, eACTID_NOTINDEXED, eACTFLAG_CAMERA, dwTapeID);
	}
}

// Address: 0x00044920
// Status: matching
// CSpawnedGraffitiSoul::`scalar_deleting_destructor', generated with the vtable of
// the constructor 0x00044250; the destructor body is at 0x000448B0.
