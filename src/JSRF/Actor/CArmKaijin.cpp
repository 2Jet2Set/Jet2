/* CArmKaijin: the mission object component that walks along a trail (vtable 0x001CE450, 0x1000 bytes) */

#include <string.h>
#include "CArmKaijin.hpp"
#include "../Files/Files.hpp"
#include "../Core/TickRate.hpp"

// Contacts from the last collider test, kept for the next tick (CHayashi.cpp)
ColliderResult * KeepContacts(const void * owner, ColliderResult * list);
void ForgetContacts(const void * owner);

// This tick's share of a frame's fall. The speed drops during the frame, so the ticks add up to the frame's move.
static float FallStep(CMissionObject * owner) {
	if (owner->flags & 0x80) {
		return (owner->verticalSpeed + 0.055555556f * (1.0f - g_step) * 0.5f) * g_step;
	}
	return owner->verticalSpeed * g_step;
}

// Between frames, interpolate toward the next trail point
static void WalkBetweenPoints(CArmKaijin * walker, UINT end) {
	float * part = TickRest(walker, 162);
	*part += g_step;
	UINT next = walker->walkIndex + 1;
	if (next < end && *part < 1.0f) {
		D3DVECTOR way;
		vDiff(&way, &walker->points[next], &walker->points[walker->walkIndex]);
		walker->position = walker->points[walker->walkIndex];
		vAddProd(&walker->position, &way, *part);
	}
}

// The component's tag (0x216830) and the marks it points at
extern TagData g_armKaijinTag;
extern float g_armKaijinMark[42];

extern ColliderSphere g_armKaijinBodySphere;
extern ColliderSphere g_armKaijinFootSphere;
extern D3DVECTOR4 g_armKaijinOrigin;
extern D3DVECTOR g_armKaijinDown;
extern D3DVECTOR g_armKaijinSide;
extern D3DVECTOR g_effectPoints[3];
extern GrindPathNode g_railStartNode;
// Address: 0x000D1440
// Events 8 and 10 pick a random sound from a few
int __cdecl PlayArmKaijinSound(int event, D3DVECTOR * position) {
	int group = g_missionGeometry->GetSoundGroup(0xB);
	int id;
	switch (event) {
	case 8:
		id = (int)(g_missionPlayer->random->get() * 2.0f);
		break;
	case 10:
		id = 2 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 12:
		id = 4;
		break;
	case 14:
		id = 5;
		break;
	case 15:
		id = 6;
		break;
	case 16:
		id = 9 - (int)(g_missionPlayer->random->get() * -2.0f);
		break;
	case 17:
		id = 0xB;
		break;
	case 38:
		id = 0xC;
		break;
	case 39:
		id = 0xD;
		break;
	default:
		id = -1;
		break;
	}
	if (id != -1) {
		return g_missionPlayer->RequestSound(group, id, position);
	}
	return -1;
}

// Address: 0x000D15D0
// State 0: takes the owner's position and rotation and starts the walk
void CArmKaijin::PlaceAtStart() {
	D3DVECTOR * start = &this->owner->home;
	this->position = *start;
	this->owner->position = *start;
	this->owner->verticalSpeed = 0;
	this->owner->speed = 0;
	this->owner->angles = this->owner->homeAngles;
	this->owner->timer = 0;
	this->owner->flags = 0;
	this->surface = 0;
	this->angle = this->owner->angles.y;
	this->state = STATE_CHOOSE_NEXT_ARM;
	this->pickupsSpawned = 0;
	this->counter = 0;
	this->stage = 0;
	this->previous = 0;
	this->motion = MOTION_STAND;
	this->armBone = 0xE;
	memset(&this->rotation, 0, sizeof(this->rotation));
	this->waypointIndex = 1;
	this->rotation.axis[1] = 1.0f;
	this->waypointStep = 1;
	this->blink = 1.0f;
	this->fadeLevel = 1.0f;
	this->releasePoint = 0;
	this->blinkCount = 0;
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000D16D0
void CArmKaijin::Fall() {
	this->position.y += FallStep(this->owner);
	if (this->phase == 2) {
		this->state = STATE_SWAP_ARMS;
		this->motion = MOTION_START_SURFACE_LOOP;
	}
}

// Address: 0x000D1700
void CArmKaijin::WaitForMotionEnd() {
	if (this->motion != MOTION_LAND_ON_SURFACE) {
		this->state = STATE_SWAP_ARMS;
	}
}

// Address: 0x000D1720
// Toggles armBone between 0xE and 0x12
void CArmKaijin::SwapArms() {
	if (!g_frame) return;
	this->state = STATE_CHOOSE_NEXT_ARM;
	this->armBone = (this->armBone == 0xE) ? 0x12 : 0xE;
}

// Address: 0x000D1750
void CArmKaijin::FadeOut() {
	if (this->motion == MOTION_HOLD_LAST_FRAME) {
		if (this->fadeLevel > 0.0f) {
			this->fadeLevel -= 0.0055555557f * g_step;
			if (this->fadeLevel < 0.0f) {
				this->fadeLevel = 0.0f;
			}
		}
		if (g_frame && ++this->counter >= 4) {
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
				this->owner->flags |= 0x20;
			}
		}
	}
}

