/* Pickups, graffiti souls and mystery tapes, the functions that spawn them, and the host's access to the player */

#include "CPlayer.hpp"
#include "../Core/DrawDistance.hpp"
#include "../Core/TickRate.hpp"
#include "../Files/SaveData.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Files/Language.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
extern "C" int HostPlayerState(float * f, int * i) {
	if (!g_lpActMan) return 0;
	CPlayer * p = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (!p) return 0;
	f[0] = p->position.x; f[1] = p->position.y; f[2] = p->position.z;
	f[3] = p->speedForwards; f[4] = p->verticalSpeed;
	i[0] = p->angles[0]; i[1] = p->angles[1]; i[2] = p->angles[2]; i[3] = (int)p->movementState; i[4] = (int)g_dwRandom;
	return 1;
}
// Hash of the game state, to compare the machines of a network session (host/device.cpp StateHash). parts: random
// numbers, globals, players, action count.
#include "../Core/FRNG.hpp"
static unsigned HashWords(unsigned hash, const void * data, unsigned bytes) {
	const unsigned char * p = (const unsigned char *)data;
	for (unsigned i = 0; i < bytes; i++) hash = (hash ^ p[i]) * 16777619u;
	return hash;
}
extern "C" unsigned HostStateHash(unsigned * parts) {
	parts[0] = parts[1] = parts[2] = parts[3] = 0;
	if (!g_lpActMan) return 0;
	unsigned random[2] = { g_dwRandom, g_fRng.state };
	parts[0] = HashWords(2166136261u, random, sizeof random);
	parts[1] = 2166136261u;
	for (int g = 0; g < GLOBAL_CNT; g++) {
		if (g >= eGLOBAL_PLAYERSTART_BASE && g < eGLOBAL_PLAYERSTART_BASE + 4) continue;   // addresses
		DWORD value = g_lpActMan->GetGlobal((eGLOBAL)g);
		parts[1] = HashWords(parts[1], &value, sizeof value);
	}
	parts[2] = 2166136261u;
	for (int id = eACTID_PLAYER_MIN; id <= eACTID_PLAYER_MAX; id++) {
		CPlayer * p = (CPlayer *)g_lpActMan->GetAction((eACTID)id);
		if (!p) continue;
		float f[5] = { p->position.x, p->position.y, p->position.z, p->speedForwards, p->verticalSpeed };
		int i[6] = { id, p->angles[0], p->angles[1], p->angles[2], (int)p->movementState, (int)p->cans };
		parts[2] = HashWords(HashWords(parts[2], f, sizeof f), i, sizeof i);
	}
	parts[3] = g_lpActMan->m_dwActCount;
	return HashWords(2166136261u, parts, 4 * sizeof *parts);
}
// JSRF_CANS=n (host/device.cpp), for tests: the first player starts with at least n cans. Returns 0 while there is no
// player.
extern "C" int HostPlayerCans(int n) {
	CPlayer * p = g_lpActMan ? (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN) : NULL;
	if (!p) return 0;
	if (p->cans < n) p->cans = n;
	return 1;
}
// JSRF_AT=x,y,z,angle (host/device.cpp), for tests: puts the first player there, facing angleY. Returns 0 while there
// is no player.
#include "../Event/PlayerCamera.hpp"
extern "C" void HostPlayerSettle(void * player, const float * at);
extern "C" int HostPlayerPlace(const float * at, int angleY) {
	CPlayer * p = g_lpActMan ? (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN) : NULL;
	if (!p) return 0;
	// two ticks later NetSettle puts the player on the floor below, or on the nearest rail (NetGhost.cpp)
	p->angles[1] = angleY;
	HostPlayerSettle(p, at);
	return 1;
}
extern GraffitiSoulList g_graffitiSoulList;
extern D3DRECT g_fullScreenRect;

// Address: 0x001F90EC
// Viewport of CMysteryTapeCollectView, the full screen
D3DRECT g_fullScreenRect = { 0, 0, 640, 480 };

