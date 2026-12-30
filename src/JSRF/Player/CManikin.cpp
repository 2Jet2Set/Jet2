/* A mission object's mannequin: states, animations, three collision probes, a sphere collider and a tag */

#include "CManikin.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00218BD0
static TagMarkSource g_manikinTagMark = {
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
	{ 0.0f, 24.067516f, 0.0f },
	{ 0.0f, 14.110692f, 0.0f }
};

// Address: 0x00218C78
static TagData g_manikinTag = {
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
	{ 0.0f, 24.067516f, 0.0f },
	&g_manikinTagMark, 1,
	(eTAGTYPE)0, 0, NULL, NULL, NULL
};

// Address: 0x00218D30
static ColliderSpherePart g_manikinSphereParts[2] = {
	{ { { 0.0f, 14.0f, 0.0f }, 4.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_MANIKIN, eENEMY_MANIKIN },
	{ { { 0.0f, 4.0f, 0.0f }, 4.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_MANIKIN, eENEMY_MANIKIN }
};
// Address: 0x00218D78
static ColliderSphere g_manikinSphere = { g_manikinSphereParts, 2, { { 0.0f, 9.0f, 0.0f }, 9.0f } };

// Address: 0x000E5450
// Slot 2: draws the model and the tag
void CManikin::Draw(unsigned phase) {
	if (phase == eDRAWPHASE_OPAQUE1) {
		TranslateCoord(&this->owner->position);
		RotateY(this->heading + 0x8000);
		this->model->layerAlpha[0] = this->tagFraction;
		this->model->layerV[0] = this->tagOffset;
		this->model->stage1VOffset = this->light;
		this->model->Draw(this->clip, this->frame);
		g_missionGeometry->UpdatePointSprite(this->point);
		if (!(this->owner->flags & eOBJECTFLAG_BEATEN) && (this->owner->flags & FLAG_LIES)) {
			g_missionGeometry->DrawTagMarker(this->tag);
		}
	}
}

// Address: 0x000E54F0
// State 0: puts the mission object at its place and heading and measures the light there
void CManikin::Place() {
	D3DVECTOR direction;
	this->owner->flags = 0;
	this->position = this->owner->home;
	this->owner->position = this->owner->home;
	this->owner->verticalSpeed = 0.0f;
	this->owner->speed = 0.0f;
	this->counter = 0;
	this->state = STATE_STAND;
	direction.x = 0.0f;
	direction.y = 0.0f;
	direction.z = -1.0f;
	PushIdentityMatrix();
	RotateCoord(&this->owner->angles.x, 0);
	TransformNormal(&direction, &direction);
	PopMatrix();
	g_missionGeometry->TurnTowards(&this->owner->angles.x, &direction, 0x8000);
	this->owner->angles.z = 0;
	this->owner->angles.x = 0;
	this->heading = this->owner->angles.y;
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000E55D0
void CManikin::LieAhead() {
	if (!g_frame) {
		return;
	}
	this->counter++;
	if (this->counter > 0xF0) {
		this->phase = eANIMATIONPHASE_START;
		this->counter = 0;
		this->state = STATE_GET_UP_AHEAD;
		this->animation = ANIMATION_GET_UP_AHEAD;
		this->owner->flags &= ~(FLAG_STILL | FLAG_KNOCKED);
	}
}

// Address: 0x000E5610
void CManikin::LieBehind() {
	if (!g_frame) {
		return;
	}
	this->counter++;
	if (this->counter > 0xF0) {
		this->phase = eANIMATIONPHASE_START;
		this->counter = 0;
		this->state = STATE_GET_UP_BEHIND;
		this->animation = ANIMATION_GET_UP_BEHIND;
		this->owner->flags &= ~(FLAG_STILL | FLAG_KNOCKED);
	}
}

// Address: 0x000E5650
void CManikin::LandBehind() {
	if (this->phase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_BEHIND;
		this->counter = 0;
	}
}

// Address: 0x000E5670
void CManikin::LandAhead() {
	if (this->phase == eANIMATIONPHASE_OVER) {
		this->state = STATE_LIE_AHEAD;
		this->counter = 0;
	}
}

// Address: 0x000E5690
// Animation 0: loops the clip at 0.5 a frame
void CManikin::PlayStand() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[0];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, FALSE);
}

// Address: 0x000E56D0
// Animations 1 to 12: play a clip of the table once at 0.5 a frame
void CManikin::PlayKnockAheadSlow() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[6];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5720
void CManikin::PlayKnockAheadFast() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[7];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5770
void CManikin::PlayLandAhead() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[8];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E57C0
void CManikin::PlayGetUpAhead() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[2];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5810
void CManikin::PlayKnockBehindSlow() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[3];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5860
void CManikin::PlayKnockBehindFast() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[4];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E58B0
void CManikin::PlayLandBehind() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[5];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5900
void CManikin::PlayGetUpBehind() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[1];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5950
void CManikin::PlayKnockSideBehind() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[9];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E59A0
void CManikin::PlayLandSideBehind() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[10];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E59F0
void CManikin::PlayKnockSideAhead() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[11];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5A40
void CManikin::PlayLandSideAhead() {
	if (this->phase == eANIMATIONPHASE_START) {
		this->clip = this->animations[12];
		this->frame = 0.0f;
		this->phase = eANIMATIONPHASE_PLAYS;
		return;
	}
	if (AdvanceMotionFrame(this->clip, &this->frame, 0.5f * g_step, TRUE)) {
		this->phase = eANIMATIONPHASE_OVER;
	}
}

// Address: 0x000E5A90
// Hit from ahead. State 2 below 1.1574074, state 3 above. Only 3 happens, since the caller needs a speed above
// 1.3888888.
void CManikin::StartKnockAhead(ColliderResult * hit) {
	int angles[3];
	if (this->owner->speed < 1.1574074f) {
		this->owner->speed = this->owner->speed * 0.7f;
		this->owner->verticalSpeed = 0.9259259f;
		this->state = STATE_KNOCK_AHEAD_SLOW;
		this->animation = ANIMATION_KNOCK_AHEAD_SLOW;
	} else {
		this->owner->speed = this->owner->speed * 0.8f;
		this->owner->verticalSpeed = 1.3888888f;
		this->state = STATE_KNOCK_AHEAD_FAST;
		this->animation = ANIMATION_KNOCK_AHEAD_FAST;
	}
	this->phase = eANIMATIONPHASE_START;
	g_missionGeometry->TurnTowards(angles, &this->velocity, 0x8000);
	this->angle = angles[1];
}

// Address: 0x000E5B20
void CManikin::StartKnockBehind(ColliderResult * hit) {
	int angles[3];
	D3DVECTOR inverse;
	if (this->owner->speed < 1.1574074f) {
		this->owner->speed = this->owner->speed * 0.7f;
		this->owner->verticalSpeed = 0.9259259f;
		this->state = STATE_KNOCK_BEHIND_SLOW;
		this->animation = ANIMATION_KNOCK_BEHIND_SLOW;
	} else {
		this->owner->speed = this->owner->speed * 0.8f;
		this->owner->verticalSpeed = 1.3888888f;
		this->state = STATE_KNOCK_BEHIND_FAST;
		this->animation = ANIMATION_KNOCK_BEHIND_FAST;
	}
	this->phase = eANIMATIONPHASE_START;
	vNegate(&inverse, &this->velocity);
	g_missionGeometry->TurnTowards(angles, &inverse, 0x8000);
	this->angle = angles[1];
}

// Address: 0x000E5BC0
void CManikin::StartKnockSideBehind(ColliderResult * hit) {
	int angles[3];
	D3DVECTOR inverse;
	if (this->owner->speed < 1.1574074f) {
		this->owner->speed = this->owner->speed * 0.7f;
		this->owner->verticalSpeed = 0.9259259f;
	} else {
		this->owner->speed = this->owner->speed * 0.8f;
		this->owner->verticalSpeed = 1.3888888f;
	}
	this->state = STATE_KNOCK_SIDE_BEHIND;
	this->animation = ANIMATION_KNOCK_SIDE_BEHIND;
	this->phase = eANIMATIONPHASE_START;
	vNegate(&inverse, &this->velocity);
	g_missionGeometry->TurnTowards(angles, &inverse, 0x8000);
	this->angle = angles[1];
}

// Address: 0x000E5C50
void CManikin::StartKnockSideAhead(ColliderResult * hit) {
	int angles[3];
	if (this->owner->speed < 1.1574074f) {
		this->owner->speed = this->owner->speed * 0.7f;
		this->owner->verticalSpeed = 0.9259259f;
	} else {
		this->owner->speed = this->owner->speed * 0.8f;
		this->owner->verticalSpeed = 1.3888888f;
	}
	this->state = STATE_KNOCK_SIDE_AHEAD;
	this->animation = ANIMATION_KNOCK_SIDE_AHEAD;
	this->phase = eANIMATIONPHASE_START;
	g_missionGeometry->TurnTowards(angles, &this->velocity, 0x8000);
	this->angle = angles[1];
}

// Address: 0x000E5CD0
// Queues the three probes (at the model's nodes 0 and 1 and above the head) and the sphere
void CManikin::QueueQueries() {
	UINT flags = this->owner->flags;
	if (!(flags & FLAG_STILL) && (this->owner->speed != 0.0f || this->owner->verticalSpeed != 0.0f || this->distance != 0.0f || (flags & eOBJECTFLAG_INAIR))) {
		D3DVECTOR offset;
		offset.x = 0.0f;
		offset.y = 3.5f;
		offset.z = 0.0f;
		PushMatrix();
		this->model->LoadMeshMatrix(0);
		TransformVertex(&this->probes[0], &offset);
		g_collisionManager.makeAABB(&this->queries[0].bounds, &this->probes[0], 1, 3.5f);
		g_collisionManager.addQuery(&this->queries[0], -1);
		this->model->LoadMeshMatrix(1);
		TransformVertex(&this->probes[1], NULL);
		g_collisionManager.makeAABB(&this->queries[1].bounds, &this->probes[1], 1, 3.5f);
		g_collisionManager.addQuery(&this->queries[1], -1);
		offset.y = 5.0f;
		TransformVertex(&this->probes[2], &offset);
		PopMatrix();
		g_collisionManager.makeAABB(&this->queries[2].bounds, &this->probes[2], 1, 3.5f);
		g_collisionManager.addQuery(&this->queries[2], -1);
	} else {
		memset(&this->queries[0].results, 0, sizeof(CollisionQueryResults));
		memset(&this->queries[1].results, 0, sizeof(CollisionQueryResults));
		memset(&this->queries[2].results, 0, sizeof(CollisionQueryResults));
	}
	if (!(this->owner->flags & FLAG_KNOCKED) && this->owner->playerDistance < 100.0f) {
		g_collisionManager.TransformSphereCollider(this->body.collider, &g_manikinSphere);
		g_collisionManager.addColliderSphereQuery(&this->body);
		return;
	}
	this->body.results = NULL;
}

// Address: 0x000E5EA0
// Moves the object out of a probe's contacts by their mean offset. The original never steps the object contact
// pointer, so the first one counts for all of them.
BOOL CManikin::PushOutOfContacts(CollisionQuery * query, D3DVECTOR * position) {
	BOOL result = FALSE;
	SegmentHits contacts;
	D3DVECTOR sum;
	if (g_collisionManager.TraceSphere(&query->results, position, 3.5f, &contacts, eSURFACEMASK_ALL, -1)) {
		UINT i;
		sum.x = 0.0f;
		sum.y = 0.0f;
		sum.z = 0.0f;
		SegmentStageHit * stage = contacts.stage;
		for (i = 0; i < contacts.stageCnt; i++, stage++) {
			vAdd(&sum, &stage->offset);
			if (stage->flags & (eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_SLIDE | eSURFACE_ENEMYFLOOR | eSURFACE_THROWSUP)) {
				result = TRUE;
				if (this->owner->flags & FLAG_KNOCKED) {
					this->position.y = stage->point.y;
				}
			}
		}
		SegmentObjectHit * object = contacts.object;
		for (i = 0; i < contacts.objectCnt; i++) {   // a defect: object is never stepped, so the first counts for all
			vAdd(&sum, &object->offset);
			if (object->flags & (eSURFACE_FLOOR | eSURFACE_FLOOR2 | eSURFACE_SLIDE | eSURFACE_ENEMYFLOOR | eSURFACE_THROWSUP)) {
				result = TRUE;
				if (this->owner->flags & FLAG_KNOCKED) {
					this->position.y = object->point.y;
				}
			}
		}
		vProd(&sum, &sum, 1.0f / (float)(contacts.stageCnt + contacts.objectCnt));
		vAdd(&this->position, &sum);
	}
	return result;
}

// Address: 0x000E6820
// Adds a CManikin to a mission object, at the record's place and angles
void __cdecl MakeManikin(CMissionObject * object, MissionRecord * record) {
	CManikin * machine = new CManikin(object);
	object->m_ActFlag = (eACTFLAG)(object->m_ActFlag | eACTFLAG_OPAQUE1);
	machine->owner = object;
	object->walker = machine;
	object->firstMember = NULL;
	MissionRecordData * data = record->data;
	object->home = data->position;
	object->position = data->position;
	object->angles = data->targetAngles;
}

// Address: 0x000E5FF0
CManikin::CManikin(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_MANIKIN, 0, 0);
	this->model = (CLayeredModel *)file->models[0];
	this->animations = file->animations;
	this->clip = this->animations[0];
	this->frame = 0.0f;
	this->distance = 0.0f;
	this->state = STATE_PLACE;
	this->animation = ANIMATION_STAND;
	this->phase = eANIMATIONPHASE_START;
	memset(this->queries, 0, sizeof(this->queries));
	this->queries[0].mask = eSURFACEMASK_ALL & ~(eSURFACE_NOSTANDING | eSURFACE_RAILS);
	this->queries[1].mask = eSURFACEMASK_ALL & ~(eSURFACE_NOSTANDING | eSURFACE_RAILS);
	this->queries[2].mask = eSURFACEMASK_ALL & ~(eSURFACE_NOSTANDING | eSURFACE_RAILS);
	this->body.collider = g_collisionManager.createColliderSphere(&g_manikinSphere);
	this->body.mask1 = 1 << eCOLLIDERTYPE_MANIKIN;
	this->body.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
	this->body.results = NULL;
	this->tag = g_lpTagManager.AddTag(&g_manikinTag, -1, -1, TRUE, 0.1f, eTAGTARGET_ENEMY, owner->m_ActID, -1);
	g_lpTagManager.SetTagActive(this->tag, FALSE);
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
	this->point = g_pointRegistry.AddPoint(ePOINTTYPE_ENEMY, FALSE, -1, -1);
}

