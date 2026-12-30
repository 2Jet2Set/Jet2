/* CPlacedRobo: a member of a mission object that sprays four marks */

#include <string.h>
#include "../Core/DrawDistance.hpp"
#include "CPlacedRobo.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021A0EC
// The four bodies' collider sphere
static ColliderSpherePart g_bodySpherePart = { { { 0.0f, 0.0f, 0.0f }, 1.5f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_SLAM, 0x13 };
// Address: 0x0021A110
static ColliderSphere g_placedRoboFootSphere = { &g_bodySpherePart, 1, { { 0.0f, 0.0f, 0.0f }, 1.5f } };

// Address: 0x0021A128
// Offsets of the four marks from the model nodes that carry them (0x0021A158): the body (0x0021A128) and the contact
// query (0x0021A174)
static D3DVECTOR g_placedRoboFootOffsets[4] = {
	{ -0.846f, -12.0f, -0.4178f },
	{ 0.7666f, -12.0f, -0.5861f },
	{ -0.8353f, -12.0f, 0.4388f },
	{ 0.846f, -12.0f, 0.4178f }
};
// Address: 0x0021A158
static UINT g_placedRoboFootNodes[4] = { 5, 9, 0xD, 0x11 };

// Address: 0x0021A168
// Where state 2's effect starts, in model space
static D3DVECTOR g_bombStartOffset = { 0.0f, 2.0561f, 0.3634f };
// Address: 0x0021A174
static D3DVECTOR g_placedRoboFootQueryOffsets[4] = {
	{ -0.846f, -7.0f, -0.4178f },
	{ 0.7666f, -7.0f, -0.5861f },
	{ -0.8353f, -7.0f, 0.4388f },
	{ 0.846f, -7.0f, 0.4178f }
};

// Address: 0x000ECB50
CPlacedRobo::CPlacedRobo(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD * record)
	: CActBase(lpParent, ActID, Flags), CRoboBase(1) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_ROBO, 0, 0);
	this->models = file->models;
	this->model = this->models[0];
	this->animations = file->animations;
	CShadowModel * shadow = (CShadowModel *)this->models[1];
	shadow->shadowLength = 500.0f;
	shadow->shadowOffset = 3.0f;
	this->flags = 0;
	this->state = STATE_START;
	this->counter = 0;
	this->sphere = this->model->wholeMesh->sphere;
	this->index = 0;
	this->animation = this->animations[8];
	this->animation2 = NULL;
	this->glowFrame = 0.0f;
	this->idleFrame = 0.0f;
	this->frame = 0.0f;
	this->pose = NewAnimation(this->animations[0], 1);
	for (int i = 0; i < 4; i++) {
		this->bodies[i].collider = g_collisionManager.createColliderSphere(&g_placedRoboFootSphere);
		this->bodies[i].mask1 = 1 << eCOLLIDERTYPE_SLAM;
		this->bodies[i].mask2 = 1 << eCOLLIDERTYPE_PLAYER;
		this->bodies[i].results = NULL;
	}
	this->collision = g_collisionManager.MakeObject(file->collisions[0], this->m_ActID);
	this->entry.collision = this->collision;
	this->MakeRails();
	for (int i = 0; i < 4; i++) {
		memset(&this->queries[i], 0, sizeof(CollisionQuery));
		this->queries[i].mask = eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_WALL | eSURFACE_STEP | eSURFACE_SLIDE | eSURFACE_CEILING;
		this->feet[i].radius = 5.0f;
		this->footStates[i] = FOOT_STANDS;
	}
	this->RegisterTags(this->m_ActID);
	this->tagFraction[1] = 0.0f;
	this->tagFraction[0] = 0.0f;
	this->CRoboBase::tagOffset[1] = 0.0f;
	this->CRoboBase::tagOffset[0] = 0.0f;
	this->pointSprite = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
	this->releasePoint = 0;
}

