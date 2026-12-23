/* CSprayMember: a member of a mission object that sprays four marks */

#include <string.h>
#include "../Core/DrawDistance.hpp"
#include "CSprayMember.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021A0EC
// The four bodies' collider sphere
static ColliderSpherePart g_bodySpherePart = { { 0.0f, 0.0f, 0.0f, 1.5f }, { 0.0f, 0.0f, 0.0f }, 4, 0x13 };
// Address: 0x0021A110
static ColliderSphere g_sprayMemberSphere = { &g_bodySpherePart, 1, { 0.0f, 0.0f, 0.0f, 1.5f } };

// Address: 0x0021A128
// Offsets of the four marks from the model nodes that carry them (0x0021A158): the body (0x0021A128) and the contact
// query (0x0021A174)
static D3DVECTOR g_bodyOffsets[4] = {
	{ -0.846f, -12.0f, -0.4178f },
	{ 0.7666f, -12.0f, -0.5861f },
	{ -0.8353f, -12.0f, 0.4388f },
	{ 0.846f, -12.0f, 0.4178f }
};
// Address: 0x0021A158
static UINT g_markNodes[4] = { 5, 9, 0xD, 0x11 };

// Address: 0x0021A168
// Where state 2's effect starts, in model space
static D3DVECTOR g_sprayStartOffset = { 0.0f, 2.0561f, 0.3634f };
// Address: 0x0021A174
static D3DVECTOR g_markQueryOffsets[4] = {
	{ -0.846f, -7.0f, -0.4178f },
	{ 0.7666f, -7.0f, -0.5861f },
	{ -0.8353f, -7.0f, 0.4388f },
	{ 0.846f, -7.0f, 0.4178f }
};

// Address: 0x000ECB50
CSprayMember::CSprayMember(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD * record_MAYBE)
	: CActBase(lpParent, ActID, Flags), CSpray(1) {
	SprayMemberFile * file = (SprayMemberFile *)FileGet(eFILETYPE_ENEMY, 0xC, 0, 0);
	this->models = file->models;
	this->model = this->models[0];
	this->file = file->animation;
	EnemyModel * second = (EnemyModel *)this->models[1];
	second->tagGlowFrom_MAYBE = 500.0f;
	second->tagGlowTo_MAYBE = 3.0f;
	this->flags = 0;
	this->state = 0;
	this->counter = 0;
	this->sphere = this->model->secondMesh->sphere;
	this->index = 0;
	this->animation = this->file->entries[8];
	this->animation2 = NULL;
	this->frame13_MAYBE = 0.0f;
	this->frame6_MAYBE = 0.0f;
	this->frame = 0.0f;
	this->pose = NewAnimation(this->file->entries[0], 1);
	for (int i = 0; i < 4; i++) {
		this->bodies[i].collider = g_collisionManager.createColliderSphere(&g_sprayMemberSphere);
		this->bodies[i].mask1 = 0x10;
		this->bodies[i].mask2 = 1;
		this->bodies[i].results = NULL;
	}
	this->collision = g_collisionManager.MakeObject(file->collisions[0], this->m_ActID);
	this->entry.collision = this->collision;
	this->MakeRails();
	for (int i = 0; i < 4; i++) {
		memset(&this->queries[i], 0, sizeof(CollisionQuery));
		this->queries[i].mask = 0x11F;
		this->marks[i].w = 5.0f;
		this->kinds[i] = 0;
	}
	this->RegisterTags(this->m_ActID);
	this->tagFraction[1] = 0.0f;
	this->tagFraction[0] = 0.0f;
	this->CSpray::tagGlowTo_MAYBE[1] = 0.0f;
	this->CSpray::tagGlowTo_MAYBE[0] = 0.0f;
	this->pointSprite = g_pointRegistry.AddMember(1, FALSE, -1, -1);
	this->pointHeld = 0;
}

// Address: 0x000ECDB0
void CSprayMember::Exec0Default() {
	TICK_EVERY(this);
	(this->*g_sprayMemberStates[this->state])();
	this->PoseAnimations();
	this->model->Animate(this->pose, 0.0f);
	this->QueueCollision();
	if (!(this->flags & 0x4000000)) {
		this->FollowMarks();
		this->model->LoadMeshMatrix(0);
		TransformVertex(&this->position.x, NULL);
		// tags and the point are registered on the 60 Hz frame
		if (g_frame) {
			this->distance = vDist(&this->position, &g_missionPlayer->playerPosition);
			this->RefreshTags(this->model);
			if (this->pointSprite != -1) {
				TransformVertex(&this->position.x, NULL);
				g_pointRegistry.SetPointPosition(this->pointSprite, &this->position);
			}
		}
	}
}

