/* CHayashi: walks a list of points and bounces off the stage. Its animations are in HayashiAnimations.cpp. */

#include <string.h>
#include "CHayashi.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Contacts from this tick's collider test, kept because Update reads them a tick or a frame later. The manager reuses
// its own pool on every test. Call KeepContacts in the LateUpdate of the same tick and read the list it returns.
static struct {
	const void * owner;
	ColliderResult results[16];
} s_keptContacts[64];

ColliderResult * KeepContacts(const void * owner, ColliderResult * list) {
	ColliderResult kept[16];
	UINT count = 0;
	for (ColliderResult * hit = list; hit != NULL && count < 16; hit = hit->next) {
		kept[count++] = *hit;
	}
	int place = -1;
	for (int i = 0; i < 64; i++) {
		if (s_keptContacts[i].owner == owner) {
			s_keptContacts[i].owner = NULL;
			place = i;
		}
	}
	if (count == 0) {
		return NULL;
	}
	for (int i = 0; i < 64 && place < 0; i++) {
		if (s_keptContacts[i].owner == NULL) {
			place = i;
		}
	}
	if (place < 0) {
		return NULL;
	}
	s_keptContacts[place].owner = owner;
	for (UINT i = 0; i < count; i++) {
		s_keptContacts[place].results[i] = kept[i];
		s_keptContacts[place].results[i].next = i + 1 < count ? &s_keptContacts[place].results[i + 1] : NULL;
	}
	return s_keptContacts[place].results;
}

// Frees the owner's slot
void ForgetContacts(const void * owner) {
	for (int i = 0; i < 64; i++) {
		if (s_keptContacts[i].owner == owner) {
			s_keptContacts[i].owner = NULL;
		}
	}
}