// Address: 0x000ECDB0
void CPlacedRobo::Exec0Default() {
	TICK_EVERY(this);
	(this->*g_placedRoboStates[this->state])();
	this->PoseAnimations();
	this->model->Animate(this->pose, 0.0f);
	this->QueueCollision();
	if (!(this->flags & FLAG_PAINTED)) {
		this->FollowFeet();
		this->model->LoadMeshMatrix(0);
		TransformVertex(&this->position, NULL);
		// tags and the point are registered on the 60 Hz frame
		if (g_frame) {
			this->distance = vDist(&this->position, &g_missionPlayer->playerPosition);
			this->RefreshTags(this->model);
			if (this->pointSprite != -1) {
				TransformVertex(&this->position, NULL);
				g_pointRegistry.SetPointPosition(this->pointSprite, &this->position);
			}
		}
	}
}

// Address: 0x000ECE70
void CPlacedRobo::Exec1Default() {
	if (!g_frame) {
		return;
	}
	if (!(this->flags & FLAG_PAINTED)) {
		this->UpdateFeet();
		float * current = this->tagFraction;
		float before[4];
		memcpy(before, current, sizeof(before));
		UINT done = this->CountPaintedTags(&this->owner->flags);
		for (UINT i = 0; i < 4; i++, current++) {
			if (before[i] != *current) {
				this->flags |= FLAG_PAINTED_ON;
				break;
			}
		}
		if (done >= 4) {
			this->flags |= FLAG_PAINTED;
			this->state = STATE_BECOME_WRECK;
			this->releasePoint = 1;
			this->counter = 0;
			return;
		}
		AddMapObject(this->owner->kind, &this->position);
	}
}

// Address: 0x000ECF50
// Makes a member for each entry of the record, links them into a path and gives the owner the sound callback
void __cdecl MakePlacedRobo(CMissionObject * owner, PlacedRoboRecords * record) {
	DWORD * entry = record->entries;
	CMissionMember * prev = NULL;
	for (UINT i = 0; i < record->count; i++, entry++) {
		CPlacedRobo * member = new CPlacedRobo(owner, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), (eACTFLAG)(eACTFLAG_OPAQUE1 | eACTFLAG_SORTED3 | eACTFLAG_SHADOW2), entry);
		member->AddToOwner(prev, owner, i);
		owner->playEventSound = PlayRoboSound;
		prev = member;
	}
}

inline void CPlacedRobo::Nop0Arg() {
}

// Address: 0x0018C0C0
// Address: 0x00258520
PlacedRoboState g_placedRoboStates[8] = {
	&CPlacedRobo::Start, &CPlacedRobo::TurnToNextSide, &CPlacedRobo::LaunchBombs,
	&CPlacedRobo::EndLaunch, &CPlacedRobo::WaitToLaunch, &CPlacedRobo::BecomeWreck,
	&CPlacedRobo::Nop0Arg, &CPlacedRobo::Nop0Arg
};

// Address: 0x000EBD60
CPlacedRobo::~CPlacedRobo() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			effects->DeleteEffect(this->footEffects[i]);
		}
		effects->DeleteEffect(this->topEffect);
	}
	if (this->pointSprite != -1) {
		g_pointRegistry.RemovePoint(this->pointSprite);
	}
	this->RemoveTags();
	this->FreeRails();
	if (this->collision != NULL) {
		g_collisionManager.RemoveObject(this->collision);
	}
	for (int i = 0; i < 4; i++) {
		if (this->bodies[i].collider != NULL) {
			g_collisionManager.freeCollider(this->bodies[i].collider);
		}
	}
	FreeAnimation(this->pose);
}