// Address: 0x000ECE70
void CSprayMember::Exec1Default() {
	if (!g_frame) {
		return;
	}
	if (!(this->flags & 0x4000000)) {
		this->UpdateKinds();
		float * current = this->tagFraction;
		float before[4];
		memcpy(before, current, sizeof(before));
		UINT done = this->CountPaintedTags(&this->owner->flags);
		for (UINT i = 0; i < 4; i++, current++) {
			if (before[i] != *current) {
				this->flags |= 0x2000000;
				break;
			}
		}
		if (done >= 4) {
			this->flags |= 0x4000000;
			this->state = 5;
			this->pointHeld = 1;
			this->counter = 0;
			return;
		}
		AddManagerPoint(this->owner->kind, &this->position);
	}
}

// Address: 0x000ECF50
// Makes a member for each entry of the record, links them into a path and gives the owner the sound callback
void __cdecl MakeSprayMembers(CFlock * owner, SprayMemberRecords * record) {
	DWORD * entry = record->entries;
	CPathNode * prev = NULL;
	for (UINT i = 0; i < record->count; i++, entry++) {
		CSprayMember * member = new CSprayMember(owner, (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOBJECT_MIN, eACTID_MISSIONOBJECT_MAX), (eACTFLAG)0x9004, entry);
		member->AddToPath(prev, owner, i);
		owner->callback = RequestSpraySound;
		prev = member;
	}
}

inline void CSprayMember::Nop0Arg() {
}

// Address: 0x0018C0C0
// Address: 0x00258520
SprayMemberState g_sprayMemberStates[8] = {
	&CSprayMember::State0, &CSprayMember::State1, &CSprayMember::State2,
	&CSprayMember::State3, &CSprayMember::State4, &CSprayMember::State5,
	&CSprayMember::Nop0Arg, &CSprayMember::Nop0Arg
};

// Address: 0x000EBD60
CSprayMember::~CSprayMember() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			effects->DeleteEffect(this->markEffects[i]);
		}
		effects->DeleteEffect(this->topEffect);
	}
	if (this->pointSprite != -1) {
		g_pointRegistry.RemovePoint(this->pointSprite);
	}
	this->RemoveTags();
	this->FreeRails();
	if (this->collision != NULL) {
		g_collisionManager.RemoveNode(this->collision);
	}
	for (int i = 0; i < 4; i++) {
		if (this->bodies[i].collider != NULL) {
			g_collisionManager.freeCollider(this->bodies[i].collider);
		}
	}
	operator_delete_wrapper(this->pose);
}