// Address: 0x000D17F0
// Collision queries: a box around the last trail segment (states 4 and 14) or the owner's walk, the body sphere, and
// the trail's collision object while the trail is out
void CArmKaijin::QueryCollisions() {
	int state = this->state;
	if (state == STATE_EXTEND_ARM || state == STATE_EXTEND_ARM_TO_PLAYER) {
		UINT count = this->pointCount;
		if (count > 1) {
			this->bounds[0].x = this->points[count - 2].x;
			this->bounds[0].y = this->points[count - 2].y;
			this->bounds[0].z = this->points[count - 2].z;
			this->bounds[1].x = this->points[count - 1].x;
			this->bounds[1].y = this->points[count - 1].y;
			this->bounds[1].z = this->points[count - 1].z;
		} else {
			this->bounds[0].x = this->owner->position.x;
			this->bounds[0].y = this->owner->position.y;
			this->bounds[0].z = this->owner->position.z;
			this->bounds[1].x = this->points[count - 1].x;
			this->bounds[1].y = this->points[count - 1].y;
			this->bounds[1].z = this->points[count - 1].z;
		}
		g_collisionManager.makeAABB(&this->query.bounds, this->bounds, 2, 4.0f);
		g_collisionManager.addQuery(&this->query, -1);
	} else if (state != STATE_FOLLOW_ARM && ((this->owner->flags & 0x80) || this->owner->speed != 0.0f ||
		this->owner->verticalSpeed != 0.0f)) {
		D3DVECTOR walk[2];
		walk[0] = this->owner->position;
		walk[0].y = walk[0].y + 2.0f;
		walk[1] = this->position;
		g_collisionManager.PointsBounds(&this->query.bounds, walk, 2);
		g_collisionManager.addQuery(&this->query, -1);
	} else {
		this->query.results.objectResultCnt = 0;
		this->query.results.stageResultCnt = 0;
	}
	if (this->owner->playerDistance < 80.0f && !(this->owner->flags & 0x1000000)) {
		BOOL hard;
		if (this->surface != 0) {
			hard = TRUE;
		} else {
			CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
			hard = player != NULL && player->boostTimer > 0;
		}
		if (hard) {
			this->body.mask1 = 2;
			this->body.collider->parts[0].type = 1;
			this->body.collider->parts[1].type = 1;
		} else {
			this->body.mask1 = 0x10;
			this->body.collider->parts[0].type = 4;
			this->body.collider->parts[1].type = 4;
		}
		PushMatrix();
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		g_collisionManager.TransformSphereCollider(this->body.collider, &g_armKaijinBodySphere);
		PopMatrix();
		g_collisionManager.addColliderSphereQuery(&this->body);
	} else {
		if (this->owner->playerDistance < 100.0f) {
			PushMatrix();
			this->models[0]->Animate(this->pose1, 0.0f);
			this->models[0]->LoadMeshMatrix(9);
			g_collisionManager.TransformSphereCollider(this->body.collider, &g_armKaijinBodySphere);
			PopMatrix();
			this->body.results = NULL;
		} else {
			this->body.results = NULL;
		}
	}
	if (this->owner->flags & 0x8000000) {
		ObjectGrindPathNode * object = g_collisionManager.FindGrindPathNode(this->rail);
		if (object != NULL) {
			for (int i = this->walkIndex; i < 300; i++) {
				if (i < this->pointCount) {
					object->nodes[0][i].pos = this->points[i];
					object->nodes[1][i].pos = this->points[i];
				} else {
					D3DVECTOR point = this->points[this->pointCount - 1];
					vAddProd(&point, &this->endDirection, (float)(UINT)(i - this->pointCount + 1) * 0.01f);
					object->nodes[0][i].pos = point;
					object->nodes[1][i].pos = point;
				}
			}
			D3DVECTOR back;
			vNegate(&back, &this->startDirection);
			for (int j = this->walkIndex - 1; j >= 0; j--) {
				D3DVECTOR point = this->points[this->walkIndex];
				vAddProd(&point, &back, (float)j * 0.01f);
				object->nodes[0][j].pos = point;
				object->nodes[1][j].pos = point;
			}
			g_collisionManager.PathBounds(&object->bounds, object->nodes[0], object->nodeCnt);
			g_collisionManager.SetRailActive(this->rail, TRUE);
		}
		PushIdentityMatrix();
		TranslateCoord(&this->points[this->pointCount - 1].x);
		g_collisionManager.TransformSphereCollider(this->feet.collider, &g_armKaijinFootSphere);
		g_collisionManager.addColliderSphereQuery(&this->feet);
		PopMatrix();
	} else {
		g_collisionManager.SetRailActive(this->rail, FALSE);
	}
}

// Address: 0x000D1D30
// Resolves the frame's move against the stage. On the trail (states 4 and 14) the end is placed 5 units off whatever
// the box hit and the trail reflects off the normal, or plays an effect if the owner has 0x2000000. While walking,
// the owner is put on the floor or falls.
void CArmKaijin::ResolveCollisions() {
	void * hit;
	int state = this->state;
	if (state == STATE_EXTEND_ARM || state == STATE_EXTEND_ARM_TO_PLAYER) {
		if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
			SegmentHits hits;
			if (g_collisionManager.TraceSweptSphere(&this->query.results, &this->bounds[0], &this->bounds[1], 4.0f, &hits, 0xFFFF, 0, -1)) {
				D3DVECTOR * point;
				D3DVECTOR * normal;
				if (g_collisionManager.NearestContact(&hits, &hit) == 0) {
					SegmentStageHit * stage = (SegmentStageHit *)hit;
					point = &stage->point;
					this->points[this->pointCount - 1] = *point;
					normal = &stage->normal;
					vAddProd(&this->points[this->pointCount - 1], normal, 5.0f);
					this->normal = *normal;
					this->hitPoint = *point;
				} else {
					SegmentObjectHit * object = (SegmentObjectHit *)hit;
					point = &object->tri.point;
					this->points[this->pointCount - 1] = *point;
					normal = &object->tri.normal;
					vAddProd(&this->points[this->pointCount - 1], normal, 5.0f);
					this->normal = *normal;
					this->hitPoint = *point;
				}
				UINT flags = this->owner->flags;
				if (flags & 0x2000000) {
					this->owner->flags = flags | 0x4000000;
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
					if (effects != NULL) {
						effects->CreateEffect(0x4A, &this->hitPoint, NULL);
					}
				} else {
					D3DVECTOR direction = this->endDirection;
					vAddProd(&direction, &this->normal, vDot(&direction, &this->normal) * -2.0f);
					if (vNormalizedEx(&direction, &direction) > 0.0f) {
						this->endDirection.x = direction.x;
						this->endDirection.y = direction.y;
						this->endDirection.z = direction.z;
					}
				}
			}
		}
	} else if (state != STATE_FOLLOW_ARM && ((this->owner->flags & 0x80) || this->owner->speed != 0.0f ||
		this->owner->verticalSpeed != 0.0f)) {
		if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
			SegmentHits hits;
			D3DVECTOR walk[2];
			walk[0] = this->owner->position;
			walk[0].y = walk[0].y + 2.0f;
			walk[1] = this->position;
			if (g_collisionManager.TraceSegment(&this->query.results, &walk[0], &walk[1], &hits, 0xFFFF, -1)) {
				if (g_collisionManager.NearestContact(&hits, &hit) == 0) {
					this->position = ((SegmentStageHit *)hit)->point;
				} else {
					this->position = ((SegmentObjectHit *)hit)->tri.point;
				}
				if (!(this->owner->flags & 0x1000000)) {
					this->owner->verticalSpeed = 0;
				}
				this->owner->flags &= ~0x80;
				goto placed;
			}
		}
		this->owner->verticalSpeed = this->owner->verticalSpeed - 0.055555556f * g_step;
		if (this->owner->verticalSpeed < -1.388888836f) {
			this->owner->verticalSpeed = -1.388888836f;
		}
		this->owner->flags |= 0x80;
	}
placed:
	this->owner->position = this->position;
	if (this->owner->flags & 0x8000000) {
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position.x);
		Rotate(&this->rotation);
		RotateY(this->owner->angles.y + 0x8000);
		this->models[1]->Animate(this->pose1, 0.0f);
		this->models[1]->LoadMeshMatrix(this->armBone);
		TransformVertex(&this->points[0].x, &g_armKaijinOrigin.x);
		TransformNormal(&this->startDirection.x, &g_armKaijinDown.x);
		PopMatrix();
	}
}