// Address: 0x000EBE70
void CPlacedRobo::DrawListDefault(unsigned phase) {
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
		CModel * model = this->model;
		model->Animate(this->pose, 0.0f);
		model->LoadMeshMatrix(0);
		TransformVertex(&this->sphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		if (this->sphere.centre.z < 600.0f * DrawScale()) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
		}
		this->SetModelPaint(model);
		model->stage1VOffset = this->light;
		model->DrawAt(model);
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->pointSprite);
			this->releasePoint = 0;
			this->pointSprite = -1;
		}
		if (this->owner->flags & FLAG_PAINTED) {
			this->models[7]->stage1VOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		this->model->LoadMeshMatrix(0);
		g_missionGeometry->UpdatePointSprite(this->pointSprite);
		this->DrawTags(this->model);
		break;
	}
	case eDRAWPHASE_SORTED3:
		if (!(this->owner->flags & FLAG_PAINTED)) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
			LoadMatrix(this->model->matrices);
			this->models[4]->Draw(this->animations[0x13], this->glowFrame);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	case eDRAWPHASE_DEPTH3:
		this->m_fZ = this->sphere.centre.z;
		break;
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

// Address: 0x000EC0B0
void CPlacedRobo::DrawListFreezeCam(unsigned phase) {
	switch (phase) {
	case eDRAWPHASE_OPAQUE1: {
		CModel * model = this->model;
		model->Animate(this->pose, 0.0f);
		model->LoadMeshMatrix(0);
		TransformVertex(&this->sphere.centre, &this->models[0]->wholeMesh->sphere.centre);
		if (this->sphere.centre.z < 600.0f * DrawScale()) {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, TRUE);
		} else {
			SET_MODEL_FLAG(model, eMODELFLAG_OUTLINED, FALSE);
		}
		this->SetModelPaint(model);
		model->stage1VOffset = this->light;
		model->DrawAt(model);
		if (this->owner->flags & FLAG_PAINTED) {
			this->models[7]->stage1VOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		break;
	}
	case eDRAWPHASE_SORTED2:
		if (!(this->owner->flags & FLAG_PAINTED)) {
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_ONE);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_NONE);
			LoadMatrix(this->model->matrices);
			this->models[4]->Draw(this->animations[0x13], this->glowFrame);
			g_pMGameGLInterface->SetCullMode(eCULLMODE_CCW);
			g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
		}
		break;
	case eDRAWPHASE_DEPTH2:
		this->m_fZ = this->sphere.centre.z;
		break;
	case eDRAWPHASE_SHADOWINCR2:
	case eDRAWPHASE_SHADOWDECR2:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

inline void CPlacedRobo::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000EC290
// Starts the first animation and the effects of the four marks
void CPlacedRobo::Start() {
	this->state = STATE_TURN_TO_NEXT_SIDE;
	this->counter = 0;
	this->index = 0;
	this->column = 0;
	this->animation = this->animations[8];
	this->animation2 = NULL;
	this->glowFrame = 0.0f;
	this->idleFrame = 0.0f;
	this->frame = 0.0f;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			this->footEffects[i] = effects->CreateEffect(eEFFECT_ROBOFOOT, NULL, NULL);
		}
		this->topEffect = effects->CreateEffect(eEFFECT_ROBOTOP, NULL, NULL);
	}
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000EC350
// Plays the indexed animation. At its end takes the next index and starts state 2.
void CPlacedRobo::TurnToNextSide() {
	this->flags &= ~FLAG_PAINTED_ON;
	if (AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->state = STATE_LAUNCH_BOMBS;
		if (this->index != 3) {
			this->index++;
		} else {
			this->index = 0;
		}
		this->animation = this->animations[12 + this->index];
		this->frame = 0.0f;
		this->animation2 = this->animations[2];
		this->frame2 = 0.0f;
		this->column = 0;
	}
}