// Address: 0x000E6900
// Slot 1: moves the object out of the stage and finds its tag again
void CManikin::LateUpdate() {
	D3DVECTOR offset;
	this->ResolveProbes();
	vDiff(&offset, &this->position, &this->owner->position);
	this->distance = vNorm(&offset);
	// points and tags are registered once per 60 Hz frame
	if (!g_frame) {
		return;
	}
	AddMapObject(this->owner->kind, &this->owner->position);
	if (g_missionGeometry->CheckTagPainted(&this->tag, &this->tagOffset, &this->tagFraction)) {
		this->owner->flags |= eOBJECTFLAG_BEATEN;
	}
}

// Address: 0x000E6980
void CManikin::Stand() {
	this->position.y += this->owner->verticalSpeed * g_step;
	this->ReactToContact();
}

// Address: 0x000E69A0
void CManikin::GetUp() {
	this->position.y += this->owner->verticalSpeed * g_step;
	if (this->phase == eANIMATIONPHASE_OVER) {
		this->animation = ANIMATION_STAND;
		this->phase = eANIMATIONPHASE_START;
		this->state = STATE_STAND;
		this->owner->flags &= ~FLAG_LIES;
	}
	this->ReactToContact();
}

// Address: 0x00218D90
ManikinState g_manikinStateList[16] = {
	&CManikin::Place, &CManikin::Stand, &CManikin::KnockAheadSlow, &CManikin::KnockAheadFast,
	&CManikin::LandAhead, &CManikin::LieAhead, &CManikin::GetUp, &CManikin::KnockBehindSlow,
	&CManikin::KnockBehindFast, &CManikin::LandBehind, &CManikin::LieBehind, &CManikin::GetUp,
	&CManikin::KnockSideBehind, &CManikin::LandBehind, &CManikin::KnockSideAhead, &CManikin::LandAhead
};