// Address: 0x002177D0
static TagMarkSource g_hayashiTagMark = {
	{ {
		{ -30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, 30.0f },
		{ -30.0f, -39.999996f, 30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ -30.0f, 40.000004f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.71777f, 0.016741f },
	{ 0.0f, 15.51777f, 0.016741f }
};

// Address: 0x00217878
static TagData g_hayashiTag = {
	{ {
		{ -30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ 30.0f, -39.999996f, 30.0f },
		{ -30.0f, -39.999996f, 30.0f },
		{ 30.0f, -39.999996f, -30.0f },
		{ -30.0f, 40.000004f, -30.0f }
	}, {
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },
		{ 0.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	} },
	{ 0.0f, 24.71777f, 0.016741f },
	&g_hayashiTagMark, 1,
	(eTAGTYPE)0, 0, NULL, NULL, NULL
};

// Address: 0x00217930
static RouteWalkerParams g_hayashiParams = {
	0x12C, 1.388888836f, 1.62037039f, 0.23148148f, 0.023148147f, 0.09259259f, 250.0f, 100.0f, 100.0f, 100.0f, 10.0f, 10.0f,
	100.0f, 300.0f, 600.0f, 0.05f, 1.388888836f, 100.0f, 60, 0x1555, 0x71C, 0x4650, 0x5A
};

// Address: 0x0021798C
static HayashiAttackParams g_hayashiAttackParams = {
	0x6B, 1, 250.0f, 6, 0x30, 1, 0x30, 0x5A, 0
};

// Address: 0x002179B0
static ColliderSpherePart g_hayashiColliderParts[2] = {
	{ { { 0.0f, 14.0f, 0.0f }, 4.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_HAYASHI },
	{ { { 0.0f, 4.0f, 0.0f }, 4.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_ENEMY, eENEMY_HAYASHI }
};

// Address: 0x002179F8
static ColliderSphere g_hayashiCollider = { g_hayashiColliderParts, 2, { { 0.0f, 9.0f, 0.0f }, 9.0f } };

// Address: 0x00217A10
D3DVECTOR g_shotOffset = { 0.14f, -5.32f, -1.1f };

// Indexed by state. The last four are CPlayerPoint's.

// Address: 0x00217A20
HayashiState g_hayashiStates[38] = {
	&CHayashi::PlaceAtStart, &CHayashi::WaitForPlayer, &CHayashi::LocateInGraph, &CHayashi::SlowAndWait,
	&CHayashi::WaitAtPost, &CHayashi::PatrolRoute, &CHayashi::WalkToTarget, &CHayashi::ApproachTarget,
	&CHayashi::ReturnToGraph, &CHayashi::AimAtPlayer, &CHayashi::ChasePlayer, &CHayashi::EndChase,
	&CHayashi::StartLeaving, &CHayashi::Leave, &CHayashi::StartRest, &CHayashi::Rest,
	&CHayashi::FlyForwardSoft, &CHayashi::FlyForwardHard, &CHayashi::LandForward, &CHayashi::LieForward,
	&CHayashi::GetUpForward, &CHayashi::FlyBackwardSoft, &CHayashi::FlyBackwardHard, &CHayashi::LandBackward,
	&CHayashi::LieBackward, &CHayashi::GetUpBackward, &CHayashi::FlyRight, &CHayashi::LandBackward,
	&CHayashi::FlyLeft, &CHayashi::LandForward, &CHayashi::Tagged, &CHayashi::StartFatalFall,
	&CHayashi::FatalFall, &CHayashi::Vanish, (HayashiState)&CPlayerPoint::FadeIn, (HayashiState)&CPlayerPoint::MoveToPlayer,
	(HayashiState)&CPlayerPoint::StayAtPlayer, (HayashiState)&CPlayerPoint::FadeOut
};

// Address: 0x000DC9F0
// Sound callback for the owner's events. Events 9, 12 and 16 pick one of a few sounds at random.
int __cdecl PlayHayashiSound(int event, D3DVECTOR * origin) {
	D3DVECTOR * position = origin;
	int group = g_missionGeometry->GetSoundGroup(eENEMY_HAYASHI);
	int kind;
	switch (event) {
	case eENEMYSOUND_NOTICE:
		kind = 0;
		break;
	case eENEMYSOUND_ATTACK:
		kind = 1 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 14:
		kind = 3;
		break;
	case eENEMYSOUND_REST:
		kind = 4;
		break;
	case 9:
		kind = 5 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case eENEMYSOUND_HIT:
		kind = 9 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case eENEMYSOUND_BEATEN:
		kind = 11;
		break;
	case eENEMYSOUND_WALK:
		kind = 12;
		break;
	case 23:
		kind = 13;
		break;
	case eENEMYSOUND_WARNINGSHOT:
		kind = 14;
		break;
	case eENEMYSOUND_SHOT:
		kind = 15;
		break;
	case 26:
		kind = 16;
		break;
	default:
		kind = -1;
		break;
	}
	if (kind != -1) {
		return g_missionPlayer->RequestSound(group, kind, position);
	}
	return -1;
}

// Address: 0x000DDF50
void __cdecl MakeHayashi(CMissionObject * owner, MissionRecord * record) {
	CHayashi * machine = new CHayashi(owner);
	CChainAttack * helper = new CChainAttack;
	owner->m_ActFlag = (eACTFLAG)(owner->m_ActFlag | eACTFLAG_SORTED2);
	machine->owner = owner;
	machine->params = &g_hayashiParams;
	machine->points = (D3DVECTOR4 *)record->data;
	machine->count = record->count;
	helper->owner = owner;
	helper->params = &g_hayashiAttackParams;
	owner->walker = machine;
	owner->attack = helper;
	owner->firstMember = NULL;
	owner->playEventSound = PlayHayashiSound;
}

// Address: 0x000DCBC0
CHayashi::CHayashi(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_HAYASHI, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	this->index1 = 4;
	this->index2 = 6;
	this->index3 = 0xB;
	this->viewSphere = this->models[0]->wholeMesh->sphere;
	this->state = STATE_PLACE_AT_START;
	this->lastAnimation = ANIMATION_STAND;
	this->animationState = ANIMATION_STAND;
	this->animPhase = eANIMATIONPHASE_START;
	this->walkFrame = 0.0f;
	this->frame = 0.0f;
	this->frameOverlay = 0.0f;
	this->frameBlend = 0.0f;
	this->animation = this->animations[0x13];
	this->pose1 = NewAnimation(this->animations[0], 1);
	this->pose2 = NewAnimation(this->animations[0], 1);
	this->pose3 = NewAnimation(this->animations[0], 1);
	PoseTreeAtTime(this->models[0]->meshes, this->pose1, 0, this->animation, 0.0f);
	this->sphereQuery.collider = g_collisionManager.createColliderSphere(&g_hayashiCollider);
	this->sphereQuery.mask1 = 1 << eCOLLIDERTYPE_ENEMY;
	this->sphereQuery.mask2 = (1 << eCOLLIDERTYPE_PLAYER) | (1 << eCOLLIDERTYPE_BARRICADE);
	this->sphereQuery.results = NULL;
	if (owner->flags & eOBJECTFLAG_TAGGABLE) {
		this->tag = g_lpTagManager.AddTag(&g_hayashiTag, -1, -1, TRUE, 3.0f, eTAGTARGET_BOSS, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
		if (this->point != -1) {
			g_pointRegistry.SetPointEnabled(this->point, FALSE);
		}
	} else {
		this->tag = -1;
		this->point = -1;
	}
	this->releasePoint = 0;
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
}

// Address: 0x000DCDD0
CHayashi::~CHayashi() {
	ForgetContacts(this);
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->sphereQuery.collider != NULL) {
		g_collisionManager.freeCollider(this->sphereQuery.collider);
	}
	FreeAnimation(this->pose1);
	FreeAnimation(this->pose2);
	FreeAnimation(this->pose3);
}

// Address: 0x000DE8A0
// Runs the state, then queues the collision queries and updates the tag and sound
void CHayashi::Update() {
	CMissionObject * owner = this->owner;
	if (owner->flags & eOBJECTFLAG_LEAVES) {
		this->state = STATE_END_CHASE;
	}
	this->previous = owner->position;
	this->angle = owner->angles.y;
	(this->*g_hayashiStates[this->state])();
	this->UpdateAnimation();
	if (!(this->owner->flags & eOBJECTFLAG_BEATEN)) {
		this->BounceOffBarricade();
		PushIdentityMatrix();
		TranslateCoord(&this->position);
		RotateY(this->owner->angles.y + 0x8000);
		this->QueueCollisionQueries();
		this->QueueSphereQuery();
		if (g_frame && this->tag != -1) {
			UINT flags = this->owner->flags;
			if (!(flags & eOBJECTFLAG_WAITS)) {
				if ((flags & FLAG_LIES) && this->owner->playerDistance < 100.0f) {
					g_lpTagManager.SetTagActive(this->tag, TRUE);
					g_missionGeometry->RefreshTagPosition(this->tag);
				} else {
					g_lpTagManager.SetTagActive(this->tag, FALSE);
				}
			}
		}
		PopMatrix();
		if (g_frame && this->owner->speed > 0.0f && this->owner->playerDistance > 250.0f) {
			if (this->owner->IsSoundHandlePlaying(this->handle)) {
				this->owner->MoveSoundHandle(this->handle, &this->owner->position);
			} else {
				this->handle = this->owner->PlayEventSound(eENEMYSOUND_WALK, &this->owner->position);
			}
		}
	}
}

// Address: 0x000DCE90
// Does the base's step and checks the tag. A hit stops the owner (state 30).
void CHayashi::LateUpdate() {
	UINT wasFalling = this->owner->flags & eOBJECTFLAG_INAIR;
	this->PlaceOnFloor();
	if (!(this->owner->flags & eOBJECTFLAG_BEATEN)) {
		if (wasFalling) {
			if (!(this->owner->flags & FLAG_FATAL_FALL) && 30.0f < this->groundHeight - this->position.y) {
				this->state = STATE_START_FATAL_FALL;
				this->owner->flags |= FLAG_FATAL_FALL;
			}
		} else {
			this->groundHeight = this->position.y;
		}
		// the tag and points update once a frame
		if (!g_frame) {
			this->sphereQuery.results = KeepContacts(this, this->sphereQuery.results);
			return;
		}
		if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
			this->owner->flags |= eOBJECTFLAG_BEATEN;
			this->owner->flags &= ~(FLAG_GETS_UP | FLAG_THROWN | FLAG_LIES);
			this->state = STATE_TAGGED;
			this->animationState = ANIMATION_TAGGED;
			this->owner->CountDefeated(1);
			this->releasePoint = 1;
			this->owner->PlayEventSound(eENEMYSOUND_BEATEN, &this->owner->position);
		}
		if (this->point != -1) {
			D3DVECTOR vertex;
			PushMatrix();
			TranslateCoord(&this->owner->position);
			this->models[0]->Animate(this->pose1, 0.0f);
			this->models[0]->LoadMeshMatrix(eBONE_CHEST);
			TransformVertex(&vertex, NULL);
			PopMatrix();
			g_pointRegistry.SetPointPosition(this->point, &vertex);
		}
		AddMapObject(this->owner->kind, &this->owner->position);
	}
	this->sphereQuery.results = KeepContacts(this, this->sphereQuery.results);
}

// Address: 0x000DCFF0
void CHayashi::Draw(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH2:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SORTED2:
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->point);
			this->releasePoint = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->point);
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		PushMatrix();
		RotateY(this->owner->angles.y + 0x8000);
		RouteWalkerParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		if (this->visibility == eVISIBILITY_HIDDEN) {
			this->owner->flags |= FLAG_OUT_OF_VIEW;
			PopMatrix();
			return;
		}
		this->owner->flags &= ~FLAG_OUT_OF_VIEW;
		if (this->visibility == eVISIBILITY_NEAR) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index1], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index2], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index3], eMODELFLAG_OUTLINED, TRUE);
		} else if (this->visibility == eVISIBILITY_MIDDLE) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index1], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index2], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index3], eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index1], eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index2], eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index3], eMODELFLAG_OUTLINED, FALSE);
		}
		if (this->owner->flags & FLAG_LIES) {
			g_missionGeometry->DrawTagMarker(this->tag);
		}
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->alphaOverride = this->blink * model->alphaOverride;
		model->stage1VOffset = this->light;
		model->Draw(this->pose1, 0.0f);
		this->models[this->index1]->alphaOverride = model->alphaOverride;
		this->models[this->index1]->stage1VOffset = this->light;
		this->models[this->index1]->DrawAt(this->models[0]);
		this->models[this->index2]->alphaOverride = model->alphaOverride;
		this->models[this->index2]->stage1VOffset = this->light;
		this->models[this->index2]->DrawAt(this->models[0]);
		this->models[this->index3]->alphaOverride = model->alphaOverride;
		this->models[this->index3]->stage1VOffset = this->light;
		this->models[this->index3]->DrawAt(this->models[0]);
		PopMatrix();
		if (this->visibility == eVISIBILITY_MIDDLE || this->visibility == eVISIBILITY_NEAR) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_DESTCOLOR, D3DBLEND_ZERO);
			RotateY(g_missionPlayer->lightAngle);
			this->models[12]->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	}
}