// Address: 0x000D2120
BOOL CArmKaijin::TurnTo(D3DVECTOR * target, int step) {
	D3DVECTOR direction;
	vDiff(&direction, target, &this->owner->position);
	Angles angles = this->owner->angles;
	g_missionGeometry->TurnTowards(&angles.x, &direction, step);
	this->owner->angles.y = angles.y;
	return this->angle == angles.y;
}

// Address: 0x000D2190
// Turns the owner toward the target by at most step. Returns whether it faces it within limit.
BOOL CArmKaijin::TurnToward(D3DVECTOR * target, int step, int limit) {
	D3DVECTOR direction;
	vDiff(&direction, target, &this->owner->position);
	Angles angles;
	g_missionGeometry->TurnTowards(&angles.x, &direction, 0x8000);
	angles.x = angles.y;
	this->owner->angles.y = g_missionGeometry->MoveAngleTowards(this->owner->angles.y, angles.y, step);
	int difference = g_missionGeometry->AngleDifference(angles.y, this->angle);
	return max(difference, -difference) < limit;
}

// Address: 0x000D2220
BOOL CArmKaijin::IsArmClosed() {
	if (DistanceXZ(&this->owner->position.x, &this->points[this->pointCount - 1].x) < 4.0f) {
		float height = this->points[this->pointCount - 1].y - this->owner->position.y;
		if (height > -4.0f && height < 20.0f) {
			return TRUE;
		}
	}
	for (int i = 0; i < this->pointCount - 10; i++) {
		if (vDist(&this->points[i], &this->points[this->pointCount - 1]) < 2.0f) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x000D22E0
// Draws the trail: sets the bones of models[4] from the trail points, 20 per draw, then the end pieces and the head
void CArmKaijin::DrawArm() {
	CModel * arm = this->models[4];
	UINT i = this->walkIndex + 1;
	int length = this->pointCount - this->walkIndex - 1;
	MGLROTATE rotation;
	arm->stage1VOffset = this->light;
	float dot = vDot(&this->startDirection, &g_armKaijinDown);
	PushMatrix();
	TranslateCoord(&this->points[0].x);
	if (FAbs(dot) < 0.999f) {
		vVecProd((D3DVECTOR *)rotation.axis, &g_armKaijinDown, &this->startDirection);
		vNormalized((D3DVECTOR *)rotation.axis, (D3DVECTOR *)rotation.axis);
		rotation.angle = ACos(dot);
		Rotate(&rotation);
	} else if (dot < 0.0f) {
		*(D3DVECTOR *)rotation.axis = g_armKaijinSide;
		rotation.angle = 0x8000;
		Rotate(&rotation);
	}
	int k = 0;
	int first = 20 - length % 19;
	for (; k < first; k++) {
		PushMatrix();
		TranslateNegativeCoord(arm->meshes[k].nodeMatrix.m);
		StoreMatrix(arm->matrices[k].m);
		PopMatrix();
	}
	PopMatrix();
	while (i < (UINT)this->pointCount) {
		for (; k < 20; i++, k++) {
			D3DVECTOR direction;
			if (i < (UINT)this->pointCount - 2) {
				vDiff(&direction, &this->points[i + 1], &this->points[i]);
			} else {
				direction.x = this->endDirection.x;
				direction.y = this->endDirection.y;
				direction.z = this->endDirection.z;
			}
			vNormalized(&direction, &direction);
			dot = vDot(&direction, &g_armKaijinDown);
			PushMatrix();
			TranslateCoord(&this->points[i].x);
			if (FAbs(dot) < 0.999f) {
				vVecProd((D3DVECTOR *)rotation.axis, &g_armKaijinDown, &direction);
				vNormalized((D3DVECTOR *)rotation.axis, (D3DVECTOR *)rotation.axis);
				rotation.angle = ACos(dot);
				Rotate(&rotation);
			} else if (dot < 0.0f) {
				MGLROTATE flip;
				*(D3DVECTOR *)flip.axis = g_armKaijinSide;
				flip.angle = 0x8000;
				Rotate(&flip);
			}
			TranslateNegativeCoord(arm->meshes[k].nodeMatrix.m);
			StoreMatrix(arm->matrices[k].m);
			PopMatrix();
		}
		arm->SetShaderConstants();
		arm->DrawAt(arm);
		PushMatrix();
		arm->LoadMeshMatrix(0x13);
		StoreMatrix(arm->matrices[0].m);
		PopMatrix();
		k = 1;
	}
	PushMatrix();
	arm->LoadMeshMatrix(0x13);
	if (this->armBone == 0x12) {
		this->models[3]->stage1VOffset = this->light;
		this->models[3]->Draw(0, 0);
	} else {
		this->models[5]->stage1VOffset = this->light;
		this->models[5]->Draw(0, 0);
	}
	CModel * other;
	if (this->armBone == 0x12) {
		this->models[1]->LoadMeshMatrix(0xE);
		other = this->models[5];
	} else {
		this->models[1]->LoadMeshMatrix(0x12);
		other = this->models[3];
	}
	TranslateCoord(&g_armKaijinOrigin.x);
	this->models[2]->stage1VOffset = this->light;
	this->models[2]->Draw(0, 0);
	TranslateY(-1.271f);
	other->Draw(0, 0);
	PopMatrix();
}

// Address: 0x000D26C0
void CArmKaijin::CreateEffects() {
	if (this->armBone == 0xE) {
		this->models[1]->LoadMeshMatrix(13);
	} else {
		this->models[1]->LoadMeshMatrix(17);
		RotateY(0x8000);
	}
	D3DVECTOR vertex;
	TransformVertex(&vertex.x, &g_effectPoints[0].x);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x49, &vertex, NULL);
	}
	TransformVertex(&vertex.x, &g_effectPoints[1].x);
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x49, &vertex, NULL);
	}
	TransformVertex(&vertex.x, &g_effectPoints[2].x);
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		effects->CreateEffect(0x49, &vertex, NULL);
	}
}

// Address: 0x000D27A0
void CArmKaijin::DeleteEffects() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
	if (effects != NULL) {
		for (int i = 0; i < 4; i++) {
			if (this->handles[i] >= 0) {
				effects->DeleteEffect(this->handles[i]);
				this->handles[i] = -1;
			}
		}
	}
}