// Address: 0x00218DD0
ManikinState g_manikinAnimationStates[13] = {
	&CManikin::PlayStand, &CManikin::PlayKnockAheadSlow, &CManikin::PlayKnockAheadFast, &CManikin::PlayLandAhead,
	&CManikin::PlayGetUpAhead, &CManikin::PlayKnockBehindSlow, &CManikin::PlayKnockBehindFast, &CManikin::PlayLandBehind,
	&CManikin::PlayGetUpBehind, &CManikin::PlayKnockSideBehind, &CManikin::PlayLandSideBehind, &CManikin::PlayKnockSideAhead,
	&CManikin::PlayLandSideAhead
};

// Address: 0x000E6100
CManikin::~CManikin() {
	if (this->point != -1) {
		g_pointRegistry.RemovePoint(this->point);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->body.collider != NULL) {
		g_collisionManager.freeCollider(this->body.collider);
	}
}

// Address: 0x000E6180
// Slot 0: runs the state and the animation, poses the model and shows the tag while the player is near
void CManikin::Update() {
	D3DVECTOR place;
	this->owner->position = this->position;
	this->heading = this->owner->angles.y;
	(this->*g_manikinStateList[this->state])();
	(this->*g_manikinAnimationStates[this->animation])();
	PushIdentityMatrix();
	TranslateCoord(&this->position);
	RotateY(this->owner->angles.y + 0x8000);
	this->model->Animate(this->clip, this->frame);
	this->QueueQueries();
	PopMatrix();
	PushMatrix();
	TranslateCoord(&this->owner->position);
	RotateY(this->heading + 0x8000);
	this->model->Animate(this->clip, this->frame);
	if (g_frame) {
		if ((this->owner->flags & FLAG_LIES) && this->tag != -1) {
			g_lpTagManager.SetTagActive(this->tag, TRUE);
			g_missionGeometry->RefreshTagPosition(this->tag);
		} else {
			g_lpTagManager.SetTagActive(this->tag, FALSE);
		}
		this->model->LoadMeshMatrix(1);
		TransformVertex(&place, NULL);
		g_pointRegistry.SetPointPosition(this->point, &place);
	}
	PopMatrix();
}