// Address: 0x000EC3E0
// At the end of the second animation starts the third, with the spray's pieces and sound at the model
void CPlacedRobo::LaunchBombs() {
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (AdvanceMotionFrame(this->animation2, &this->frame2, 0.5f * g_step, TRUE)) {
		this->state = STATE_END_LAUNCH;
		this->animation2 = this->animations[3];
		this->frame2 = 0.0f;
		PushMatrix();
		this->model->Animate(this->pose, 0.0f);
		this->model->LoadMeshMatrix(0);
		D3DVECTOR place;
		TransformVertex(&place, &g_bombStartOffset);
		PopMatrix();
		SpawnRoboBombs(&place, this->column, this->index);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(eEFFECT_ROBOBOMBS, &place, NULL);
		}
		this->owner->PlayEventSound(eENEMYSOUND_LAUNCHBOMBS, &place);
		if (++this->column > 2) {
			this->column = 0;
		}
	}
}

// Address: 0x000EC500
// Plays both animations. State 4 follows at the end of the second.
void CPlacedRobo::EndLaunch() {
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (AdvanceMotionFrame(this->animation2, &this->frame2, 0.5f * g_step, TRUE)) {
		this->state = STATE_WAIT_TO_LAUNCH;
		this->animation2 = NULL;
		this->frame2 = 0.0f;
		this->counter = 0;
	}
}

// Address: 0x000EC570
// Waits. Flag 0x2000000 starts state 1. After 480 frames, the end of the animation starts state 2.
void CPlacedRobo::WaitToLaunch() {
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (g_frame) {
		this->counter++;
	}
	if (this->counter > 0x1E0) {
		if ((float)this->animation->frames - 1.0f <= this->frame) {
			this->state = STATE_LAUNCH_BOMBS;
			this->animation2 = this->animations[2];
			this->frame2 = 0.0f;
			this->owner->PlayEventSound(eENEMYSOUND_OPENLAUNCHER, &this->position);
		}
	} else if (this->flags & FLAG_PAINTED_ON) {
		this->state = STATE_TURN_TO_NEXT_SIDE;
		this->animation = this->animations[8 + this->index];
		this->frame = 0.0f;
		this->flags &= ~FLAG_PAINTED_ON;
	}
}

// Address: 0x000EC650
// After a second hides the object, takes the last model and releases the effects and sounds
void CPlacedRobo::BecomeWreck() {
	if (g_frame && ++this->counter > 0x3C) {
		this->state = 6;
		this->flags |= eMEMBERFLAG_BEATEN;
		this->RemoveFromOwner();
		this->model = this->models[6];
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			for (int i = 0; i < 4; i++) {
				effects->DeleteEffect(this->footEffects[i]);
			}
			effects->DeleteEffect(this->topEffect);
		}
		for (int i = 0; i < 4; i++) {
			this->owner->StopSoundHandle(&this->sounds[i]);
			this->owner->StopSoundHandle(&this->sounds[4 + i]);
		}
	}
}