// Address: 0x000D27F0
CArmKaijin::CArmKaijin(CMissionObject * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_ARMKAIJIN, 0, 0);
	this->models = file->models;
	this->animations = file->animations;
	this->layerIndex = 6;
	this->boundSphere = this->models[0]->wholeMesh->sphere;
	this->state = STATE_PLACE_AT_START;
	this->previous = 0;
	this->motion = MOTION_STAND;
	this->phase = 0;
	this->frame = 0;
	this->overlayFrame = 0;
	this->blendFrame = 0;
	this->animation = this->animations[0x2C];
	this->overlay = 0;
	this->blend = 0;
	this->usePose2 = 1;
	this->pose1 = NewAnimation(this->animations[0], 1);
	this->pose2 = NewAnimation(this->animations[0], 1);
	this->pose3 = NewAnimation(this->animations[0], 1);
	PoseTreeAtTime(this->models[0]->meshes, this->pose1, 0, this->animation, 0.0f);
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = 0x13F;
	this->body.collider = g_collisionManager.createColliderSphere(&g_armKaijinBodySphere);
	this->body.mask1 = 2;
	this->body.mask2 = 1;
	this->body.results = NULL;
	this->feet.collider = g_collisionManager.createColliderSphere(&g_armKaijinFootSphere);
	this->feet.mask2 = 1;
	this->feet.results = NULL;
	this->feet.mask1 = 0x20;
	GrindPathNode * points = (GrindPathNode *)&g_scratchPad;
	points[0] = g_railStartNode;
	memcpy(&points[1], &points[0], 299 * sizeof(GrindPathNode));
	ObjectGrindPathFile rail = { points, 300, 0 };
	this->rail = g_collisionManager.MakeRail(&rail, -1);
	g_collisionManager.SetRailActive(this->rail, 0);
	if (owner->flags & 0x4000) {
		this->tag = g_lpTagManager.AddTag((TagData *)&g_armKaijinTag, -1, -1, TRUE, 6.0f, 2, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->pointId = g_pointRegistry.AddPoint(1, FALSE, -1, -1);
	} else {
		this->tag = -1;
		this->pointId = -1;
	}
	this->releasePoint = 0;
	this->tagFraction = 0.0f;
	this->tagOffset = 0.0f;
	EnemyFile * extra = (EnemyFile *)FileGet(eFILETYPE_ENEMY, eENEMY_EFFECT, 0, 0);
	if (extra != NULL) {
		this->shadowModel = extra->models[0];
	} else {
		this->shadowModel = NULL;
	}
	this->handle = -1;
}

// Trail tilt axes: up {0, -1, 0} (0x002168E8) and {1, 0, 0} (0x002168F4), then the trail's start point on the model
// (0x00216900)

