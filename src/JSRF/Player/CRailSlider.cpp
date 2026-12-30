/* A model that slides along a rail of the stage. States: 0 starts the sound, 1 looks for a rail, 2 follows it, 3
bursts after the collider touched something, 4 deletes the action. */

#include <string.h>
#include "CRailSlider.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x0021B258
// Body collider: three spheres along z
static ColliderSpherePart g_railSliderBodyParts[3] = {
	{ { { 8.27f, 6.0f, 0.0f }, 7.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_OBJECT, eENEMY_TRAIN },
	{ { { 8.27f, 6.0f, 10.0f }, 7.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_OBJECT, eENEMY_TRAIN },
	{ { { 8.27f, 6.0f, 20.0f }, 7.0f }, { 0.0f, 0.0f, 0.0f }, eCOLLIDERTYPE_OBJECT, eENEMY_TRAIN }
};
// Address: 0x0021B2C4
ColliderSphere g_railSliderBody = { g_railSliderBodyParts, 3, { { 8.27f, 6.0f, 10.0f }, 15.0f } };

// Indexed by state (0x0021B2DC)
static void (CRailSlider::* g_railSliderStates[5])() = {
	&CRailSlider::Start,
	&CRailSlider::LookForRail,
	&CRailSlider::Slide,
	&CRailSlider::Burst,
	&CRailSlider::WaitForDelete
};

// Address: 0x000F3E60
CRailSlider::CRailSlider(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * position, D3DVECTOR * direction)
	: CActBase(lpParent, ActID, Flags) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_TRAIN, 0, 0);
	this->state = STATE_START;
	this->position = *position;
	this->target = *position;
	direction->y = 0.0f;
	vNormalized(&this->direction, direction);
	this->counter = 0;
	this->model = file->models[3];
	this->animation = file->animations[0x13];
	this->frame = 0.0f;
	memset(&this->railQuery, 0, sizeof(this->railQuery));
	this->railQuery.mask = eSURFACE_RAILS;
	this->body.collider = g_collisionManager.createColliderSphere(&g_railSliderBody);
	this->body.results = NULL;
	this->body.mask1 = 1 << eCOLLIDERTYPE_OBJECT;
	this->body.mask2 = 1 << eCOLLIDERTYPE_PLAYER;
}

// Address: 0x000F3F70
CRailSlider::~CRailSlider() {
	StopSound(this->sound);
	if (this->body.collider != NULL) {
		g_collisionManager.freeCollider(this->body.collider);
	}
}

// Address: 0x000F4460
// CRailSlider::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000F4480
void CRailSlider::Exec0Default() {
	TICK_EVERY(this);
	(this->*g_railSliderStates[this->state])();
	AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_step, FALSE);
	if (this->state < 3) {
		this->UpdateCollider();
		if (g_frame) {
			g_missionPlayer->MoveRequest(this->sound, &this->position);
		}
	}
}

// Address: 0x000F44E0
void CRailSlider::Exec1Default() {
	if (this->state < 3 && this->body.results != NULL) {
		this->StartBurst();
	}
}

inline void CRailSlider::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000F3FE0
void CRailSlider::DrawListDefault(unsigned phase) {
	if (phase == eDRAWPHASE_SORTED2) {
		if (this->state > 0) {
			TranslateCoord(&this->position);
			RotateY(this->angle + 0x8000);
			this->model->Draw(this->animation, this->frame);
		}
	} else {
		TranslateCoord(&this->position);
		D3DVECTOR place;
		TransformVertex(&place, NULL);
		this->m_fZ = place.z;
	}
}

// Address: 0x000F4050
void CRailSlider::DrawListFreezeCam(unsigned phase) {
	if (phase == eDRAWPHASE_SORTED2) {
		if (this->state > 0) {
			TranslateCoord(&this->position);
			RotateY(this->angle + 0x8000);
			this->model->Draw(this->animation, this->frame);
		}
		{ extern float g_drawStep; AdvanceMotionFrame(this->animation, &this->frame, 0.5f * g_drawStep, FALSE); }
	} else {
		TranslateCoord(&this->position);
		D3DVECTOR place;
		TransformVertex(&place, NULL);
		this->m_fZ = place.z;
	}
}

// Address: 0x000F4500
void CRailSlider::Start() {
	this->angle = ATan(this->direction.x, this->direction.z);
	this->SearchRail();
	this->state = STATE_LOOK_FOR_RAIL;
	this->sound = g_missionPlayer->RequestSound(eSFXFILE_E_TRAIN, 8, &this->position);
}

// State 1
// Address: 0x000F4680
void CRailSlider::LookForRail() {
	if (this->FindRail()) {
		this->FollowRail();
		this->state = STATE_SLIDE;
		this->railQuery.results.stageGrindPathResultCnt = 0;
	} else {
		this->SearchRail();
	}
}

// Address: 0x000F4540
void CRailSlider::Slide() {
	this->FollowRail();
	if (g_frame) {
		this->counter++;
		if (this->counter > 600) {
			this->StartBurst();
		}
	}
}