// Address: 0x000DD370
void CHayashi::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position);
	switch (phase) {
	case eDRAWPHASE_DEPTH2:
		TransformVertex(&this->viewSphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		this->owner->m_fZ = this->viewSphere.centre.z;
		break;
	case eDRAWPHASE_SORTED2:
		CLayeredModel * model = (CLayeredModel *)this->models[0];
		PushMatrix();
		RotateY(this->owner->angles.y + 0x8000);
		RouteWalkerParams * params = this->params;
		this->visibility = g_missionGeometry->GetVisibility(model, &this->viewSphere, params->nearLimit, params->fadeDistance, params->goneDistance);
		if (this->visibility == eVISIBILITY_HIDDEN) {
			PopMatrix();
			return;
		}
		if (this->visibility == eVISIBILITY_NEAR) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index1], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index2], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index3], eMODELFLAG_OUTLINED, TRUE);
		} else if (this->visibility == eVISIBILITY_MIDDLE) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index1], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index2], eMODELFLAG_OUTLINED, TRUE);
			SET_MODEL_FLAG(this->models[this->index3], eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index1], eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index2], eMODELFLAG_OUTLINED, FALSE);
			SET_MODEL_FLAG(this->models[this->index3], eMODELFLAG_OUTLINED, FALSE);
		}
		model->layerAlpha[0] = this->tagFraction;
		model->layerV[0] = this->tagOffset;
		model->alphaOverride = this->blink * model->alphaOverride;
		model->stage1VOffset = this->light;
		model->Draw(0, 0);
		this->models[this->index1]->alphaOverride = model->alphaOverride;
		this->models[this->index1]->stage1VOffset = this->light;
		this->models[this->index1]->DrawAt(this->models[0]);
		this->models[this->index2]->alphaOverride = model->alphaOverride;
		this->models[this->index2]->stage1VOffset = this->light;
		this->models[this->index2]->DrawAt(this->models[0]);
		this->models[this->index3]->alphaOverride = model->alphaOverride;
		this->models[this->index3]->stage1VOffset = this->light;
		this->models[this->index3]->DrawAt(this->models[0]);
		PopMatrix();
		if (this->visibility == eVISIBILITY_MIDDLE || this->visibility == eVISIBILITY_NEAR) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_DESTCOLOR, D3DBLEND_ZERO);
			RotateY(g_missionPlayer->lightAngle);
			this->models[12]->Draw(0, 0);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	}
}