// Address: 0x000E62B0
void CManikin::KnockAheadSlow() {
	this->position.x += this->velocity.x * this->owner->speed * g_step;
	this->position.y += this->owner->verticalSpeed * g_step;
	this->position.z += this->velocity.z * this->owner->speed * g_step;
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, this->angle, TickWhole(TickRest(this, 0), 0x444));
	if (this->phase == eANIMATIONPHASE_OVER) {
		this->counter = 0;
		this->state = STATE_LIE_AHEAD;
		this->owner->speed = 0.0f;
		this->owner->flags |= FLAG_STILL | FLAG_LIES;
	}
}

// Address: 0x000E6320
void CManikin::KnockAheadFast() {
	this->position.x += this->velocity.x * this->owner->speed * g_step;
	this->position.y += this->owner->verticalSpeed * g_step;
	this->position.z += this->velocity.z * this->owner->speed * g_step;
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, this->angle, TickWhole(TickRest(this, 0), 0x444));
	if (this->phase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_AHEAD;
		this->animation = ANIMATION_LAND_AHEAD;
		this->phase = eANIMATIONPHASE_START;
		this->owner->speed = 0.0f;
		this->owner->flags |= FLAG_STILL | FLAG_LIES;
	}
}

// Address: 0x000E63A0
void CManikin::KnockBehindSlow() {
	this->position.x += this->velocity.x * this->owner->speed * g_step;
	this->position.y += this->owner->verticalSpeed * g_step;
	this->position.z += this->velocity.z * this->owner->speed * g_step;
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, this->angle, TickWhole(TickRest(this, 0), 0x444));
	if (this->phase == eANIMATIONPHASE_OVER) {
		this->counter = 0;
		this->state = STATE_LIE_BEHIND;
		this->owner->speed = 0.0f;
		this->owner->flags |= FLAG_STILL | FLAG_LIES;
	}
}