// Address: 0x00216830
TagData g_armKaijinTag = { { { { -30.0f, -39.999996f, -30.0f }, { 30.0f, -39.999996f, -30.0f }, { 30.0f, -39.999996f, 30.0f }, { -30.0f, -39.999996f, 30.0f }, { 30.0f, -39.999996f, -30.0f }, { -30.0f, 40.000004f, -30.0f } }, { { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } }, { 0.0f, 27.02425f, 0.018336f }, { { g_armKaijinMark }, 1 }, (eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 } };

// Address: 0x002168E8
D3DVECTOR g_armKaijinDown = { 0.0f, -1.0f, 0.0f };
// Address: 0x002168F4
D3DVECTOR g_armKaijinSide = { 1.0f, 0.0f, 0.0f };
// Address: 0x00216900
D3DVECTOR4 g_armKaijinOrigin = { 0.0f, -1.5478f, 0.0f, 0.0f };

// Address: 0x00216910
// Collider spheres: the body (two parts, 0x00216910) and the feet (one part, 0x00216970)
static ColliderSpherePart g_armKaijinBodyParts[2] = {
	{ { 0.0f, 5.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0xB },
	{ { 0.0f, -5.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0xB }
};
// Address: 0x00216958
ColliderSphere g_armKaijinBodySphere = { g_armKaijinBodyParts, 2, { 0.0f, 0.0f, 0.0f, 10.0f } };
// Address: 0x00216970
static ColliderSpherePart g_armKaijinFootPart = { { 0.0f, 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 5, 0xB };
// Address: 0x00216994
ColliderSphere g_armKaijinFootSphere = { &g_armKaijinFootPart, 1, { 0.0f, 0.0f, 0.0f, 3.0f } };

// Address: 0x002169AC
// 0x002169AC. Unused here.
D3DVECTOR g_boxCorners[4] = { { -0.9f, -0.58f, -0.58f }, { -0.9f, -0.58f, 0.58f }, { -0.9f, 0.58f, -0.58f }, { -0.9f, 0.58f, 0.58f } };

typedef void (CArmKaijin::*ArmKaijinState)();

// Address: 0x002169E0
// Indexed by the state field at 0x08
ArmKaijinState g_armKaijinStates[28] = {
	&CArmKaijin::PlaceAtStart, &CArmKaijin::ChooseNextArm, &CArmKaijin::WaitForTurn, &CArmKaijin::StartArm,
	&CArmKaijin::ExtendArm, &CArmKaijin::FollowArm, &CArmKaijin::RetractArm, &CArmKaijin::EndWaypointArm,
	&CArmKaijin::WalkArm, &CArmKaijin::Fall, &CArmKaijin::WaitForMotionEnd, &CArmKaijin::SwapArms,
	&CArmKaijin::WaitForFacing, &CArmKaijin::StartArmAtPlayer, &CArmKaijin::ExtendArmToPlayer, &CArmKaijin::HoldArm,
	&CArmKaijin::RetractArmSlowly, &CArmKaijin::RetractClosedArm, &CArmKaijin::EndPlayerArm, &CArmKaijin::GetUpLeft,
	&CArmKaijin::GetUpRight, &CArmKaijin::FlyRight, &CArmKaijin::LieRight, &CArmKaijin::FlyLeft,
	&CArmKaijin::LieLeft, &CArmKaijin::ThrownUp, &CArmKaijin::LieRight, &CArmKaijin::FadeOut
};

// Address: 0x00216A50
// Where the walk's effects go (0x00216A50), then the start of the collision trail (0x00216A74)
D3DVECTOR g_effectPoints[3] = {
	{ -1.2f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, -1.3f },
	{ 0.0f, 0.0f, 1.3f }
};
// Address: 0x00216A74
GrindPathNode g_railStartNode = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };

// Address: 0x000D2AA0
CArmKaijin::~CArmKaijin() {
	ForgetContacts(this);
	this->owner->StopSoundHandle(&this->handle);
	this->DeleteEffects();
	if (this->pointId != -1) {
		g_pointRegistry.RemovePoint(this->pointId);
	}
	if (this->tag != -1) {
		g_lpTagManager.RemoveTag(this->tag);
	}
	if (this->rail != -1) {
		g_collisionManager.RemoveRail(this->rail);
	}
	if (this->feet.collider != NULL) {
		g_collisionManager.freeCollider(this->feet.collider);
	}
	if (this->body.collider != NULL) {
		g_collisionManager.freeCollider(this->body.collider);
	}
	FreeAnimation(this->pose1);
	FreeAnimation(this->pose2);
	FreeAnimation(this->pose3);
}

// Address: 0x000D3A60
void CArmKaijin::ChooseNextArm() {
	if (g_frame) this->counter++;
	if (g_frame && this->counter >= 0x3C) {
		UINT stage = this->stage;
		if (stage != 0) {
			if (this->owner->playerDistance < 400.0f) {
				this->state = STATE_WAIT_FOR_FACING;
				this->holdFrames = 0x168;
				if (stage < 3) {
					this->stage = stage + 1;
				} else {
					this->stage = 0;
				}
				this->counter = 0;
				if (!(this->owner->flags & 0x10000000)) {
					this->owner->flags |= 0x10000000;
					this->owner->RunCallback(8, &this->owner->position);
				}
			} else if (this->counter >= 0x258) {
				this->stage = 0;
			}
		} else {
			this->state = STATE_WAIT_FOR_TURN;
			this->stage = 1;
			this->counter = 0;
		}
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3B30
void CArmKaijin::WaitForTurn() {
	BOOL turned;
	if (this->surface == 1) {
		turned = TRUE;
	} else {
		WalkPoint * point = &this->waypoints[this->waypointIndex];
		turned = this->TurnTo(&point->position, TickWhole(TickRest(this, 160), 0x222));
	}
	if (turned) {
		this->state = STATE_START_ARM;
		this->motion = MOTION_BEFORE_ARM;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3B80
void CArmKaijin::StartArm() {
	if (this->phase == 2) {
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		this->models[1]->Animate(this->pose1, 0.0f);
		this->models[1]->LoadMeshMatrix(this->armBone);
		TransformVertex(&this->points[0].x, &g_armKaijinOrigin.x);
		TransformNormal(&this->endDirection.x, &g_armKaijinDown.x);
		this->CreateEffects();
		PopMatrix();
		this->pointCount = 1;
		this->walkIndex = 0;
		this->extendSpeed = 0.0f;
		this->state = STATE_EXTEND_ARM;
		this->motion = MOTION_EXTEND_ARM;
		this->owner->flags |= 0x8000000;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3C50
void CArmKaijin::ExtendArm() {
	D3DVECTOR * target = &this->waypoints[this->waypointIndex].position;
	CMissionObject * owner = this->owner;
	if (!(owner->flags & 0x4000000)) {
		switch (this->AddArmPoint(target, 0)) {
		case 0:
		case 3:
			this->owner->flags &= ~0x2000000;
			break;
		case 1:
			this->owner->flags |= 0x2000000;
			break;
		case 2:
			this->state = STATE_RETRACT_ARM;
			this->owner->flags &= ~0x6000000;
			break;
		}
		this->ReactToBodyHit();
		return;
	}
	this->position = this->points[this->walkIndex];
	this->state = STATE_FOLLOW_ARM;
	this->motion = MOTION_ON_ARM;
	owner->flags &= ~0x6000000;
	if (this->normal.y > 0.7f) {
		this->surface = 0;
	} else if (this->normal.y < -0.7f) {
		this->surface = 2;
	} else {
		this->surface = 1;
	}
	this->DeleteEffects();
	this->owner->StopSoundHandle(&this->handle);
}

// Address: 0x000D3D80
void CArmKaijin::RetractArm() {
	this->ShortenArm(3);
	if ((UINT)this->pointCount <= 1) {
		this->state = STATE_END_WAYPOINT_ARM;
		this->motion = MOTION_RETRACTED;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3DB0
void CArmKaijin::EndWaypointArm() {
	if (this->phase == 2) {
		this->state = STATE_CHOOSE_NEXT_ARM;
		this->stage = 0;
		this->counter = 0x3C;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3DE0
// Walks the trail point by point. At the end, on phase 2, steps waypointIndex by waypointStep, wrapping at
// waypointCount.
void CArmKaijin::WalkArm() {
	UINT index = this->walkIndex;
	if (index < (UINT)(this->walkEnd - 1)) {
		if (g_frame) {
			this->walkIndex = ++index;
			this->position = this->points[index];
			*TickRest(this, 162) = 0.0f;
		} else {
			WalkBetweenPoints(this, this->walkEnd);
		}
		this->TurnTo(&this->position, TickWhole(TickRest(this, 160), 0x222));
	} else if (this->phase == 2) {
		this->position = this->hitPoint;
		this->state = STATE_FALL;
		this->motion = MOTION_FALL;
		this->waypointIndex += this->waypointStep;
		UINT next = this->waypointIndex;
		if (next == 0xFFFFFFFF) {
			next = this->waypointCount - 1;
		}
		this->waypointIndex = next;
		this->waypointIndex = ((UINT)this->waypointIndex < this->waypointCount) ? this->waypointIndex : 0;
		this->owner->verticalSpeed = 0.1f;
		this->owner->flags &= ~0x8000000;
	}
	this->ShortenArm(3);
}

// Address: 0x000D3EB0
void CArmKaijin::WaitForFacing() {
	if (this->surface == 1 || this->TurnToward(&g_missionPlayer->playerPosition, TickWhole(TickRest(this, 160), 0x222), 0x1555)) {
		this->pointCount = 1;
		this->walkIndex = 0;
		this->extendSpeed = 0.0f;
		this->state = STATE_START_ARM_AT_PLAYER;
		this->motion = MOTION_BEFORE_ARM_AT_PLAYER;
		this->owner->RunCallback(10, &this->owner->position);
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3F20
void CArmKaijin::StartArmAtPlayer() {
	if (this->phase == 2) {
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position.x);
		RotateY(this->owner->angles.y + 0x8000);
		this->models[1]->Animate(this->pose1, 0.0f);
		this->models[1]->LoadMeshMatrix(this->armBone);
		TransformVertex(&this->points[0].x, &g_armKaijinOrigin.x);
		TransformNormal(&this->endDirection.x, &g_armKaijinDown.x);
		this->CreateEffects();
		PopMatrix();
		this->state = STATE_EXTEND_ARM_TO_PLAYER;
		this->motion = MOTION_EXTEND_ARM_TO_PLAYER;
		this->owner->flags |= 0x8000000;
		this->owner->RunCallback(0xC, &this->owner->position);
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3FE0
void CArmKaijin::ExtendArmToPlayer() {
	D3DVECTOR target = g_missionPlayer->playerPosition;
	if (!(this->owner->flags & 0x2000000)) {
		target.y += 10.0f;
	}
	if (!(this->owner->flags & 0x4000000)) {
		switch (this->AddArmPoint(&target, 0)) {
		case 0:
			this->owner->flags &= ~0x2000000;
			this->ReactToBodyHit();
			return;
		case 1:
			this->owner->flags |= 0x2000000;
			this->ReactToBodyHit();
			return;
		case 2:
			this->state = STATE_HOLD_ARM;
			this->motion = MOTION_HOLD_ARM;
			this->owner->flags &= ~0x6000000;
			this->counter = 0;
			this->owner->StopSoundHandle(&this->handle);
			this->ReactToBodyHit();
			return;
		case 3:
			this->state = STATE_RETRACT_CLOSED_ARM;
			this->motion = MOTION_RETRACT_ARM;
			this->owner->flags &= ~0x6000000;
			this->counter = 0;
			break;
		}
		this->ReactToBodyHit();
		return;
	}
	this->state = STATE_HOLD_ARM;
	this->motion = MOTION_HOLD_ARM;
	this->owner->flags &= ~0x6000000;
	this->counter = 0;
	this->DeleteEffects();
	this->owner->StopSoundHandle(&this->handle);
	this->owner->RunCallback(0x27, &this->owner->position);
}

// Address: 0x000D4150
void CArmKaijin::HoldArm() {
	if (g_frame) this->counter++;
	if (g_frame && this->counter > this->holdFrames) {
		this->state = STATE_RETRACT_ARM_SLOWLY;
		this->motion = MOTION_RETRACT_ARM;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D4180
void CArmKaijin::RetractArmSlowly() {
	this->ShortenArm(1);
	if ((UINT)this->pointCount <= 1) {
		this->state = STATE_END_PLAYER_ARM;
		this->motion = MOTION_RETRACTED;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D41B0
void CArmKaijin::RetractClosedArm() {
	this->ShortenArm(3);
	if ((UINT)this->pointCount <= 1) {
		this->state = STATE_END_PLAYER_ARM;
		this->motion = MOTION_RETRACTED;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D41E0
void CArmKaijin::EndPlayerArm() {
	if (this->phase == 2) {
		this->state = STATE_CHOOSE_NEXT_ARM;
		this->motion = MOTION_STAND;
		this->counter = 0;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D4200
void CArmKaijin::GetUpLeft() {
	this->owner->flags &= ~0x1000000;
	this->position.y += FallStep(this->owner);
	if (this->motion != MOTION_GET_UP_LEFT) {
		this->state = STATE_CHOOSE_NEXT_ARM;
		this->stage = 0;
		this->counter = 0x3C;
		this->owner->flags &= ~0x8000;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D4250
void CArmKaijin::GetUpRight() {
	this->owner->flags &= ~0x1000000;
	this->position.y += FallStep(this->owner);
	if (this->motion != MOTION_GET_UP_RIGHT) {
		this->state = STATE_CHOOSE_NEXT_ARM;
		this->stage = 0;
		this->counter = 0x3C;
		this->owner->flags &= ~0x8000;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D42A0
void CArmKaijin::FlyRight() {
	this->position.y += FallStep(this->owner);
	this->ShortenArm(3);
	if (this->phase == 2 && !(this->owner->flags & 0x80)) {
		this->state = STATE_LIE_RIGHT;
		this->motion = MOTION_LAND_RIGHT;
		this->owner->flags |= 0x8000;
		this->owner->speed = 0;
		this->counter = 0;
		if (this->pickupsSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->hitDirection);
			this->pickupsSpawned = 1;
		}
	}
}

// Address: 0x000D4320
void CArmKaijin::FlyLeft() {
	this->position.y += FallStep(this->owner);
	this->ShortenArm(3);
	if (this->phase == 2 && !(this->owner->flags & 0x80)) {
		this->state = STATE_LIE_LEFT;
		this->motion = MOTION_LAND_LEFT;
		this->owner->flags |= 0x8000;
		this->owner->speed = 0;
		this->counter = 0;
		if (this->pickupsSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->hitDirection);
			this->pickupsSpawned = 1;
		}
	}
}

// Address: 0x000D43A0
void CArmKaijin::LieLeft() {
	this->ShortenArm(3);
	if (g_frame) this->counter++;
	if (g_frame && this->counter > 0x78) {
		this->state = STATE_GET_UP_LEFT;
		this->motion = MOTION_GET_UP_LEFT;
	}
}

// Address: 0x000D43D0
void CArmKaijin::ThrownUp() {
	this->position.y += FallStep(this->owner);
	this->ShortenArm(3);
	if (!(this->owner->flags & 0x80)) {
		this->state = STATE_LIE_THROWN;
		this->motion = MOTION_LAND_THROWN;
		this->surface = 0;
		this->owner->flags |= 0x8000;
		this->owner->speed = 0;
		this->counter = 0;
		if (this->pickupsSpawned == 0) {
			SpawnPickupPair(&this->owner->position, &this->hitDirection);
			this->pickupsSpawned = 1;
		}
	}
}

// Address: 0x000D4440
void CArmKaijin::LieRight() {
	this->ShortenArm(3);
	if (g_frame) this->counter++;
	if (g_frame && this->counter > 0x78) {
		this->state = STATE_GET_UP_RIGHT;
		this->motion = MOTION_GET_UP_RIGHT;
	}
}

// Address: 0x000D2B90
// Slot 0: runs the state, poses the model, updates the trail and shows the tag when the player is near
void CArmKaijin::Update() {
	this->angle = this->owner->angles.y;
	(this->*g_armKaijinStates[this->state])();
	this->UpdateAnimation();
	PushIdentityMatrix();
	TranslateCoord(&this->position.x);
	Rotate(&this->rotation);
	RotateY(this->owner->angles.y + 0x8000);
	this->QueryCollisions();
	if (g_frame && this->tag != -1 && !(this->owner->flags & 1)) {
		if ((this->owner->flags & 0x8000) && this->owner->playerDistance < 100.0f) {
			g_lpTagManager.SetTagActive(this->tag, TRUE);
			g_missionGeometry->RefreshTagPosition(this->tag);
		} else {
			g_lpTagManager.SetTagActive(this->tag, FALSE);
		}
	}
	PopMatrix();
}

// Address: 0x000D2C50
// Slot 1: updates the trail and the tag. Once sprayed, the component ends (state 0x1B).
void CArmKaijin::LateUpdate() {
	this->ResolveCollisions();
	// the next tick's state reads the body's contacts, after the original list is gone
	this->body.results = KeepContacts(this, this->body.results);
	if (!g_frame) return;
	if (this->owner->flags & 0x2000) {
		return;
	}
	if (g_missionGeometry->UpdateTag(&this->tag, &this->tagOffset, &this->tagFraction)) {
		this->owner->flags |= 0x2000;
		this->state = STATE_FADE_OUT;
		this->motion = MOTION_SPRAYED;
		this->counter = 0;
		this->owner->CountDefeated(1);
		this->releasePoint = 1;
		this->owner->RunCallback(0x11, &this->owner->position);
	} else {
		AddMapObject(this->owner->kind, &this->owner->position);
	}
	if (this->pointId != -1) {
		PushMatrix();
		TranslateCoord(&this->owner->position.x);
		Rotate(&this->rotation);
		RotateY(this->owner->angles.y + 0x8000);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		D3DVECTOR place;
		TransformVertex(&place.x, NULL);
		PopMatrix();
		g_pointRegistry.SetPointPosition(this->pointId, &place);
	}
}

// Address: 0x000D2D80
// Slot 2: draws the model and its shadow (pass 8), or takes its view-space position (pass 7)
void CArmKaijin::Draw(unsigned phase) {
	TranslateCoord(&this->owner->position.x);
	switch (phase) {
	case 8: {
		if (this->releasePoint != 0) {
			g_missionGeometry->ReleasePoint(&this->pointId);
			this->releasePoint = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->pointId);
		CModel * model;
		if (this->owner->flags & 0x8000000) {
			model = this->models[1];
		} else {
			model = this->models[0];
		}
		PushMatrix();
		Rotate(&this->rotation);
		RotateY(this->owner->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility(model, &this->boundSphere, 100.0f, 500.0f, 700.0f);
		if (this->visibility == 0) {
			PopMatrix();
		} else {
			if (this->visibility == 1) {
				model->flags |= 0x10;
				this->models[this->layerIndex]->flags &= ~0x10;
				this->models[this->layerIndex]->flags |= 0x10;
			} else if (this->visibility == 2) {
				model->flags |= 0x10;
				this->models[this->layerIndex]->flags &= ~0x10;
				this->models[this->layerIndex]->flags |= 0x10;
			} else {
				model->flags &= ~0x10;
				this->models[this->layerIndex]->flags &= ~0x10;
			}
			if (this->owner->flags & 0x8000) {
				g_missionGeometry->DrawTagMarker(this->tag);
			}
			((CLayeredModel *)model)->layerAlpha[0] = this->tagFraction;
			((CLayeredModel *)model)->layerV[0] = this->tagOffset;
			model->alphaOverride = this->blink * model->alphaOverride;
			model->stage1VOffset = this->light;
			model->Draw(this->pose1, 0.0f);
			this->models[this->layerIndex]->alphaOverride = model->alphaOverride;
			this->models[this->layerIndex]->stage1VOffset = this->light;
			this->models[this->layerIndex]->DrawAt(model);
			PopMatrix();
			if (this->shadowModel != NULL && this->surface == 0 && this->state != STATE_FOLLOW_ARM &&
				(this->visibility == 2 || this->visibility == 1)) {
				g_pMGameGLInterface->SetBlendFunc(0x306, 0);
				RotateY(g_missionPlayer->lightAngle);
				this->shadowModel->Draw(0, 0);
				g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			}
		}
		if (this->owner->flags & 0x8000000) {
			PopMatrix();
			this->DrawArm();
			PushMatrix();
		}
		break;
	}
	case 7:
		TransformVertex(&this->boundSphere.x, &this->models[0]->wholeMesh->sphere.x);
		this->owner->m_fZ = this->boundSphere.z;
		break;
	}
}

// Address: 0x000D3040
// Slot 3: slot 2 without sounds, tag or pose
void CArmKaijin::DrawFreezeCam(unsigned phase) {
	TranslateCoord(&this->owner->position.x);
	switch (phase) {
	case 8: {
		CModel * model;
		if (this->owner->flags & 0x8000000) {
			model = this->models[1];
		} else {
			model = this->models[0];
		}
		PushMatrix();
		Rotate(&this->rotation);
		RotateY(this->owner->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility(model, &this->boundSphere, 100.0f, 500.0f, 700.0f);
		if (this->visibility == 0) {
			PopMatrix();
		} else {
			if (this->visibility == 1) {
				model->flags |= 0x10;
				this->models[this->layerIndex]->flags &= ~0x10;
				this->models[this->layerIndex]->flags |= 0x10;
			} else if (this->visibility == 2) {
				model->flags |= 0x10;
				this->models[this->layerIndex]->flags &= ~0x10;
				this->models[this->layerIndex]->flags |= 0x10;
			} else {
				model->flags &= ~0x10;
				this->models[this->layerIndex]->flags &= ~0x10;
			}
			((CLayeredModel *)model)->layerAlpha[0] = this->tagFraction;
			((CLayeredModel *)model)->layerV[0] = this->tagOffset;
			model->alphaOverride = this->blink * model->alphaOverride;
			model->stage1VOffset = this->light;
			model->Draw(0, 0);
			this->models[this->layerIndex]->alphaOverride = model->alphaOverride;
			this->models[this->layerIndex]->stage1VOffset = this->light;
			this->models[this->layerIndex]->DrawAt(model);
			PopMatrix();
			if (this->shadowModel != NULL && this->surface == 0 && this->state != STATE_FOLLOW_ARM &&
				(this->visibility == 2 || this->visibility == 1)) {
				g_pMGameGLInterface->SetBlendFunc(0x306, 0);
				RotateY(g_missionPlayer->lightAngle);
				this->shadowModel->Draw(0, 0);
				g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			}
		}
		if (this->owner->flags & 0x8000000) {
			PopMatrix();
			this->DrawArm();
			PushMatrix();
		}
		break;
	}
	case 7:
		TransformVertex(&this->boundSphere.x, &this->models[0]->wholeMesh->sphere.x);
		this->owner->m_fZ = this->boundSphere.z;
		break;
	}
}

// Address: 0x000D32A0
// State 5: walks the trail, turned along it and tilted to the slope. At the end it goes to state 10, or 8 near the
// end of a short trail.
void CArmKaijin::FollowArm() {
	if (!g_frame) {
		WalkBetweenPoints(this, this->pointCount);
		this->TurnTo(&this->position, TickWhole(TickRest(this, 160), 0x222));
		return;
	}
	*TickRest(this, 162) = 0.0f;
	int turnStep = TickWhole(TickRest(this, 160), 0x222);
	UINT next = ++this->walkIndex;
	if (next >= (UINT)this->pointCount) {
		this->position = this->hitPoint;
		this->state = STATE_WAIT_FOR_MOTION_END;
		this->motion = MOTION_LAND_ON_SURFACE;
		int place = this->waypointIndex += this->waypointStep;
		if (place == -1) {
			place = this->waypointCount - 1;
		}
		this->waypointIndex = place;
		this->waypointIndex = (UINT)this->waypointIndex < this->waypointCount ? this->waypointIndex : 0;
		this->rotation.angle = 0;
		this->owner->flags &= ~0x8000000;
		return;
	}
	if (this->surface == 0 && (int)(this->pointCount - next) <= 0x18) {
		this->position = this->points[next];
		this->TurnTo(&this->position, turnStep);
		this->rotation.angle = 0;
		this->state = STATE_WALK_ARM;
		this->motion = MOTION_ARM_END;
		this->walkEnd = this->pointCount;
		return;
	}
	this->position = this->points[next];
	this->TurnTo(&this->position, turnStep);
	PushIdentityMatrix();
	RotateY(this->owner->angles.y + 0x8000);
	this->models[1]->Animate(this->pose1, 0.0f);
	this->models[1]->LoadMeshMatrix(this->armBone);
	D3DVECTOR armDirection;
	TransformNormal(&armDirection.x, &g_armKaijinDown.x);
	PopMatrix();
	D3DVECTOR direction;
	vDiff(&direction, &this->points[this->walkIndex], &this->points[this->walkIndex - 1]);
	if (vNormalizedEx(&direction, &direction) > 0.0f) {
		float slope = vDot(&direction, &armDirection);
		if (FAbs(slope) < 0.999f) {
			vVecProd((D3DVECTOR *)this->rotation.axis, &armDirection, &direction);
			vNormalized((D3DVECTOR *)this->rotation.axis, (D3DVECTOR *)this->rotation.axis);
			this->rotation.angle = ACos(slope);
		}
	}
}

// Address: 0x000D34B0
// When the body hits the stage: on the trail it bounces off, or is knocked over if the player boosts (states 0x15,
// 0x17). Off the trail it is thrown up (state 0x19).
void CArmKaijin::ReactToBodyHit() {
	ColliderResult * hit = this->body.results;
	if (hit == NULL) {
		return;
	}
	for (; hit != NULL; hit = hit->next) {
		if (hit->otherType == 0) {
			goto found;
		}
	}
	return;
found:
	int mode = this->surface;
	if (mode == 0) {
		g_missionGeometry->ReflectContact(&this->hitDirection, hit, 0.0f, 1.0f);
		if (this->hitDirection.x != 0.0f || this->hitDirection.z != 0.0f) {
			this->hitDirection.y = 0.0f;
			vNormalized(&this->hitDirection, &this->hitDirection);
		}
	} else {
		g_missionGeometry->DirectionFromAngles(&this->owner->angles.x, &this->hitDirection.x);
		this->owner->flags |= 0x1000000;
		this->owner->verticalSpeed = 0.1f;
		this->state = STATE_THROWN_UP;
		this->motion = MOTION_THROWN_UP;
		PushIdentityMatrix();
		TranslateCoord(&this->owner->position.x);
		Rotate(&this->rotation);
		RotateY(this->owner->angles.y + 0x8000);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		TransformVertex(&this->position.x, NULL);
		PopMatrix();
	}
	if (mode != 0) {
		return;
	}
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (player == NULL || player->boostTimer <= 0) {
		return;
	}
	this->owner->speed = 0;
	D3DVECTOR side;
	vVecProd(&side, &this->owner->movement, &this->hitDirection);
	if (side.y >= 0.0f) {
		this->owner->verticalSpeed = 0.92592591f;
		this->state = STATE_FLY_RIGHT;
		this->motion = MOTION_FLY_RIGHT;
	} else {
		this->owner->verticalSpeed = 0.92592591f;
		this->state = STATE_FLY_LEFT;
		this->motion = MOTION_FLY_LEFT;
	}
	this->owner->flags &= 0xF9FF7FFF;
	this->owner->flags |= 0x1000000;
	this->DeleteEffects();
	this->owner->RunCallback(0x10, &this->owner->position);
}

// Address: 0x000D36A0
// Adds a trail point toward target, turning endDirection by at most 0x222. Returns 2 when the trail is full, 3 when
// it closes on itself, 1 when target is nearer than 30, else 0.
int CArmKaijin::AddArmPoint(D3DVECTOR * target, int unused) {
	D3DVECTOR direction;
	vDiff(&direction, target, &this->points[this->pointCount - 1]);
	float distance = vNormalizedEx(&direction, &direction);
	if (0.0f < distance) {
		float cosine = vDot(&direction, &this->endDirection);
		if (FAbs(cosine) < 0.999f) {
			MGLROTATE turn;
			vVecProd((D3DVECTOR *)turn.axis, &this->endDirection, &direction);
			vNormalized((D3DVECTOR *)turn.axis, (D3DVECTOR *)turn.axis);
			int angle = ACos(cosine) & 0xFFFF;
			turn.angle = g_missionGeometry->MoveAngleTowards(0, angle, TickWhole(TickRest(this, 163), 0x222));
			PushMatrix();
			Rotate(&turn);
			TransformNormal(&this->endDirection.x, &this->endDirection.x);
			PopMatrix();
		} else if (cosine < 0.0f) {
			vNegate(&this->endDirection, &this->endDirection);
		}
	}
	this->extendSpeed += 0.027777778f * g_step;
	if (this->extendSpeed > 2.7777777f) {
		this->extendSpeed = 2.7777777f;
	}
	// add a point once a frame, but move the end every tick
	if (g_frame) {
		this->points[this->pointCount] = this->points[this->pointCount - 1];
		vAddProd(&this->points[this->pointCount], &this->endDirection, 2.7777777f * g_step);
		if (this->owner->IsSoundHandlePlaying(this->handle)) {
			this->owner->MoveSoundHandle(this->handle, &this->points[this->pointCount]);
		} else {
			this->handle = this->owner->RunCallback(0x26, &this->points[this->pointCount]);
		}
		if ((UINT)++this->pointCount >= 0x12B) {
			this->pointCount = 0x12B;
			this->DeleteEffects();
			return 2;
		}
	} else if ((UINT)this->pointCount > 1) {
		vAddProd(&this->points[this->pointCount - 1], &this->endDirection, 2.7777777f * g_step);
	}
	// the first point must be complete before testing against the start
	if ((g_step == 1.0f || (UINT)this->pointCount > 2) && this->IsArmClosed()) {
		this->DeleteEffects();
		return 3;
	}
	if (distance < 30.0f) {
		return 1;
	}
	return 0;
}

// Address: 0x000D38D0
// Takes count points off the end of the arm. If that would cut into the walked part, resets it to one point.
void CArmKaijin::ShortenArm(UINT count) {
	if ((UINT)this->pointCount > this->walkIndex + count) {
		count = TickWhole(TickRest(this, 161), (float)count);
		this->pointCount -= count;
		if (count != 0) {
			vDiff(&this->endDirection, &this->points[this->pointCount + 1], &this->points[this->pointCount]);
			vNormalized(&this->endDirection, &this->endDirection);
		}
		if (!g_frame) {
		} else if (this->owner->IsSoundHandlePlaying(this->handle)) {
			this->owner->MoveSoundHandle(this->handle, &this->points[this->pointCount]);
		} else {
			this->handle = this->owner->RunCallback(0x26, &this->points[this->pointCount]);
		}
		if ((UINT)this->pointCount < 1) {
			this->pointCount = 1;
		}
	} else {
		this->pointCount = 1;
		this->owner->flags &= ~0x8000000;
		this->DeleteEffects();
		this->owner->StopSoundHandle(&this->handle);
	}
}

// Address: 0x000D39C0
// Makes the component and gives the object its sound callback
void __cdecl MakeArmKaijin(CMissionObject * object, MissionRecord * record) {
	CArmKaijin * machine = new CArmKaijin(object);
	object->m_ActFlag = (eACTFLAG)(object->m_ActFlag | 0x100);
	machine->owner = object;
	machine->waypoints = (WalkPoint *)record->data;
	machine->waypointCount = record->count;
	object->walker = machine;
	object->callback = PlayArmKaijinSound;
}

// The states. Each ends with ReactToBodyHit. 0x84 counts the stages of a cycle and 0x88 is the walk mode (both
// overlap the first trail points while the component stands).