// Address: 0x000DD670
// State 0: stands at the start, heading for the second point (or the first if it's the only one)
void CHayashi::PlaceAtStart() {
	this->position = this->owner->home;
	this->owner->position = this->owner->home;
	this->groundHeight = this->position.y;
	this->owner->speed = 0;
	this->owner->verticalSpeed = 0.1f;
	this->owner->angles = this->owner->homeAngles;
	if (this->count > 1) {
		this->index = 1;
	} else {
		this->index = 0;
	}
	this->owner->target = (D3DVECTOR *)(this->points + this->index);
	this->index = 1;
	this->owner->timer = 0;
	this->owner->flags |= eOBJECTFLAG_HIDDEN | eOBJECTFLAG_WAITS;
	this->state = STATE_WAIT_FOR_PLAYER;
	this->pickupSpawned = 0;
	this->counter = 0;
	this->hits = 0;
	this->releasePoint = 0;
	this->blinkCount = 0;
	this->lastAnimation = ANIMATION_IDLE;
	this->blink = 1.0f;
	this->animationState = ANIMATION_IDLE;
	this->fadeLevel = 1.0f;
	this->effect = -1;
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000DD7A0
// State 1: waits until the owner is out of view, then starts walking
void CHayashi::WaitForPlayer() {
	if (!g_frame) return;
	if (this->owner->flags & eOBJECTFLAG_HIDDEN) {
		if (!g_missionGeometry->IsSphereInView(&this->viewSphere, this->params->goneDistance)) {
			this->owner->flags &= ~eOBJECTFLAG_HIDDEN;
			if (this->point != -1) {
				g_pointRegistry.SetPointEnabled(this->point, TRUE);
			}
			this->owner->flags &= ~eOBJECTFLAG_WAITS;
			this->state = this->count > 1 ? STATE_LOCATE_IN_GRAPH : STATE_WAIT_AT_POST;
			this->animationState = ANIMATION_STAND;
		}
	}
}

// Address: 0x000DE9E0
// State 2: walks. Finds the graph box the owner is in and picks the state from the ground type. Outside the graph it
// slows down and bounces.
void CHayashi::LocateInGraph() {
	this->counter = 0;
	if (g_missionPlayer->playerBox < 0 && (this->owner->flags & FLAG_NOTICED)) {
		if (this->owner->speed > 0.0f) {
			this->owner->speed = this->owner->speed - this->params->decelStep * g_step;
			if (this->owner->speed < 0.0f) {
				this->owner->speed = 0.0f;
			}
		}
		if (this->owner->flags & eOBJECTFLAG_INAIR) {
			this->position.y = this->owner->verticalSpeed * g_step + this->position.y;
		}
		this->ReactToBodyHit();
		return;
	}
	// the graph lookup runs once a frame
	if (!g_frame) {
		this->ReactToBodyHit();
		return;
	}
	this->owner->startNode = g_graphSearch->FindContainingBox(&this->owner->position);
	if (this->owner->startNode < 0) {
		int node = g_graphSearch->FindContainingBox(&this->lastGraphPosition);
		if (node < 0) {
			if (this->owner->speed > 0.0f) {
				this->owner->speed = this->owner->speed - this->params->decelStep;
				if (this->owner->speed < 0.0f) {
					this->owner->speed = 0.0f;
					this->ReactToBodyHit();
					return;
				}
			}
		} else {
			this->owner->target = &g_graphSearch->graph->nodes[node].center;
			this->state = STATE_RETURN_TO_GRAPH;
		}
		this->ReactToBodyHit();
		return;
	}
	if (this->owner->UpdateRoute() == 1) {
		this->state = STATE_PATROL_ROUTE;
		this->ReactToBodyHit();
		return;
	}
	if ((this->owner->flags & FLAG_NOTICED) != 0) {
		this->state = STATE_APPROACH_TARGET;
	} else {
		this->state = STATE_WALK_TO_TARGET;
	}
	this->ReactToBodyHit();
}

// Address: 0x000DEB40
void CHayashi::WaitAtPost() {
	this->animationState = ANIMATION_IDLE;
	this->RaiseSpeedToLimit(0.0f);
	if (!(this->owner->flags & FLAG_NOTICED)) {
		if (this->owner->IsPlayerInRegion()) {
			this->state = STATE_APPROACH_TARGET;
			this->owner->target = &g_missionPlayer->playerPosition;
			this->owner->flags |= FLAG_NOTICED;
			this->owner->PlayEventSound(eENEMYSOUND_NOTICE, &this->owner->position);
		}
	}
	this->ReactToBodyHit();
}

// Address: 0x000DEBB0
// State 5
void CHayashi::PatrolRoute() {
	this->animationState = ANIMATION_WALK;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	if (g_frame && this->counter++ > this->params->waitFrames) {
		this->state = STATE_LOCATE_IN_GRAPH;
	}
	if (!this->WalkRoute()) {
		this->state = STATE_LOCATE_IN_GRAPH;
	}
	if (!(this->owner->flags & FLAG_NOTICED)) {
		if (this->owner->IsPlayerInRegion()) {
			this->state = STATE_APPROACH_TARGET;
			this->owner->target = &g_missionPlayer->playerPosition;
			this->owner->flags |= FLAG_NOTICED;
			this->owner->PlayEventSound(eENEMYSOUND_NOTICE, &this->owner->position);
		}
	}
	this->ReactToBodyHit();
}

// Address: 0x000DEC50
// State 6
void CHayashi::WalkToTarget() {
	this->animationState = ANIMATION_WALK;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	if (!this->WalkToPoint()) {
		this->state = STATE_LOCATE_IN_GRAPH;
		this->owner->flags &= ~eOBJECTFLAG_INPLACE;
	}
	if (this->owner->IsPlayerInRegion()) {
		this->state = STATE_APPROACH_TARGET;
		this->owner->target = &g_missionPlayer->playerPosition;
		this->owner->flags |= FLAG_NOTICED;
		this->owner->PlayEventSound(eENEMYSOUND_NOTICE, &this->owner->position);
	}
	this->ReactToBodyHit();
}

// Address: 0x000DECD0
// State 7
void CHayashi::ApproachTarget() {
	this->animationState = ANIMATION_WALK;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	float distance = this->StepTowardTarget();
	if (distance < 0.0f || this->owner->startNode != g_missionPlayer->playerBox) {
		this->state = STATE_LOCATE_IN_GRAPH;
		this->owner->flags &= ~eOBJECTFLAG_INPLACE;
	} else if (distance <= this->params->seeDistance) {
		this->state = STATE_AIM_AT_PLAYER;
		this->owner->flags |= eOBJECTFLAG_CHASES;
		this->owner->timer = 0;
		return;
	}
	this->ReactToBodyHit();
}

// Address: 0x000DED50
void CHayashi::ReturnToGraph() {
	this->animationState = ANIMATION_WALK;
	this->RaiseSpeedToLimit(this->params->walkSpeed);
	this->AccelerateTowardTarget();
	this->owner->startNode = g_graphSearch->FindContainingBox(&this->owner->position);
	if (this->owner->startNode >= 0) {
		this->state = STATE_LOCATE_IN_GRAPH;
		this->owner->target = &g_missionPlayer->playerPosition;
	}
	this->ReactToBodyHit();
}

// Address: 0x000DEDC0
void CHayashi::AimAtPlayer() {
	if (this->owner->timer == 0) {
		this->owner->PlayEventSound(eENEMYSOUND_ATTACK, &this->owner->position);
		this->owner->timer = 1;
		this->shotsLeft = g_hayashiAttackParams.shots;
		this->animationState = ANIMATION_AIM;
	}
	if (g_frame && (int)this->owner->timer++ >= g_hayashiAttackParams.stepFrames) {
		this->state = STATE_CHASE_PLAYER;
		this->owner->timer = g_hayashiAttackParams.shotWaitFrames;
	}
	this->RaiseSpeedToLimit(this->params->chaseSpeed);
	this->StepTowardTarget();
	this->ReactToBodyHit();
}

// Address: 0x000DEE50
// State 10
void CHayashi::ChasePlayer() {
	D3DVECTOR vertex = this->owner->position;
	if (this->owner->flags & eOBJECTFLAG_CHASES) {
		this->owner->flags |= eOBJECTFLAG_INCHASE;
		this->RaiseSpeedToLimit(this->params->chaseSpeed);
		float distance = this->StepTowardTarget();
		if (!(distance > this->params->seeDistance) && g_missionPlayer->playerBox >= 0) {
			this->ReactToBodyHit();
			if (this->owner->flags & FLAG_THROWN) {
				return;
			}
			// the wait between throws counts frames
			if (!g_frame) {
				return;
			}
			if ((int)this->owner->timer-- > 0) {
				return;
			}
			this->animationState = ANIMATION_SHOOT;
			if (this->shotsLeft > 0) {
				D3DVECTOR target = g_missionPlayer->playerPosition;
				PushIdentityMatrix();
				TranslateCoord(&this->owner->position);
				RotateY(this->owner->angles.y + 0x8000);
				this->models[0]->Animate(this->pose1, 0.0f);
				this->models[0]->LoadMeshMatrix(eBONE_RIGHTHAND);
				TransformVertex(&vertex, &g_shotOffset);
				if (this->shotsLeft > g_hayashiAttackParams.shots - 3) {
					target.y = target.y + 30.0f;
					vDiff(&target, &target, &vertex);
					SpawnShot(this->owner, &vertex, &target, eSHOT_HAYASHI);
					this->owner->PlayEventSound(eENEMYSOUND_WARNINGSHOT, &vertex);
				} else {
					vDiff(&target, &target, &vertex);
					SpawnShot(this->owner, &vertex, &target, eSHOT_HAYASHI);
					this->owner->PlayEventSound(eENEMYSOUND_SHOT, &vertex);
				}
				this->owner->flags &= ~0x60000000;
				this->animPhase = eANIMATIONPHASE_START;
				PopMatrix();
			}
			int steps = --this->shotsLeft;
			if (steps <= -3) {
				this->state = STATE_END_CHASE;
				this->owner->timer = 0;
			} else if (steps == g_hayashiAttackParams.shots - 3) {
				this->owner->timer = g_hayashiAttackParams.windupFrames;
			} else {
				this->owner->timer = g_hayashiAttackParams.stepFrames;
			}
			return;
		}
		this->state = STATE_END_CHASE;
		this->owner->timer = 0;
	} else {
		this->state = STATE_END_CHASE;
		this->owner->timer = 0;
	}
}

// Address: 0x000DF070
// State 11
void CHayashi::EndChase() {
	if (!g_frame) {
		this->ReactToBodyHit();
		return;
	}
	int frame = this->owner->timer++;
	if (frame == 0) {
		this->animationState = ANIMATION_LOWER;
		this->owner->speed = 0;
		this->owner->target = &g_missionPlayer->playerPosition;
		this->ReactToBodyHit();
		return;
	}
	if ((int)this->owner->timer >= 0xB4) {
		this->owner->flags &= ~eOBJECTFLAG_INCHASE;
		this->state = STATE_LOCATE_IN_GRAPH;
		this->owner->flags &= ~eOBJECTFLAG_CHASES;
		this->owner->timer = 0;
	}
	this->ReactToBodyHit();
}

// Address: 0x000DD830
// State 12
void CHayashi::StartLeaving() {
	if (this->owner->flags & eOBJECTFLAG_HIDDEN) {
		this->owner->flags |= eOBJECTFLAG_OVER;
		this->state = STATE_LEAVE;
		this->animationState = ANIMATION_WALK;
		return;
	}
	if (!this->owner->IsInRange(this->params->goneDistance)) {
		this->owner->flags |= eOBJECTFLAG_OVER;
	} else {
		this->owner->flags &= ~eOBJECTFLAG_LEAVES;
	}
	this->state = STATE_LEAVE;
	this->animationState = ANIMATION_WALK;
}

// Address: 0x000DD8A0
// State 13: speeds up to twice the walking speed and stops when the walk ends
void CHayashi::Leave() {
	if (!(this->owner->flags & eOBJECTFLAG_OVER)) {
		if (this->owner->speed < this->params->walkSpeed + this->params->walkSpeed) {
			this->owner->speed = (this->params->accelStep + this->params->accelStep) * g_step + this->owner->speed;
			float limit = this->params->walkSpeed + this->params->walkSpeed;
			if (limit < this->owner->speed) {
				this->owner->speed = limit;
			}
		}
		if (!this->WalkRoute()) {
			this->owner->flags |= eOBJECTFLAG_OVER;
			this->owner->speed = 0.0f;
		}
	}
}

// Address: 0x000DF0E0
void CHayashi::StartRest() {
	this->owner->speed = 0;
	this->owner->target = &g_missionPlayer->playerPosition;
	this->owner->flags &= ~(0x2000000 | eOBJECTFLAG_INCHASE | eOBJECTFLAG_CHASES);
	this->owner->timer = 0;
	this->owner->PlayEventSound(eENEMYSOUND_REST, &this->owner->position);
	this->state = STATE_REST;
	this->animationState = ANIMATION_KNOCKED_BACK;
	this->ReactToBodyHit();
}

// Address: 0x000DF140
// Waits idleFrames frames, then goes back to state 2
void CHayashi::Rest() {
	if (g_frame) this->owner->timer++;
	if (g_frame && (int)this->owner->timer > this->params->idleFrames) {
		this->state = STATE_LOCATE_IN_GRAPH;
		this->animationState = ANIMATION_STAND;
	}
	this->ReactToBodyHit();
}

// Address: 0xDE050
// Slides along the push, then waits once the animation is done
void CHayashi::FlyForwardSoft() {
	CMissionObject * owner = this->owner;
	this->slide();
	if (this->animPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_FORWARD;
		owner->flags |= FLAG_LIES;
		this->counter = 0;
		this->owner->speed = 0.0f;
	}
}

// Address: 0xDE0B0
// Slides along the push. Once landed it stops and drops a pickup pair.
void CHayashi::FlyForwardHard() {
	CMissionObject * owner = this->owner;
	this->slide();
	if (this->animPhase == eANIMATIONPHASE_OVER && !(owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_FORWARD;
		this->animationState = ANIMATION_LAND_FORWARD;
		owner->flags |= FLAG_LIES;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000DD910
void CHayashi::LandForward() {
	if (this->animPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_FORWARD;
		this->counter = 0;
	}
}

// Address: 0x000DD930
void CHayashi::LieForward() {
	if (!g_frame) return;
	this->counter++;
	if (this->counter > this->params->stateFrames) {
		this->state = STATE_GET_UP_FORWARD;
		this->animationState = ANIMATION_GET_UP_FORWARD;
		this->owner->flags |= FLAG_GETS_UP;
		this->counter = 0;
	}
}

// Address: 0x000DF170
// Falls until animation 12 ends
void CHayashi::GetUpForward() {
	this->position.y = this->position.y + this->owner->verticalSpeed * g_step;
	if (this->animationState != ANIMATION_GET_UP_FORWARD) {
		this->state = STATE_LOCATE_IN_GRAPH;
		this->animationState = ANIMATION_STAND;
		this->owner->flags &= ~(FLAG_GETS_UP | FLAG_THROWN | FLAG_LIES);
	}
	this->ReactToBodyHit();
}

// Address: 0xDE150
void CHayashi::FlyBackwardSoft() {
	CMissionObject * owner = this->owner;
	this->slide();
	if (this->animPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_BACKWARD;
		owner->flags |= FLAG_LIES;
		this->counter = 0;
		this->owner->speed = 0.0f;
	}
}

// Address: 0xDE1B0
// Like state 17
void CHayashi::FlyBackwardHard() {
	CMissionObject * owner = this->owner;
	this->slide();
	if (this->animPhase == eANIMATIONPHASE_OVER && !(owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_BACKWARD;
		this->animationState = ANIMATION_LAND_BACKWARD;
		owner->flags |= FLAG_LIES;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000DD970
void CHayashi::LandBackward() {
	if (this->animPhase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_BACKWARD;
		this->counter = 0;
	}
}

// Address: 0x000DD990
void CHayashi::LieBackward() {
	if (!g_frame) return;
	this->counter++;
	if (this->counter > this->params->stateFrames) {
		this->state = STATE_GET_UP_BACKWARD;
		this->animationState = ANIMATION_GET_UP_BACKWARD;
		this->owner->flags |= FLAG_GETS_UP;
		this->counter = 0;
	}
}

// Address: 0x000DF1B0
// Falls until animation 16 ends
void CHayashi::GetUpBackward() {
	this->position.y = this->position.y + this->owner->verticalSpeed * g_step;
	if (this->animationState != ANIMATION_GET_UP_BACKWARD) {
		this->state = STATE_LOCATE_IN_GRAPH;
		this->animationState = ANIMATION_STAND;
		this->owner->flags &= ~(FLAG_GETS_UP | FLAG_THROWN | FLAG_LIES);
	}
	this->ReactToBodyHit();
}

// Address: 0xDE250
// Like state 17
void CHayashi::FlyRight() {
	CMissionObject * owner = this->owner;
	this->slide();
	if (this->animPhase == eANIMATIONPHASE_OVER && !(owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_RIGHT;
		this->animationState = ANIMATION_LAND_RIGHT;
		owner->flags |= FLAG_LIES;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0xDE2F0
// Like state 17
void CHayashi::FlyLeft() {
	CMissionObject * owner = this->owner;
	this->slide();
	if (this->animPhase == eANIMATIONPHASE_OVER && !(owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_LEFT;
		this->animationState = ANIMATION_LAND_LEFT;
		owner->flags |= FLAG_LIES;
		this->owner->speed = 0.0f;
		if (this->pickupSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->push);
			this->pickupSpawned = 1;
		}
	}
}

// Address: 0x000DD9D0
// Once the animation reaches 0x17, starts the effect on the ground below the owner
void CHayashi::Tagged() {
	D3DVECTOR vertex;
	if (this->animationState == ANIMATION_HOLD_LAST_FRAME) {
		this->state = STATE_VANISH;
		PushMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(eBONE_CHEST);
		TransformVertex(&vertex, NULL);
		PopMatrix();
		vertex.y = this->owner->position.y + 1.0f;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_BEATENENEMY, &vertex, NULL);
		}
	}
}

// Address: 0x000DE390
void CHayashi::StartFatalFall() {
	this->MoveAtSpeed();
	UINT animation = this->animationState;
	this->state = STATE_FATAL_FALL;
	if (animation >= 0xD && animation <= 0x12) {
		this->animationState = ANIMATION_FALL_BACKWARD;
	} else {
		this->animationState = ANIMATION_FALL_FORWARD;
	}
}

// Address: 0x000DE3D0
// Knocked out once it lands or falls 200 units. Starts the effect and removes the tag.
void CHayashi::FatalFall() {
	this->MoveAtSpeed();
	if (!(this->owner->flags & eOBJECTFLAG_INAIR) || this->groundHeight - this->owner->position.y > 200.0f) {
		this->owner->flags |= eOBJECTFLAG_BEATEN;
		this->state = STATE_VANISH;
		this->animPhase = eANIMATIONPHASE_OVER;
		this->owner->CountDefeated(1);
		this->owner->speed = 0.0f;
		this->owner->verticalSpeed = 0.0f;
		PushMatrix();
		TranslateCoord(&this->owner->position);
		RotateY(this->owner->angles.y + 0x8000);
		RotateX(this->owner->angles.x);
		RotateZ(this->owner->angles.z);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(eBONE_CHEST);
		D3DVECTOR vertex;
		TransformVertex(&vertex, NULL);
		PopMatrix();
		vertex.y = this->owner->position.y + 1.0f;
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_BEATENENEMY, &vertex, NULL);
		}
		g_lpTagManager.RemoveTag(this->tag);
		this->tag = -1;
		this->releasePoint = 1;
	}
}

// Address: 0x000DDA90
// Blinks the model out while its shine fades, then deletes the owner
void CHayashi::Vanish() {
	if (this->fadeLevel > 0.0f) {
		this->fadeLevel -= 0.0055555557f * g_step;
		if (this->fadeLevel < 0.0f) {
			this->fadeLevel = 0.0f;
		}
	}
	if (!g_frame) return;
	this->counter++;
	if (this->counter >= 4) {
		this->counter = 0;
		if (this->blinkCount & 1) {
			this->blink = this->fadeLevel;
		} else {
			this->blink = 0.0f;
		}
		this->blinkCount++;
		if (this->blinkCount >= 0x2D) {
			CActBase * owner = this->owner;
			if (owner != NULL) {
				owner->SetDelete(owner);
				owner->SetDeleteChild(owner->m_lpChild);
			}
			this->owner->flags |= eOBJECTFLAG_OVER;
		}
	}
}

// Address: 0x000DE510
// Handles a wall contact (type 9). Pushes the owner clear of the wall, picks the bounce from the angle between the
// push and its heading (0.7 is about 45 degrees, the cross product gives the side) and counts the hit. The tenth ends
// the machine.
void CHayashi::BounceOffBarricade() {
	ColliderResult * hit = this->sphereQuery.results;
	if (hit != NULL) {
		for (; hit != NULL; hit = hit->next) {
			if (hit->otherType == eCOLLIDERTYPE_BARRICADE) {
				goto found;
			}
		}
		return;
	found:
		ColliderResult * contact = hit;
		vNegate(&this->push, &contact->normal);
		this->push.y = 0.0f;
		if (this->push.x == 0.0f && this->push.z == 0.0f) {
			vNegate(&this->push, &contact->selfVelocity);
		} else {
			vNormalized(&this->push, &this->push);
		}
		D3DVECTOR forward;
		g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &forward);
		float dot = vDot(&this->push, &forward);
		this->owner->speed = 1.388888836f;
		if (dot > 0.7f) {
			this->BounceForward();
		} else if (dot < -0.7f) {
			this->BounceBackward();
		} else {
			D3DVECTOR cross;
			vVecProd(&cross, &forward, &this->push);
			if (cross.y >= 0.0f) {
				this->BounceRight();
			} else {
				this->BounceLeft();
			}
		}
		this->owner->speed = 1.388888836f;
		float * depth = &hit->depth;
		if (*depth < 0.0f || *depth > this->sphereQuery.collider->parts[0].sphere.radius) {
			*depth = this->sphereQuery.collider->parts[0].sphere.radius;
		}
		vAddProd(&this->position, &this->push, *depth + 1.0f);
		this->owner->flags &= ~(FLAG_GETS_UP | FLAG_LIES | 4 | eOBJECTFLAG_CHASES);
		this->owner->flags |= FLAG_BOUNCED | FLAG_THROWN;
		this->owner->PlayEventSound(eENEMYSOUND_HIT, &this->owner->position);
		this->hits++;
		if (this->hits >= 10) {
			this->state = STATE_START_FATAL_FALL;
			this->owner->flags |= FLAG_FATAL_FALL;
		}
	}
}

// Address: 0x000DE6C0
// Handles a contact of type 0. Pushes the owner back, or bounces it as in BounceOffBarricade when the player's speed is
// above 1.389.
void CHayashi::ReactToBodyHit() {
	ColliderResult * hit = this->sphereQuery.results;
	if (hit == NULL) {
		return;
	}
	for (; hit != NULL; hit = hit->next) {
		if (hit->otherType == eCOLLIDERTYPE_PLAYER) {
			goto found;
		}
	}
	return;
found:
	if (!(this->owner->flags & FLAG_NOTICED)) {
		this->owner->flags |= eOBJECTFLAG_WAKES;
	}
	ColliderResult * contact = hit;
	g_missionGeometry->ReflectContact(&this->push, contact, 0.0f, 1.0f);
	float speed = 0.0f;
	if (this->push.x != 0.0f || this->push.z != 0.0f) {
		this->push.y = 0.0f;
		vNormalized(&this->push, &this->push);
		speed = g_missionPlayer->playerSpeed;
	}
	if (!(speed > 1.388888836f)) {
		vProd(&this->push, &contact->normal, -hit->depth);
		this->position.x = this->position.x + this->push.x;
		this->position.z = this->push.z + this->position.z;
		this->owner->flags |= eOBJECTFLAG_INAIR;
		return;
	}
	D3DVECTOR forward;
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &forward);
	float dot = vDot(&this->push, &forward);
	this->owner->speed = speed;
	if (dot > 0.7f) {
		this->BounceForward();
	} else if (dot < -0.7f) {
		this->BounceBackward();
	} else {
		D3DVECTOR cross;
		vVecProd(&cross, &forward, &this->push);
		if (cross.y >= 0.0f) {
			this->BounceRight();
		} else {
			this->BounceLeft();
		}
	}
	if (this->owner->speed > 2.7777777f) {
		this->owner->speed = 2.777777791f;
	}
	g_missionGeometry->NudgeDirection(&g_missionPlayer->moveVector, &this->push);
	this->owner->flags &= ~FLAG_LIES;
	this->owner->flags |= FLAG_THROWN;
	this->owner->PlayEventSound(eENEMYSOUND_HIT, &this->owner->position);
}

// Address: 0x000DDB30
// Below 1.389 the speed goes up 1.5 times, otherwise it doubles. The other three bounces do the same.
void CHayashi::BounceForward() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = STATE_FLY_FORWARD_SOFT;
		this->animationState = ANIMATION_FLY_FORWARD_SOFT;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = STATE_FLY_FORWARD_HARD;
	this->animationState = ANIMATION_FLY_FORWARD_HARD;
}

// Address: 0x000DDB90
void CHayashi::BounceBackward() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = STATE_FLY_BACKWARD_SOFT;
		this->animationState = ANIMATION_FLY_BACKWARD_SOFT;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = STATE_FLY_BACKWARD_HARD;
	this->animationState = ANIMATION_FLY_BACKWARD_HARD;
}

// Address: 0x000DDBF0
void CHayashi::BounceRight() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = STATE_FLY_RIGHT;
		this->animationState = ANIMATION_FLY_RIGHT;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = STATE_FLY_RIGHT;
	this->animationState = ANIMATION_FLY_RIGHT;
}

// Address: 0x000DDC50
void CHayashi::BounceLeft() {
	if (this->owner->speed < 1.388888836f) {
		this->owner->speed = this->owner->speed * 1.5f;
		this->owner->verticalSpeed = 0.46296296f;
		this->state = STATE_FLY_LEFT;
		this->animationState = ANIMATION_FLY_LEFT;
		return;
	}
	this->owner->speed = this->owner->speed + this->owner->speed;
	this->owner->verticalSpeed = 0.9259259f;
	this->state = STATE_FLY_LEFT;
	this->animationState = ANIMATION_FLY_LEFT;
}

// Address: 0x000DDCB0
// Walks toward the owner's point. Returns FALSE on the frame it reaches it and takes the next.
BOOL CHayashi::WalkToPoint() {
	D3DVECTOR direction;
	D3DVECTOR * target = this->owner->target;
	direction.x = target->x - this->position.x;
	direction.y = 0.0f;
	D3DVECTOR * position = &this->position;
	float * speed = &this->owner->speed;
	direction.z = target->z - position->z;
	float squared = direction.x * direction.x + direction.z * direction.z;
	float distance = FSqrt(squared);
	if (distance < this->params->followDistance) {
		this->index++;
		if (this->index >= this->count) {
			this->index = 0;
		}
		this->owner->target = (D3DVECTOR *)(this->points + this->index);
		return FALSE;
	}
	if (this->owner->flags & eOBJECTFLAG_ATWALL) {
		g_missionGeometry->TurnToSide(&this->contactNormal, &this->owner->angles.x, 1);
	} else {
		g_missionGeometry->TurnTowards(&this->owner->angles.x, &direction, TickWhole(TickRest(this, 110), (float)this->params->turnStep));
	}
	g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &direction);
	position->x = direction.x * *speed * g_step + position->x;
	position->y = this->owner->verticalSpeed * g_step + position->y;
	position->z = direction.z * *speed * g_step + position->z;
	this->owner->startNode = g_graphSearch->FindContainingBox(position);
	if (this->owner->startNode >= 0) {
		this->lastGraphPosition = this->owner->position;
	}
	this->heading = direction;
	return TRUE;
}