// Address: 0x000E6410
void CManikin::KnockBehindFast() {
	this->position.x += this->velocity.x * this->owner->speed * g_step;
	this->position.y += this->owner->verticalSpeed * g_step;
	this->position.z += this->velocity.z * this->owner->speed * g_step;
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, this->angle, TickWhole(TickRest(this, 0), 0x444));
	if (this->phase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_BEHIND;
		this->animation = ANIMATION_LAND_BEHIND;
		this->phase = eANIMATIONPHASE_START;
		this->owner->speed = 0.0f;
		this->owner->flags |= FLAG_STILL | FLAG_LIES;
	}
}

// Address: 0x000E6490
void CManikin::KnockSideBehind() {
	this->position.x += this->velocity.x * this->owner->speed * g_step;
	this->position.y += this->owner->verticalSpeed * g_step;
	this->position.z += this->velocity.z * this->owner->speed * g_step;
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, this->angle, TickWhole(TickRest(this, 0), 0x444));
	if (this->phase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_SIDE_BEHIND;
		this->animation = ANIMATION_LAND_SIDE_BEHIND;
		this->phase = eANIMATIONPHASE_START;
		this->owner->speed = 0.0f;
		this->owner->flags |= FLAG_STILL | FLAG_LIES;
	}
}

// Address: 0x000E6510
void CManikin::KnockSideAhead() {
	this->position.x += this->velocity.x * this->owner->speed * g_step;
	this->position.y += this->owner->verticalSpeed * g_step;
	this->position.z += this->velocity.z * this->owner->speed * g_step;
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, this->angle, TickWhole(TickRest(this, 0), 0x444));
	if (this->phase == eANIMATIONPHASE_OVER && !(this->owner->flags & eOBJECTFLAG_INAIR)) {
		this->state = STATE_LAND_SIDE_AHEAD;
		this->animation = ANIMATION_LAND_SIDE_AHEAD;
		this->phase = eANIMATIONPHASE_START;
		this->owner->speed = 0.0f;
		this->owner->flags |= FLAG_STILL | FLAG_LIES;
	}
}