// Address: 0x001F90FC
static ColliderSpherePart g_pickupColliderPart = { { { 0.0f, 0.0f, 0.0f }, 3.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_PLAYER, 0 };

// Address: 0x001F9120
// Template for the pickup colliders: one sphere of radius 3
ColliderSphere g_colliderSphereTemplatePickup = { &g_pickupColliderPart, 1, { { 0.0f, 0.0f, 0.0f }, 3.0f } };

// Address: 0x0018ADB0
// Address: 0x0018C9D0
// Address: 0x001F9138
GraffitiSoulList g_graffitiSoulList = { NULL, &g_graffitiSoulList.head, 0 };

// Address: 0x00231CD0
CModel * g_miscFile1Pointers[18] = { 0 };

// Address: 0x00231D18
Motion * g_miscFile4Pointers[9] = { 0 };

// Address: 0x00231D3C
// Running tag for pickup colliders, wraps after 0xFFFFFF
UINT g_pickupColliderTag = 0;

inline void Appear(CActBase * act, BOOL * seen, float * fade);

// Address: 0x00043C00
CPickupList::CPickupList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, MissionBinPickupList * pickupList) :
	CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_OPAQUE1 | eACTFLAG_BLENDED1);
	this->count = pickupList->count;
	this->allocatedPickups = new Pickup[this->count];

	for (UINT i = 0; i < this->count; i++) {
		// copied field by field the loop compiles differently
		memcpy(&this->allocatedPickups[i], &pickupList->pickups[i], sizeof(MissionBinPickup));

		this->allocatedPickups[i].regionHandle = g_stageRegions.FindRegion(&this->allocatedPickups[i].position, -1);
		this->allocatedPickups[i].model0Frame = 0.0f;
		this->allocatedPickups[i].model1Frame = 0.0f;
		this->allocatedPickups[i].visible = TRUE;
		this->allocatedPickups[i].scale = 0.05f;
		this->allocatedPickups[i].drawn = FALSE;
		this->allocatedPickups[i].light = g_lightStack.LightValue(&this->allocatedPickups[i].position, -1);

		PushMatrix();
		this->allocatedPickups[i].query.collider = g_collisionManager.createColliderSphere(&g_colliderSphereTemplatePickup);
		TranslateCoord(&this->allocatedPickups[i].position);
		g_collisionManager.TransformSphereCollider(this->allocatedPickups[i].query.collider, &g_colliderSphereTemplatePickup);

		switch (this->allocatedPickups[i].type) {
			case ePICKUP_YELLOWCAN:
			case ePICKUP_BLUECAN:
				this->allocatedPickups[i].query.mask1 = 1 << eCOLLIDERTYPE_CAN;
				this->allocatedPickups[i].query.mask2 = 1 << eCOLLIDERTYPE_TAKESCANS;
				this->allocatedPickups[i].query.collider->parts->type = eCOLLIDERTYPE_CAN;
				break;
			case ePICKUP_REDCAN:
			case ePICKUP_REDCAN2:
				this->allocatedPickups[i].query.mask1 = 1 << eCOLLIDERTYPE_STAMINACAN;
				this->allocatedPickups[i].query.mask2 = 1 << eCOLLIDERTYPE_TAKESSTAMINACANS;
				this->allocatedPickups[i].query.collider->parts->type = eCOLLIDERTYPE_STAMINACAN;
				break;
			case ePICKUP_UNUSED:
				this->allocatedPickups[i].query.mask1 = 1 << eCOLLIDERTYPE_VSITEM;
				this->allocatedPickups[i].query.mask2 = 1 << eCOLLIDERTYPE_TAKESVSITEMS;
				this->allocatedPickups[i].query.collider->parts->type = eCOLLIDERTYPE_VSITEM;
				break;
			case ePICKUP_VSITEM:
				this->allocatedPickups[i].query.mask1 = 1 << eCOLLIDERTYPE_VSITEM;
				this->allocatedPickups[i].query.mask2 = 1 << eCOLLIDERTYPE_TAKESVSITEMS;
				this->allocatedPickups[i].query.collider->parts->type = eCOLLIDERTYPE_VSITEM;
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

inline void CPickupList::GetModels() {
	UINT j;
	for (j = 0; j < 18; j++) {
		g_miscFile1Pointers[j] = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, j);
	}
	for (j = 0; j < 9; j++) {
		g_miscFile4Pointers[j] = (Motion *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MOTION, j);
	}
}

// Address: 0x000432E0
CPickupList::~CPickupList() {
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
// Registers the collider of every visible pickup that was drawn last frame.
void CPickupList::Exec0Default() {
	TICK_EVERY(this);
	// colliders are per 60 Hz frame, since the player looks for pickups once a frame
	if (!g_frame) {
		return;
	}
	for (UINT i = 0; i < this->count; i++) {
		if (this->allocatedPickups[i].visible && this->allocatedPickups[i].drawn) {
			g_collisionManager.addColliderSphereQuery(&this->allocatedPickups[i].query);
		}
	}
}

// Address: 0x000433C0
// Animates visible pickups and hides the touched ones. Cans come back after global 0x19F seconds (two minutes if it
// is 0), vs. items after two seconds, others after two minutes. They reappear at scale 0.05 and grow back to 1.
void NetItemTaken(CPickupList * list, UINT item);
// How long a taken can is gone, in frames. Global 0x19F has seconds, or frames if its top bit is set (NetDoors.cpp).
UINT CanHideFrames() {
	UINT back = g_lpActMan->GetGlobal((eGLOBAL)0x19F);
	return back & 0x80000000 ? back & 0x7FFFFFFF : back != 0 ? back * 60 : 7200;
}
void CPickupList::Exec1Default() {
	for (UINT i = 0; i < this->count; i++) {
		if (this->allocatedPickups[i].visible) {
			switch (this->allocatedPickups[i].type) {
				case ePICKUP_YELLOWCAN:
					AdvanceMotionFrame(g_miscFile4Pointers[0], &this->allocatedPickups[i].model0Frame, 0.5f * g_step, FALSE);
					break;
				case ePICKUP_BLUECAN:
					AdvanceMotionFrame(g_miscFile4Pointers[0], &this->allocatedPickups[i].model0Frame, 0.5f * g_step, FALSE);
					break;
				case ePICKUP_REDCAN:
					AdvanceMotionFrame(g_miscFile4Pointers[2], &this->allocatedPickups[i].model0Frame, 0.5f * g_step, FALSE);
					break;
				case ePICKUP_REDCAN2:
					AdvanceMotionFrame(g_miscFile4Pointers[2], &this->allocatedPickups[i].model0Frame, 0.5f * g_step, FALSE);
					break;
				case ePICKUP_UNUSED:
					AdvanceMotionFrame(g_miscFile4Pointers[1], &this->allocatedPickups[i].model0Frame, 0.5f * g_step, FALSE);
					break;
				case ePICKUP_VSITEM:
					AdvanceMotionFrame(g_miscFile4Pointers[5], &this->allocatedPickups[i].model0Frame, 0.5f * g_step, FALSE);
					AdvanceMotionFrame(g_miscFile4Pointers[6], &this->allocatedPickups[i].model1Frame, 0.5f * g_step, FALSE);
					break;
			}

			if (g_frame && this->allocatedPickups[i].drawn && this->allocatedPickups[i].query.results != NULL) {
				NetItemTaken(this, i);   // the others in an online race lose it too (Mission/NetItems.cpp)
				switch (this->allocatedPickups[i].type) {
					case ePICKUP_VSITEM:
						this->allocatedPickups[i].hideFrames = 120;
						this->allocatedPickups[i].visible = FALSE;
						break;
					case ePICKUP_YELLOWCAN:
					case ePICKUP_BLUECAN:
						this->allocatedPickups[i].hideFrames = CanHideFrames();
						this->allocatedPickups[i].visible = FALSE;
						break;
					default:
						this->allocatedPickups[i].hideFrames = 7200;
						this->allocatedPickups[i].visible = FALSE;
						break;
				}
			}

			this->allocatedPickups[i].scale += (1.0f / 30.0f) * g_step;
			if (this->allocatedPickups[i].scale > 1.0f) {
				this->allocatedPickups[i].scale = 1.0f;
			}
		} else if (!g_frame) {
		} else if (this->allocatedPickups[i].hideFrames > 0) {
			this->allocatedPickups[i].hideFrames--;
		} else {
			this->allocatedPickups[i].visible = TRUE;
			this->allocatedPickups[i].scale = 0.05f;
		}
		// drawn on any tick of a 60 Hz frame counts for the next frame
		if (g_frame) {
			this->allocatedPickups[i].drawn = FALSE;
		}
	}
}

// Address: 0x00043EC0
// Phase 0 draws the model of each visible pickup, phase 1 the second model of drawn vs. items (type 5). Type 5 tests
// the fade of model 0 but draws model 12, as in the original.
void CPickupList::DrawListDefault(unsigned phase) {
	UINT i;

	switch (phase) {
		case eDRAWPHASE_OPAQUE1:
			g_pMGameGLInterface->SetNormalizeNormals(TRUE);
			g_pMGameGLInterface->SetAlphaTestEnable(FALSE);
			for (i = 0; i < this->count; i++) {
				if (this->allocatedPickups[i].visible == FALSE ||
				    !g_stageRegions.IsVisible(this->allocatedPickups[i].regionHandle)) {
					continue;
				}
				PushMatrix();
				TranslateCoord(&this->allocatedPickups[i].position);
				Scale(this->allocatedPickups[i].scale, this->allocatedPickups[i].scale, this->allocatedPickups[i].scale);
				switch (this->allocatedPickups[i].type) {
					case ePICKUP_YELLOWCAN:
						if (GetFadeInView(&g_miscFile1Pointers[0]->alphaOverride)) {
							g_miscFile1Pointers[0]->stage1VOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[0]->Draw(g_miscFile4Pointers[0], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case ePICKUP_BLUECAN:
						if (GetFadeInView(&g_miscFile1Pointers[1]->alphaOverride)) {
							g_miscFile1Pointers[1]->stage1VOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[1]->Draw(g_miscFile4Pointers[0], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case ePICKUP_REDCAN:
						if (GetFadeInView(&g_miscFile1Pointers[3]->alphaOverride)) {
							g_miscFile1Pointers[3]->stage1VOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[3]->Draw(g_miscFile4Pointers[2], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case ePICKUP_REDCAN2:
						if (GetFadeInView(&g_miscFile1Pointers[3]->alphaOverride)) {
							g_miscFile1Pointers[3]->stage1VOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[3]->Draw(g_miscFile4Pointers[2], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case ePICKUP_UNUSED:
						if (GetFadeInView(&g_miscFile1Pointers[2]->alphaOverride)) {
							g_miscFile1Pointers[2]->stage1VOffset = this->allocatedPickups[i].light;
							g_miscFile1Pointers[2]->Draw(g_miscFile4Pointers[1], this->allocatedPickups[i].model0Frame);
							this->allocatedPickups[i].drawn = TRUE;
						}
						break;
					case ePICKUP_VSITEM:
						// a defect: the fade goes to model 0, but model 12 is drawn
						if (GetFadeInView(&g_miscFile1Pointers[0]->alphaOverride)) {
							g_miscFile1Pointers[12]->stage1VOffset = this->allocatedPickups[i].light;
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

		case eDRAWPHASE_BLENDED1:
			g_pMGameGLInterface->SetNormalizeNormals(TRUE);
			for (i = 0; i < this->count; i++) {
				if (this->allocatedPickups[i].visible == FALSE ||
				    !g_stageRegions.IsVisible(this->allocatedPickups[i].regionHandle)) {
					continue;
				}
				PushMatrix();
				TranslateCoord(&this->allocatedPickups[i].position);
				Scale(this->allocatedPickups[i].scale, this->allocatedPickups[i].scale, this->allocatedPickups[i].scale);
				if (this->allocatedPickups[i].type == ePICKUP_VSITEM && this->allocatedPickups[i].drawn) {
					g_miscFile1Pointers[13]->stage1VOffset = this->allocatedPickups[i].light;
					g_miscFile1Pointers[13]->Draw(g_miscFile4Pointers[6], this->allocatedPickups[i].model1Frame);
				}
				PopMatrix();
			}
			g_pMGameGLInterface->SetNormalizeNormals(FALSE);
			break;
	}
}

// Address: 0x000435B0
// Whether the current matrix origin (radius 5) is visible and within 500 units. out gets a fade from 1 at 450 to 0 at
// 500. Both distances scale with DrawScale.
int CActBase::GetFadeInView(float * out) {
	Sphere sphere = { { 0.0f, 0.0f, 0.0f }, 5.0f };

	TransformVertex(&sphere.centre, NULL);
	if (!(sphere.centre.z > 500.0f * DrawScale())) {
		if (g_pMGameGLInterface->SphereVisibility(&sphere)) {
			if (sphere.centre.z < 450.0f * DrawScale()) {
				*out = 1.0f;
				return TRUE;
			}
			*out = (500.0f * DrawScale() - sphere.centre.z) * (0.02f / DrawScale());
			return TRUE;
		}
		*out = (500.0f - sphere.centre.z) * 0.02f;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00044250
CSpawnedGraffitiSoul::CSpawnedGraffitiSoul(CActBase * parent, eACTID index, eACTFLAG bitfieldValue, GraffitiSoul * soul) :
	CActBase(parent, index, bitfieldValue) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_OPAQUE1 | eACTFLAG_SORTED3);
	this->soul = *soul;
	this->regionHandle = g_stageRegions.FindRegion(&soul->position, -1);
	this->animFrame = 0.0f;
	this->inView = FALSE;
	this->light = g_lightStack.LightValue(&soul->position, -1);

	this->nodeId = g_graffitiSoulList.Add(soul);
	this->soulId = soul->soulId;

	PushMatrix();
	this->query.collider = g_collisionManager.createColliderSphere(&g_colliderSphereTemplatePickup);
	TranslateCoord(&soul->position);
	g_collisionManager.TransformSphereCollider(this->query.collider, &g_colliderSphereTemplatePickup);
	this->query.mask1 = 1 << eCOLLIDERTYPE_GRAFFITISOUL;
	this->query.mask2 = 1 << eCOLLIDERTYPE_TAKESSOULS;
	this->query.collider->parts->type    = eCOLLIDERTYPE_GRAFFITISOUL;
	this->query.collider->parts->subtype = this->nodeId;
	PopMatrix();

	this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 4);
	this->secondModel = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 5);
	this->animation = FileGet(eFILETYPE_MISC, 0, eMISCDATA_MOTION, 3);
}

// Address: 0x000448B0
CSpawnedGraffitiSoul::~CSpawnedGraffitiSoul() {
	g_graffitiSoulList.RemoveObject(this->nodeId);
	g_collisionManager.freeCollider(this->query.collider);
}

// Address: 0x00043660
void CSpawnedGraffitiSoul::Exec0Default() {
	TICK_EVERY(this);
	if (g_frame) {
		this->uncollected = g_SaveData.IsSoulSpawnedUncollected(this->soulId);
	}
	if (this->uncollected && this->inView) {
		if (g_frame) {
			g_collisionManager.addColliderSphereQuery(&this->query);
		}
		AdvanceMotionFrame((Motion *)this->animation, &this->animFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000436C0
void CSpawnedGraffitiSoul::Exec1Default() {
	// in view on any tick of a 60 Hz frame counts for the next frame
	if (g_frame) {
		this->inView = FALSE;
	}
}

// Address: 0x00044400
// Phase 0 updates the fade, phase 12 stores the view depth, phase 13 draws both
// models.
void CSpawnedGraffitiSoul::DrawListDefault(unsigned phase) {
	if (this->uncollected == FALSE) {
		return;
	}
	if (phase == eDRAWPHASE_OPAQUE1) {
		if (!g_stageRegions.IsVisible(this->regionHandle)) {
			return;
		}
		PushMatrix();
		TranslateCoord(&this->soul.position);
		Appear(this, &this->inView, &this->fade);
		PopMatrix();
	} else if (this->inView != FALSE) {
		switch (phase) {
			case eDRAWPHASE_SORTED3:
				PushMatrix();
				TranslateCoord(&this->soul.position);
				this->model->stage1VOffset = this->light;
				this->model->alphaOverride = this->fade;
				this->model->Draw((Motion *)this->animation, this->animFrame);
				this->secondModel->stage1VOffset = this->light;
				this->secondModel->alphaOverride = this->fade;
				this->secondModel->Draw((Motion *)this->animation, this->animFrame);
				PopMatrix();
				break;
			case eDRAWPHASE_DEPTH3: {
				D3DVECTOR v;
				TransformVertex(&v, &this->soul.position);
				this->m_fZ = v.z;
				break;
			}
		}
	}
}

// Address: 0x000436D0
// NULL if no node has the id
GraffitiSoulNode * GraffitiSoulList::FindNode(UINT id) {
	GraffitiSoulNode * node;

	for (node = this->head; node != NULL; node = node->next) {
		if (node->id == id) {
			return node;
		}
	}
	return NULL;
}

// Returns the id of the new node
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
void GraffitiSoulList::RemoveObject(UINT id) {
	GraffitiSoulNode * node;

	for (node = this->head; node != NULL; node = node->next) {
		if (node->id == id) {
			this->Erase(node);
			return;
		}
	}
}

inline void GraffitiSoulList::Erase(GraffitiSoulNode * node) {
	*node->prevLink = node->next;
	if (node->next != NULL) {
		node->next->prevLink = node->prevLink;
	} else {
		this->tail = node->prevLink;
	}
	delete node;
}

// Address: 0x00043710
CMysteryTape::CMysteryTape(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, MysteryTapePlacement * param) :
	CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_OPAQUE1 | eACTFLAG_SORTED3);
	this->position = param->position;
	this->flagIndex = param->flagIndex;
	this->regionHandle = g_stageRegions.FindRegion(&this->position, -1);
	this->light = g_lightStack.LightValue(&this->position, -1);
	this->model = (CModel *)FileGet(eFILETYPE_MISC, 0, eMISCDATA_MODEL, 0x11);
	this->animation = FileGet(eFILETYPE_MISC, 0, eMISCDATA_MOTION, 8);
	this->animFrame = 0.0f;

	PushMatrix();
	this->query.collider = g_collisionManager.createColliderSphere(&g_colliderSphereTemplatePickup);
	TranslateCoord(&this->position);
	g_collisionManager.TransformSphereCollider(this->query.collider, &g_colliderSphereTemplatePickup);
	PopMatrix();
	this->query.mask1 = 1 << eCOLLIDERTYPE_MYSTERYTAPE;
	this->query.mask2 = 1 << eCOLLIDERTYPE_TAKESTAPES;
	this->query.collider->parts->type    = eCOLLIDERTYPE_MYSTERYTAPE;
	this->query.collider->parts->subtype = this->flagIndex;

	this->notCollected = !g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, this->flagIndex);
	this->inView = FALSE;
}

// Address: 0x00043860
CMysteryTape::~CMysteryTape() {
	g_collisionManager.freeCollider(this->query.collider);
}

// Address: 0x000438C0
void CMysteryTape::Exec0Default() {
	TICK_EVERY(this);
	if (!g_frame) {
		return;
	}
	if (this->notCollected) {
		if (g_SaveData.CheckFlagConditionUnpacked(eFLAGLIST_RIDDLETAPE, this->flagIndex)) {
			this->notCollected = FALSE;
		}
		if (this->notCollected && this->inView) {
			g_collisionManager.addColliderSphereQuery(&this->query);
		}
	}
}

// Address: 0x00043910
// Animates the model, or deletes the object once its flag is set.
void CMysteryTape::Exec1Default() {
	if (this->notCollected) {
		if (g_frame) {
			this->inView = FALSE;
		}
		AdvanceMotionFrame((Motion *)this->animation, &this->animFrame, 0.5f * g_step, FALSE);
		return;
	}
	this->SetDelete(this);
	this->SetDeleteChild(this->m_lpChild);
}

// Address: 0x000445A0
// Like CSpawnedGraffitiSoul::DrawListDefault with one model
void CMysteryTape::DrawListDefault(unsigned phase) {
	if (this->notCollected == FALSE) {
		return;
	}
	if (phase == eDRAWPHASE_OPAQUE1) {
		if (!g_stageRegions.IsVisible(this->regionHandle)) {
			return;
		}
		PushMatrix();
		TranslateCoord(&this->position);
		Appear(this, &this->inView, &this->fade);
		PopMatrix();
	} else if (this->inView != FALSE) {
		switch (phase) {
			case eDRAWPHASE_SORTED3:
				PushMatrix();
				TranslateCoord(&this->position);
				this->model->stage1VOffset = this->light;
				this->model->Draw((Motion *)this->animation, this->animFrame);
				PopMatrix();
				break;
			case eDRAWPHASE_DEPTH3: {
				D3DVECTOR v;
				TransformVertex(&v, &this->position);
				this->m_fZ = v.z;
				break;
			}
		}
	}
}

// Tests if the object is near enough to draw, until it is seen
inline void Appear(CActBase * act, BOOL * seen, float * fade) {
	if (*seen == FALSE) {
		*seen = act->GetFadeInView(fade);
	}
}

// Address: 0x00044660
CMysteryTapeCollectView::CMysteryTapeCollectView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD dwTapeID) :
	CDrawBase(lpParent, ActID, Flags) {
	this->m_Viewport    = g_fullScreenRect;
	this->m_lpvMiscFile = FileGet(eFILETYPE_MISC, 0, eMISCDATA_CAMERAMOTION, 1);
	this->animFrame      = 0;
	this->soundPlayed      = 0;
	this->m_dwTapeID    = dwTapeID;
	g_lpActMan->setFreezeCamNextFrame(TRUE);
}

// Address: 0x00043950
// Marks the tape and its five sub-flags (0x20 + 5 * tape + i) collected
CMysteryTapeCollectView::~CMysteryTapeCollectView() {
	g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_RIDDLETAPE, this->m_dwTapeID, 1);
	for (UINT i = 0; i < 5; i++) {
		g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_RIDDLETAPE, this->m_dwTapeID * 5 + 0x20 + i, 1);
	}
	g_lpActMan->setFreezeCamNextFrame(FALSE);
}

// Address: 0x000439F0
// Plays the collect sound once and moves the camera by the misc file's animation, relative to the first player.
// Without the file it uses a default block.
void CMysteryTapeCollectView::Exec0FreezeCam() {
	TICK_EVERY(this);
	if (this->soundPlayed == FALSE) {
		playSound(eSFXFILE_P_CMN, ePLAYERSOUND_COLLECT, NULL);
		this->soundPlayed = TRUE;
	}
	this->SaveLastCamera();

	CPlayerInput * state = (CPlayerInput *)g_lpActMan->GetAction(eACTID_PLAYERINPUT_MIN);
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
	TranslateCoord(&player->position);
	RotateX(player->drawAngles[0]);
	RotateZ(player->drawAngles[2]);
	RotateY(player->drawAngles[1] + 0x8000);

	void * file = this->m_lpvMiscFile;
	in.position.x  = 0.0f;
	in.position.y  = 0.0f;
	in.position.z  = 0.0f;
	in.target.x = 0.0f;
	in.target.y = 0.0f;
	in.target.z = 1.0f;
	in.roll    = 0x3555;   // a defect: swapped with fov, seen only without a file
	in.fov    = 0;
	if (file != NULL) {
		SampleCameraAnim(&in, (CameraAnim *)file, this->animFrame, &out);
		if (AdvanceFrame((CameraAnim *)file, &this->animFrame, 1.0f * g_step, 1)) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
	} else {
		out = in;   // only the first eight values are set
	}
	PopMatrix();

	this->cameraPosition.x = out.position.x;
	this->cameraPosition.y = out.position.y;
	this->cameraPosition.z = out.position.z;
	this->cameraTarget.x = out.target.x;
	this->cameraTarget.y = out.target.y;
	this->cameraTarget.z = out.target.z;
	this->cameraFov    = out.fov;
	this->cameraRoll    = out.roll;
}

void CMysteryTapeCollectView::DrawListFreezeCam(unsigned phase) {
	switch (phase) {
	case eDRAWPHASE_AFTERCAMERA:
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		g_lpActMan->DrawChildren();
		break;
	case eDRAWPHASE_CAMERA:
		SET_RENDER_TARGET(-1);
		g_pMGameGLInterface->setViewport(&this->m_Viewport);
		g_pMGameGLInterface->SetProjection(this->cameraFov, 1.0f, 5000.0f);
		LookAt(&this->cameraPosition, &this->cameraTarget, this->cameraRoll);
		g_stageRegions.UpdateVisibleRegions(&this->cameraPosition);
		g_lightStack.LoadLightSettings(&this->cameraPosition);
		g_lightStack.ApplyPartLights(FALSE);
		g_lpActMan->DrawChildren();
		break;
	}
}

// Address: 0x00043B80
// Spawns a CMysteryTape on the next free action ID in 0x15B4..0x19B4 and returns the ID
int SpawnMysteryTape(CActBase * parent, MysteryTapePlacement * param) {
	int ActID = g_lpActMan->GetFreeActionID(eACTID_PICKUP_MIN, eACTID_PICKUP_MAX);
	if (ActID >= 0) {
		new CMysteryTape(parent, (eACTID)ActID, eACTFLAG_NONE, param);
	}
	return ActID;
}

// Address: 0x00044740
// Spawns a CPickupList on the next free action ID in 0x15B4..0x19B4. Returns the ID, or eACTID_NOTINDEXED if none is
// free.
eACTID spawnPickupList(CActBase * parent, MissionBinPickupList * pickupList) {
	eACTID ActID = (eACTID)g_lpActMan->GetFreeActionID(eACTID_PICKUP_MIN, eACTID_PICKUP_MAX);
	if ((int)ActID >= 0) {
		new CPickupList(parent, ActID, eACTFLAG_NONE, pickupList);
	}
	return ActID;
}

// Address: 0x000447C0
// Spawns a CSpawnedGraffitiSoul on the next free action ID in 0x15B4..0x19B4. mssn is the mission.
int SpawnSoul(CActBase * mssn, GraffitiSoul * soul) {
	int ActID = g_lpActMan->GetFreeActionID(eACTID_PICKUP_MIN, eACTID_PICKUP_MAX);
	if (ActID >= 0) {
		new CSpawnedGraffitiSoul(mssn, (eACTID)ActID, eACTFLAG_NONE, soul);
	}
	return ActID;
}

// Address: 0x00044840
// Creates a CMysteryTapeCollectView as a child of the mission action.
void createMysteryTapeCollectView(DWORD dwTapeID) {
	CActBase * lpParent = g_lpActMan->GetAction(eACTID_MISSION);
	if (lpParent != NULL) {
		new CMysteryTapeCollectView(lpParent, eACTID_NOTINDEXED, eACTFLAG_CAMERA, dwTapeID);
	}
}