// The body is done: state 3 follows
inline void CRailSlider::StartBurst() {
	this->state = STATE_BURST;
}

// State 3: the body is done, a burst at the middle of the collider
// Address: 0x000F40E0
void CRailSlider::Burst() {
	MakeExplosion(NULL, &this->body.collider->parts[1].sphere.centre, eEXPLOSION_SMALL);
	this->state = STATE_WAIT_FOR_DELETE;
	this->counter = 0;
	StopSound(this->sound);
	g_missionPlayer->RequestSound(eSFXFILE_E_TRAIN, 9, &this->body.collider->parts[1].sphere.centre);
}

// State 4: gone after six calls
// Address: 0x000F4140
void CRailSlider::WaitForDelete() {
	if (!g_frame) {
		return;
	}
	this->counter++;
	if (this->counter > 5) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x000F4170
void CRailSlider::UpdateCollider() {
	PushMatrix();
	TranslateCoord(&this->position);
	RotateY(this->angle + 0x8000);
	g_collisionManager.TransformSphereCollider(this->body.collider, &g_railSliderBody);
	g_collisionManager.addColliderSphereQuery(&this->body);
	PopMatrix();
}

// Moves the target by the direction and queues the query for the stage
// around the segment between the position and the target (ten above and below)
// Address: 0x000F41C0
void CRailSlider::SearchRail() {
	float speed = 2.7777777f - g_missionPlayer->playerSpeed;
	if (speed < 0.46296296f) {
		speed = 0.46296296f;
	}
	vAddProd(&this->target, &this->direction, speed * g_step);
	D3DVECTOR segment[2];
	segment[0] = this->position;
	segment[0].y += 10.0f;
	segment[1] = this->target;
	segment[1].y -= 10.0f;
	g_collisionManager.PointsBounds(&this->railQuery.bounds, segment, 2);
	g_collisionManager.addQuery(&this->railQuery, -1);
}

// Looks for a rail of the stage under the segment from the position to the
// target; the nearest becomes the rail to follow (a rail record is a walker)
// Address: 0x000F4570
// Takes the nearest rail between the position and the target as the one to follow
BOOL CRailSlider::FindRail() {
	if (this->railQuery.results.stageGrindPathResultCnt > 0) {
		D3DVECTOR segment[2];
		GrindPathHits hits;
		segment[0] = this->position;
		segment[0].y += 10.0f;
		segment[1] = this->target;
		segment[1].y -= 10.0f;
		if (g_collisionManager.FindRails(&this->railQuery.results, &segment[0], &segment[1], 0.8f, &hits, NULL, NULL, 0x3F, -1) && hits.stageCnt > 0) {
			GrindPathHit * nearest = this->NearestPathHit(&hits);
			memcpy(&this->rail, nearest, sizeof(this->rail));
			this->position = nearest->point;
			this->target = nearest->point;
			return TRUE;
		}
	}
	this->position = this->target;
	return FALSE;
}

// Moves along the rail: the position of the last call becomes the old one, the
// walker (a rail record, see FindRail) advances by a speed that falls as the
// player runs faster, and the direction of travel gives the angle: a second walk
// of the copy in the other direction ends behind the first one.
// Address: 0x000F4280
void CRailSlider::FollowRail() {
	float speed = 2.7777777f - g_missionPlayer->playerSpeed;
	if (speed < 0.46296296f) {
		speed = 0.46296296f;
	}
	this->position = this->target;
	if (g_missionGeometry->WalkPath(&this->rail, speed * g_step, &this->direction)) {
		this->state = STATE_LOOK_FOR_RAIL;
	}
	this->target = this->rail.position;
	RailWalker behind = this->rail;
	behind.backwards = behind.backwards == 0;
	D3DVECTOR step;
	g_missionGeometry->WalkPath(&behind, 15.0f, &step);
	vDiff(&step, &this->target, &behind.position);
	if (step.x != 0.0f || step.z != 0.0f) {
		this->angle = ATan(step.x, step.z);
	}
}

// The record nearest to the segment
// Address: 0x000F4390
GrindPathHit * CRailSlider::NearestPathHit(GrindPathHits * hits) {
	GrindPathHit * hit = hits->stage;
	UINT n = hits->stageCnt;
	float best = hit->distance;
	GrindPathHit * nearest = hit;
	for (; n > 0; n--) {
		if (hit->distance < best) {
			best = hit->distance;
			nearest = hit;
		}
		hit++;
	}
	return nearest;
}

// Address: 0x000F43D0
void __cdecl MakeRailSlider(D3DVECTOR * position, D3DVECTOR * direction) {
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	int id = g_lpActMan->GetFreeActionID(eACTID_EFFECT_MIN, eACTID_EFFECT_MAX);
	if (id >= 0) {
		new CRailSlider(mission, (eACTID)id, eACTFLAG_SORTED2, position, direction);
	}
}