// Address: 0x000E6590
// Slides the velocity along the sphere's first contact with otherType 0. The angle to the object's heading picks the
// state.
void CManikin::ReactToContact() {
	ColliderResult * hit = this->body.results;
	while (hit != NULL) {
		if (hit->otherType == eCOLLIDERTYPE_PLAYER) {
			break;
		}
		hit = hit->next;
	}
	if (hit == NULL) {
		return;
	}
	g_missionGeometry->ReflectContact(&this->velocity, hit, 0.0f, 1.0f);
	BOOL slide = TRUE;
	float speed;
	D3DVECTOR forward;
	D3DVECTOR cross;
	if (this->velocity.x != 0.0f || this->velocity.z != 0.0f) {
		this->velocity.y = 0.0f;
		vNormalized(&this->velocity, &this->velocity);
		speed = g_missionPlayer->playerSpeed;
		if (speed > 1.3888888f) {
			slide = FALSE;
		}
	}
	if (slide) {
		vProd(&this->velocity, &hit->normal, -hit->depth);
		this->position.x += this->velocity.x;
		this->position.z += this->velocity.z;
	} else {
		g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &forward);
		float side = vDot(&this->velocity, &forward);
		this->owner->speed = speed;
		if (side > 0.7f) {
			this->StartKnockAhead(hit);
		} else if (side < -0.7f) {
			this->StartKnockBehind(hit);
		} else {
			vVecProd(&cross, &forward, &this->velocity);
			if (cross.y >= 0.0f) {
				this->StartKnockSideBehind(hit);
			} else {
				this->StartKnockSideAhead(hit);
			}
		}
		if (this->owner->speed > 1.6203704f) {
			this->owner->speed = 1.6203704f;
		}
		g_missionGeometry->NudgeDirection(&g_missionPlayer->moveVector, &this->velocity);
		this->owner->flags |= FLAG_KNOCKED;
		this->owner->flags &= ~FLAG_LIES;
	}
}

// Address: 0x000E6720
// Pushes the object out of what the probes touch, or lets it fall
void CManikin::ResolveProbes() {
	BOOL hit = FALSE;
	if (this->queries[0].results.stageResultCnt > 0 || this->queries[0].results.objectResultCnt > 0) {
		hit = this->PushOutOfContacts(&this->queries[0], &this->probes[0]);
	}
	if (this->queries[1].results.stageResultCnt > 0 || this->queries[1].results.objectResultCnt > 0) {
		hit |= this->PushOutOfContacts(&this->queries[1], &this->probes[1]);
	}
	if (this->queries[2].results.stageResultCnt > 0 || this->queries[2].results.objectResultCnt > 0) {
		hit |= this->PushOutOfContacts(&this->queries[2], &this->probes[2]);
	}
	if (hit) {
		if (!(this->owner->flags & FLAG_KNOCKED)) {
			this->owner->verticalSpeed = 0.0f;
		}
		this->owner->flags &= ~eOBJECTFLAG_INAIR;
	} else {
		this->owner->verticalSpeed -= 0.05f * g_step;
		if (this->owner->verticalSpeed < -1.3888888f) {
			this->owner->verticalSpeed = -1.3888888f;
		}
		this->owner->flags |= eOBJECTFLAG_INAIR;
	}
}