// Address: 0x000EC720
// Poses the model with the two animations and, while the object is visible, advances the frames used for drawing
void CPlacedRobo::PoseAnimations() {
	PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->animation, this->frame, this->animations[6], this->idleFrame);
	if (this->animation2 != NULL) {
		PoseTreeOverlaid(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->animation2, this->frame2);
	}
	if (!(this->flags & FLAG_PAINTED)) {
		AdvanceMotionFrame(this->animations[6], &this->idleFrame, 0.5f * g_step, FALSE);
		AdvanceMotionFrame(this->animations[0x13], &this->glowFrame, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000EC7E0
// Queues the collision object, the contact queries and the four bodies at the marks
void CPlacedRobo::QueueCollision() {
	PushMatrix();
	g_collisionManager.MoveObjectCollision(this->collision, this->pose, 0.0f);
	g_collisionManager.registerObjectCollisions(&this->entry);
	this->PlaceRails(this->model);
	for (UINT i = 0; i < 4; i++) {
		if (!(this->flags & FLAG_PAINTED)) {
			this->model->LoadMeshMatrix(g_placedRoboFootNodes[i]);
			TransformVertex(&this->feet[i].centre, &g_placedRoboFootQueryOffsets[i]);
			g_collisionManager.makeAABB(&this->queries[i].bounds, &this->feet[i].centre, 1, this->feet[i].radius);
			// contacts are checked once a frame (UpdateFeet)
			if (g_frame) {
				g_collisionManager.addQuery(&this->queries[i], this->m_ActID);
			}
			TranslateCoord(&g_placedRoboFootOffsets[i]);
			g_collisionManager.TransformSphereCollider(this->bodies[i].collider, &g_placedRoboFootSphere);
			g_collisionManager.addColliderSphereQuery(&this->bodies[i]);
		}
	}
	PopMatrix();
}

// Address: 0x000EC910
// Checks each mark for contacts. The kind becomes 0 or 1 when it touches something, 2 or 3 when it doesn't.
void CPlacedRobo::UpdateFeet() {
	for (int i = 0; i < 4; i++) {
		SegmentHits contacts;
		if ((this->queries[i].results.stageResultCnt > 0 || this->queries[i].results.objectResultCnt > 0)
			&& g_collisionManager.TraceSphere(&this->queries[i].results, &this->feet[i].centre, this->feet[i].radius, &contacts, eSURFACEMASK_ALL, -1)) {
			this->footStates[i] = this->footStates[i] > FOOT_LANDS ? FOOT_LANDS : FOOT_STANDS;
		} else {
			this->footStates[i] = this->footStates[i] < FOOT_IN_AIR ? FOOT_LIFTS : FOOT_IN_AIR;
		}
	}
}

// Address: 0x000EC990
// Moves the effects and sounds with the four marks. Kinds 0 and 1 spray, 2 and 3 don't. 1 and 3 mark the change.
void CPlacedRobo::FollowFeet() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects == NULL) {
		return;
	}
	if (!g_frame) {
		// between frames, active sprays only follow their marks. Starts, stops and sounds happen on the frame.
		PushMatrix();
		for (int i = 0; i < 4; i++) {
			if (this->footStates[i] == 0) {
				effects->SetPosition(this->footEffects[i], (D3DVECTOR *)&this->feet[i]);
			}
		}
		D3DVECTOR place = { 0.0f, 44.2253f, 6.3819f };
		this->model->LoadMeshMatrix(0);
		TransformVertex(&place, &place);
		effects->SetPosition(this->topEffect, &place);
		PopMatrix();
		return;
	}
	PushMatrix();
	for (int i = 0; i < 4; i++) {
		switch (this->footStates[i]) {
		case FOOT_LANDS:
			effects->CreateEffect(eEFFECT_ROBOSTEP, &this->feet[i].centre, NULL);
			effects->SetEmissionStopped(this->footEffects[i], 0);
			if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
				this->owner->StopSoundHandle(&this->sounds[i]);
			}
			this->sounds[i] = this->owner->PlayEventSound(eENEMYSOUND_FOOTDOWN, &this->feet[i].centre);
		case FOOT_STANDS:
			effects->SetPosition(this->footEffects[i], &this->feet[i].centre);
			break;
		case FOOT_LIFTS:
			effects->SetEmissionStopped(this->footEffects[i], 1);
			if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
				this->owner->StopSoundHandle(&this->sounds[i]);
			}
			this->sounds[i] = this->owner->PlayEventSound(eENEMYSOUND_FOOTUP, &this->feet[i].centre);
		case FOOT_IN_AIR:
			if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
				this->owner->MoveSoundHandle(this->sounds[i], &this->feet[i].centre);
			}
			break;
		}
		if (this->owner->IsSoundHandlePlaying(this->sounds[4 + i])) {
			this->owner->MoveSoundHandle(this->sounds[4 + i], &this->feet[i].centre);
		} else {
			this->sounds[4 + i] = this->owner->PlayEventSound(eENEMYSOUND_FOOT, &this->feet[i].centre);
		}
	}
	D3DVECTOR top = { 0.0f, 44.2253f, 6.3819f };
	this->model->LoadMeshMatrix(0);
	TransformVertex(&top, &top);
	effects->SetPosition(this->topEffect, &top);
	PopMatrix();
}