// Address: 0x000EBE70
void CSprayMember::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0: {
		Progress * model = this->model;
		model->Animate(this->pose, 0.0f);
		model->LoadMeshMatrix(0);
		TransformVertex(&this->sphere.x, &this->models[0]->secondMesh->sphere.x);
		if (this->sphere.z < 600.0f * DrawScale()) {
			model->flags |= 0x10;
		} else {
			model->flags &= ~0x10;
		}
		this->SetPosePaint(model);
		model->stage1AlphaOffset = this->light;
		model->DrawAt(model);
		if (this->pointHeld != 0) {
			g_missionGeometry->ReleasePoint(&this->pointSprite);
			this->pointHeld = 0;
			this->pointSprite = -1;
		}
		if (this->owner->flags & 0x4000000) {
			this->models[7]->stage1AlphaOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		this->model->LoadMeshMatrix(0);
		g_missionGeometry->UpdatePointSprite(this->pointSprite);
		this->DrawTags(this->model);
		break;
	}
	case 0xD:
		if (!(this->owner->flags & 0x4000000)) {
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(0);
			LoadMatrix((float *)this->model->matrices);
			this->models[4]->Draw(this->file->entries[0x13], this->frame13_MAYBE);
			g_pMGameGLInterface->SetCullMode(1);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	case 0xC:
		this->m_fZ = this->sphere.z;
		break;
	case 0x11:
	case 0x12:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

// Address: 0x000EC0B0
void CSprayMember::DrawListFreezeCam(unsigned phase) {
	switch (phase) {
	case 0: {
		Progress * model = this->model;
		model->Animate(this->pose, 0.0f);
		model->LoadMeshMatrix(0);
		TransformVertex(&this->sphere.x, &this->models[0]->secondMesh->sphere.x);
		if (this->sphere.z < 600.0f * DrawScale()) {
			model->flags |= 0x10;
		} else {
			model->flags &= ~0x10;
		}
		this->SetPosePaint(model);
		model->stage1AlphaOffset = this->light;
		model->DrawAt(model);
		if (this->owner->flags & 0x4000000) {
			this->models[7]->stage1AlphaOffset = this->light;
			this->models[7]->DrawAt(this->model);
			return;
		}
		break;
	}
	case 8:
		if (!(this->owner->flags & 0x4000000)) {
			g_pMGameGLInterface->SetBlendFunc(0x302, 1);
			this->model->SetShaderConstants();
			this->models[2]->DrawAt(this->model);
			g_pMGameGLInterface->SetCullMode(0);
			LoadMatrix((float *)this->model->matrices);
			this->models[4]->Draw(this->file->entries[0x13], this->frame13_MAYBE);
			g_pMGameGLInterface->SetCullMode(1);
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		}
		break;
	case 7:
		this->m_fZ = this->sphere.z;
		break;
	case 0x11:
	case 0x12:
		this->models[1]->DrawAt(this->model);
		break;
	}
}

inline void CSprayMember::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000EC290
// Starts the first animation and the effects of the four marks
void CSprayMember::State0() {
	this->state = 1;
	this->counter = 0;
	this->index = 0;
	this->column = 0;
	this->animation = this->file->entries[8];
	this->animation2 = NULL;
	this->frame13_MAYBE = 0.0f;
	this->frame6_MAYBE = 0.0f;
	this->frame = 0.0f;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			this->markEffects[i] = effects->CreateEffect(0x3B, NULL, NULL);
		}
		this->topEffect = effects->CreateEffect(0x3C, NULL, NULL);
	}
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000EC350
// Plays the indexed animation. At its end takes the next index and starts state 2.
void CSprayMember::State1() {
	this->flags &= ~0x2000000;
	if (addModOrClamp(this->animation, &this->frame, 0.5f * g_step, TRUE)) {
		this->state = 2;
		if (this->index != 3) {
			this->index++;
		} else {
			this->index = 0;
		}
		this->animation = this->file->entries[12 + this->index];
		this->frame = 0.0f;
		this->animation2 = this->file->entries[2];
		this->frame2 = 0.0f;
		this->column = 0;
	}
}

// Address: 0x000EC3E0
// At the end of the second animation starts the third, with the spray's pieces and sound at the model
void CSprayMember::State2() {
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (addModOrClamp(this->animation2, &this->frame2, 0.5f * g_step, TRUE)) {
		this->state = 3;
		this->animation2 = this->file->entries[3];
		this->frame2 = 0.0f;
		PushMatrix();
		this->model->Animate(this->pose, 0.0f);
		this->model->LoadMeshMatrix(0);
		D3DVECTOR place;
		TransformVertex(&place.x, &g_sprayStartOffset.x);
		PopMatrix();
		SpawnPieces(&place, this->column, this->index);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			effects->CreateEffect(0x3D, &place, NULL);
		}
		this->owner->RunCallback(0x32, &place);
		if (++this->column > 2) {
			this->column = 0;
		}
	}
}

// Address: 0x000EC500
// Plays both animations. State 4 follows at the end of the second.
void CSprayMember::State3() {
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (addModOrClamp(this->animation2, &this->frame2, 0.5f * g_step, TRUE)) {
		this->state = 4;
		this->animation2 = NULL;
		this->frame2 = 0.0f;
		this->counter = 0;
	}
}