// Address: 0x000DDE20
// Queues the sphere query at the owner's position. While it slides along the push the parts have type 2 and mask 4,
// otherwise type 1 and mask 2.
void CHayashi::QueueSphereQuery() {
	if (this->owner->flags & eOBJECTFLAG_HIDDEN) {
		this->sphereQuery.results = NULL;
	} else {
		g_collisionManager.TransformSphereCollider(this->sphereQuery.collider, &g_hayashiCollider);
		UINT flags = this->owner->flags;
		if (!(flags & FLAG_GETS_UP) && (flags & FLAG_THROWN) && this->owner->speed == 0.0f) {
			this->sphereQuery.results = NULL;
		} else {
			if ((flags & FLAG_THROWN) && this->owner->speed != 0.0f) {
				this->sphereQuery.mask1 = 1 << eCOLLIDERTYPE_KNOCKEDENEMY;
				this->sphereQuery.collider->parts[0].type = eCOLLIDERTYPE_KNOCKEDENEMY;
				this->sphereQuery.collider->parts[1].type = eCOLLIDERTYPE_KNOCKEDENEMY;
			} else {
				this->sphereQuery.mask1 = 1 << eCOLLIDERTYPE_ENEMY;
				this->sphereQuery.collider->parts[0].type = eCOLLIDERTYPE_ENEMY;
				this->sphereQuery.collider->parts[1].type = eCOLLIDERTYPE_ENEMY;
			}
			g_collisionManager.addColliderSphereQuery(&this->sphereQuery);
		}
	}
}

// Address: 0x000DDEF0
// Moves by the owner's speed along the push while bouncing, else along the base's direction, and falls
void CHayashi::MoveAtSpeed() {
	CMissionObject * owner = this->owner;
	if (owner->flags & FLAG_THROWN) {
		this->position.x = this->push.x * owner->speed * g_step + this->position.x;
		this->position.y = owner->verticalSpeed * g_step + this->position.y;
		this->position.z = this->push.z * owner->speed * g_step + this->position.z;
		return;
	}
	this->position.x = this->direction.x * owner->speed * g_step + this->position.x;
	this->position.y = owner->verticalSpeed * g_step + this->position.y;
	this->position.z = this->direction.z * owner->speed * g_step + this->position.z;
}

// Moves along the push at the owner's speed and falls
inline void CHayashi::slide() {
	this->position.x = this->push.x * this->owner->speed * g_step + this->position.x;
	this->position.y = this->owner->verticalSpeed * g_step + this->position.y;
	this->position.z = this->push.z * this->owner->speed * g_step + this->position.z;
}