// Address: 0x000EC570
// Waits. Flag 0x2000000 starts state 1. After 480 frames, the end of the animation starts state 2.
void CSprayMember::State4() {
	addModOrClamp(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (g_frame) {
		this->counter++;
	}
	if (this->counter > 0x1E0) {
		if ((float)this->animation->frames - 1.0f <= this->frame) {
			this->state = 2;
			this->animation2 = this->file->entries[2];
			this->frame2 = 0.0f;
			this->owner->RunCallback(0x31, &this->position);
		}
	} else if (this->flags & 0x2000000) {
		this->state = 1;
		this->animation = this->file->entries[8 + this->index];
		this->frame = 0.0f;
		this->flags &= ~0x2000000;
	}
}

// Address: 0x000EC650
// After a second hides the object, takes the last model and releases the effects and sounds
void CSprayMember::State5() {
	if (g_frame && ++this->counter > 0x3C) {
		this->state = 6;
		this->flags |= 0x2000;
		this->RemoveFromPath();
		this->model = this->models[6];
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
		if (effects != NULL) {
			for (int i = 0; i < 4; i++) {
				effects->DeleteEffect(this->markEffects[i]);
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
void CSprayMember::PoseAnimations() {
	PoseTree(this->models[0]->meshes, this->pose, 0, this->animation, this->frame, this->file->entries[6], this->frame6_MAYBE);
	if (this->animation2 != NULL) {
		PoseTree(this->models[0]->meshes, this->pose, 0, this->pose, 0, this->animation2, this->frame2);
	}
	if (!(this->flags & 0x4000000)) {
		addModOrClamp(this->file->entries[6], &this->frame6_MAYBE, 0.5f * g_step, FALSE);
		addModOrClamp(this->file->entries[0x13], &this->frame13_MAYBE, 0.5f * g_step, FALSE);
	}
}

// Address: 0x000EC7E0
// Queues the collision object, the contact queries and the four bodies at the marks
void CSprayMember::QueueCollision() {
	PushMatrix();
	g_collisionManager.MoveObjectCollision(this->collision, this->pose, 0.0f);
	g_collisionManager.registerObjectCollisions(&this->entry);
	this->PlaceRails(this->model);
	for (UINT i = 0; i < 4; i++) {
		if (!(this->flags & 0x4000000)) {
			this->model->LoadMeshMatrix(g_markNodes[i]);
			TransformVertex(&this->marks[i].x, &g_markQueryOffsets[i].x);
			g_collisionManager.makeAABB(&this->queries[i].bounds, (D3DVECTOR *)&this->marks[i], 1, this->marks[i].w);
			// contacts are checked once a frame (UpdateKinds)
			if (g_frame) {
				g_collisionManager.addQuery(&this->queries[i], this->m_ActID);
			}
			SetTranslateTransformedCoord(&g_bodyOffsets[i].x);
			g_collisionManager.setupSphereCollider(this->bodies[i].collider, &g_sprayMemberSphere);
			g_collisionManager.addColliderSphereQuery(&this->bodies[i]);
		}
	}
	PopMatrix();
}

// Address: 0x000EC910
// Checks each mark for contacts. The kind becomes 0 or 1 when it touches something, 2 or 3 when it doesn't.
void CSprayMember::UpdateKinds() {
	for (int i = 0; i < 4; i++) {
		SegmentHits contacts;
		if ((this->queries[i].results.stageResultCnt > 0 || this->queries[i].results.objectResultCnt > 0)
			&& g_collisionManager.TraceSphere(&this->queries[i].results, (D3DVECTOR *)&this->marks[i], this->marks[i].w, &contacts, 0xFFFF, -1)) {
			this->kinds[i] = (1 < this->kinds[i]);
		} else {
			this->kinds[i] = (this->kinds[i] < 2) + 2;
		}
	}
}

// Address: 0x000EC990
// Moves the effects and sounds with the four marks. Kinds 0 and 1 spray, 2 and 3 don't. 1 and 3 mark the change.
void CSprayMember::FollowMarks() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects == NULL) {
		return;
	}
	if (!g_frame) {
		// between frames, active sprays only follow their marks. Starts, stops and sounds happen on the frame.
		PushMatrix();
		for (int i = 0; i < 4; i++) {
			if (this->kinds[i] == 0) {
				effects->SetDirection(this->markEffects[i], (D3DVECTOR *)&this->marks[i]);
			}
		}
		D3DVECTOR place = { 0.0f, 44.2253f, 6.3819f };
		this->model->LoadMeshMatrix(0);
		TransformVertex(&place.x, &place.x);
		effects->SetDirection(this->topEffect, &place);
		PopMatrix();
		return;
	}
	PushMatrix();
	for (int i = 0; i < 4; i++) {
		switch (this->kinds[i]) {
		case 1:
			effects->CreateEffect(0x3A, (D3DVECTOR *)&this->marks[i], NULL);
			effects->RestartEffect(this->markEffects[i], 0);
			if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
				this->owner->StopSoundHandle(&this->sounds[i]);
			}
			this->sounds[i] = this->owner->RunCallback(0x2F, (D3DVECTOR *)&this->marks[i]);
		case 0:
			effects->SetDirection(this->markEffects[i], (D3DVECTOR *)&this->marks[i]);
			break;
		case 3:
			effects->RestartEffect(this->markEffects[i], 1);
			if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
				this->owner->StopSoundHandle(&this->sounds[i]);
			}
			this->sounds[i] = this->owner->RunCallback(0x2E, (D3DVECTOR *)&this->marks[i]);
		case 2:
			if (this->owner->IsSoundHandlePlaying(this->sounds[i])) {
				this->owner->PlaySoundAt(this->sounds[i], (D3DVECTOR *)&this->marks[i]);
			}
			break;
		}
		if (this->owner->IsSoundHandlePlaying(this->sounds[4 + i])) {
			this->owner->PlaySoundAt(this->sounds[4 + i], (D3DVECTOR *)&this->marks[i]);
		} else {
			this->sounds[4 + i] = this->owner->RunCallback(0x30, (D3DVECTOR *)&this->marks[i]);
		}
	}
	D3DVECTOR top = { 0.0f, 44.2253f, 6.3819f };
	this->model->LoadMeshMatrix(0);
	TransformVertex(&top.x, &top.x);
	effects->SetDirection(this->topEffect, &top);
	PopMatrix();
}
