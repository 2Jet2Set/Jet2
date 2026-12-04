/* JSRF Decompilation: JSRF/Actor/CTrailWalker.cpp
Object 0x000D1440-0x000D446F: the component CTrailWalker (vtable 0x001CE450,
0x1000 bytes) of a mission object, derived from the abstract base CMissionComponent_MAYBE
(vtable 0x001CE304), and the callback of its factory, up to the scalar deleting
destructor 0x000D3A40 and the states 0x000D3A60 ... 0x000D4440 behind it.
*/

#include <string.h>
#include "CTrailWalker.hpp"
#include "../Files/Files.hpp"

// The tag of the component (0x216830) and the marks it points at
extern TagData g_trailTag;
extern float g_tagMark_MAYBE[42];

extern ColliderSphere g_trailBodySphere;
extern ColliderSphere g_trailFootSphere;
extern D3DVECTOR4 g_trailOrigin;
extern D3DVECTOR g_trailUp;
extern D3DVECTOR g_trailSide;
extern D3DVECTOR g_effectPoints[3];
extern GrindPathNode g_railStartNode;
// Address: 0x000D1440
// Status: matching
// The sound for an event of the owner: 8 and 10 pick one of a few at random
// by the random generator of the player's sounds. Every case sets the id (VC7
// copies the tail into the constant cases with the id in ecx); the test is
// `id != -1` so that the -1 return goes last.
int __cdecl RequestEventSound(int event, int position) {
	int sound = g_missionGeometry->GetSoundGroup(0xB);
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
		return g_missionPlayer->RequestSound(sound, id, (D3DVECTOR *)position);
	}
	return -1;
}

// Address: 0x000D15D0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// The second 1 is stored behind the first 1.0f: the two constants are then
// in use together and cannot share ecx, so the 1 takes edx and leaves ecx to
// the zero of the cleared rotation. The angle is copied in one statement and
// takes the scratch register in turn.
// State 0: takes the owner's place and turn and starts the walk.
void CTrailWalker::State0() {
	D3DVECTOR * start = &this->owner->home;
	this->position = *start;
	this->owner->position = *start;
	this->owner->verticalSpeed = 0;
	this->owner->speed = 0;
	this->owner->angles = this->owner->homeAngles;
	this->owner->timer = 0;
	this->owner->flags = 0;
	this->points[0].y = 0.0f;
	this->angle = *(int *)&this->owner->angles.y;
	this->state = STATE_ADVANCE_STAGE;
	this->pickupsSpawned = 0;
	this->counter = 0;
	this->points[0].x = 0.0f;
	this->previous = 0;
	this->motion = MOTION_WALK;
	this->trailBone = 0xE;
	memset(&this->rotation, 0, sizeof(this->rotation));
	this->waypointIndex = 1;
	this->rotation.axis[1] = 1.0f;
	this->waypointStep = 1;
	this->blink = 1.0f;
	this->fade = 1.0f;
	this->pointReleasePending = 0;
	this->blinkCount = 0;
	this->light = g_lightStack.LightValue(&this->owner->position, -1);
}

// Address: 0x000D16D0
// Status: matching
void CTrailWalker::Fall() {
	this->position.y += this->owner->verticalSpeed;
	if (this->phase == 2) {
		this->state = STATE_TOGGLE_ANIMATION;
		this->motion = MOTION_CHOSEN_LOOP;
	}
}

// Address: 0x000D1700
// Status: matching
void CTrailWalker::WaitForMotionEnd() {
	if (this->motion != MOTION_CHOSEN_ONCE) {
		this->state = STATE_TOGGLE_ANIMATION;
	}
}

// Address: 0x000D1720
// Status: matching
// Toggles trailBone between 0xE and 0x12 (VC7 lowers the select to sete/lea).
void CTrailWalker::ToggleAnimation() {
	this->state = STATE_ADVANCE_STAGE;
	this->trailBone = (this->trailBone == 0xE) ? 0x12 : 0xE;
}

// Address: 0x000D1750
// Status: matching
void CTrailWalker::FadeOut() {
	if (this->motion == MOTION_HOLD_LAST_FRAME) {
		if (this->fade > 0.0f) {
			this->fade -= 0.0055555557f;
			if (this->fade < 0.0f) {
				this->fade = 0.0f;
			}
		}
		if (++this->counter >= 4) {
			this->counter = 0;
			if (this->blinkCount & 1) {
				this->blink = this->fade;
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
// Status: matching
// Quality: stand-in (the trail flag is read as an int through a cast over a float of the first point, and enters the arm of the boosting player by a goto, for the order of the two arms)
// The trail flag jumps into the arm of the mask 2 and the player test falls into it: written with ||, VC7 lays the other
// arm first. The bounds are copied field by field (the struct copy goes through a pointer), PathBounds is the
// CSysColiManager method.
// The collision queries of the frame: a box around the last segment of the
// trail (states 4 and 14) or around the walk of the owner, the body sphere
// (against the stage and, on the trail or while the player boosts, the
// player) and, while the trail is out, the collision object of the trail:
// its points up to the end, then the trail continued along endDirection, and before
// the walk the points behind it.
void CTrailWalker::QueryCollisions() {
	int state = this->state;
	if (state == STATE_EXTEND_TRAIL || state == STATE_EXTEND_TRAIL_TO_PLAYER) {
		UINT count = this->count;
		if (count > 1) {
			this->bounds[0].x = this->points[count - 1].x;
			this->bounds[0].y = this->points[count - 1].y;
			this->bounds[0].z = this->points[count - 1].z;
			this->bounds[1].x = this->points[count].x;
			this->bounds[1].y = this->points[count].y;
			this->bounds[1].z = this->points[count].z;
		} else {
			this->bounds[0].x = this->owner->position.x;
			this->bounds[0].y = this->owner->position.y;
			this->bounds[0].z = this->owner->position.z;
			this->bounds[1].x = this->points[count].x;
			this->bounds[1].y = this->points[count].y;
			this->bounds[1].z = this->points[count].z;
		}
		g_collisionManager.makeAABB(&this->query.bounds, this->bounds, 2, 4.0f);
		g_collisionManager.addQuery(&this->query, -1);
	} else if (state != STATE_5 && ((this->owner->flags & 0x80) || this->owner->speed != 0.0f ||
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
		CPlayer * player;
		if (*(int *)&this->points[0].y != 0) {
			goto hard;
		}
		player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
		if (player != NULL && player->boostTimer > 0) {
		hard:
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
		g_collisionManager.setupSphereCollider(this->body.collider, &g_trailBodySphere);
		PopMatrix();
		g_collisionManager.addColliderSphereQuery(&this->body);
	} else {
		if (this->owner->playerDistance < 100.0f) {
			PushMatrix();
			this->models[0]->Animate(this->pose1, 0.0f);
			this->models[0]->LoadMeshMatrix(9);
			g_collisionManager.setupSphereCollider(this->body.collider, &g_trailBodySphere);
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
				if (i < this->count) {
					object->nodes[0][i].pos = this->points[i + 1];
					object->nodes[1][i].pos = this->points[i + 1];
				} else {
					D3DVECTOR point = this->points[this->count];
					vAddProd(&point, &this->endDirection, (float)(UINT)(i - this->count + 1) * 0.01f);
					object->nodes[0][i].pos = point;
					object->nodes[1][i].pos = point;
				}
			}
			D3DVECTOR back;
			vInverse(&back, &this->startDirection);
			for (int j = this->walkIndex - 1; j >= 0; j--) {
				D3DVECTOR point = this->points[this->walkIndex + 1];
				vAddProd(&point, &back, (float)j * 0.01f);
				object->nodes[0][j].pos = point;
				object->nodes[1][j].pos = point;
			}
			g_collisionManager.PathBounds(&object->bounds, object->nodes[0], object->nodeCnt);
			g_collisionManager.SetRailActive(this->rail, TRUE);
		}
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->points[this->count].x);
		g_collisionManager.setupSphereCollider(this->feet.collider, &g_trailFootSphere);
		g_collisionManager.addColliderSphereQuery(&this->feet);
		PopMatrix();
	} else {
		g_collisionManager.SetRailActive(this->rail, FALSE);
	}
}

// Address: 0x000D1D30
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// The move of the frame against the stage: on the trail (states 4 and 14) the
// end of the trail is put on what the box query hit, 5 units out along its
// normal; on a hit that the owner marks (0x2000000) an effect is played,
// otherwise the trail direction (endDirection) is reflected off the normal. While
// walking, the owner is put on the floor below it (or falls, clamped), then
// it takes the place of the component, and while the trail is out the start
// of the trail and its direction follow the model. Each kind of hit has its
// own copy of the push-out and the copies of the normal and the point; VC7
// merges them back into one tail (the 5.0 pushed before the test, ebp saved
// before the branch). The new direction is copied field by field (a struct
// copy goes through a pointer for all three stores).
void CTrailWalker::ResolveCollisions() {
	void * hit;
	int state = this->state;
	if (state == STATE_EXTEND_TRAIL || state == STATE_EXTEND_TRAIL_TO_PLAYER) {
		if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
			SegmentHits hits;
			if (g_collisionManager.TraceSweptSphere(&this->query.results, &this->bounds[0], &this->bounds[1], 4.0f, &hits, 0xFFFF, 0, -1)) {
				D3DVECTOR * point;
				D3DVECTOR * normal;
				if (g_collisionManager.NearestContact(&hits, &hit) == 0) {
					SegmentStageHit * stage = (SegmentStageHit *)hit;
					point = &stage->point;
					this->points[this->count] = *point;
					normal = &stage->normal;
					vAddProd(&this->points[this->count], normal, 5.0f);
					this->normal = *normal;
					this->hitPoint = *point;
				} else {
					SegmentObjectHit * object = (SegmentObjectHit *)hit;
					point = &object->tri.point;
					this->points[this->count] = *point;
					normal = &object->tri.normal;
					vAddProd(&this->points[this->count], normal, 5.0f);
					this->normal = *normal;
					this->hitPoint = *point;
				}
				UINT flags = this->owner->flags;
				if (flags & 0x2000000) {
					this->owner->flags = flags | 0x4000000;
					CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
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
	} else if (state != STATE_5 && ((this->owner->flags & 0x80) || this->owner->speed != 0.0f ||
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
		this->owner->verticalSpeed = this->owner->verticalSpeed - 0.055555556f;
		if (this->owner->verticalSpeed < -1.388888836f) {
			this->owner->verticalSpeed = -1.388888836f;
		}
		this->owner->flags |= 0x80;
	}
placed:
	this->owner->position = this->position;
	if (this->owner->flags & 0x8000000) {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		Rotate(&this->rotation);
		RotateY(*(int *)&this->owner->angles.y + 0x8000);
		this->models[1]->Animate(this->pose1, 0.0f);
		this->models[1]->LoadMeshMatrix(this->trailBone);
		TransformVertex(&this->points[1].x, &g_trailOrigin.x);
		TransformNormal(&this->startDirection.x, &g_trailUp.x);
		PopMatrix();
	}
}

// Address: 0x000D2120
// Status: matching
BOOL CTrailWalker::TurnTo(D3DVECTOR * target, int step) {
	D3DVECTOR direction;
	vDiff(&direction, target, &this->owner->position);
	Angles angles = *(Angles *)&this->owner->angles;
	g_missionGeometry->TurnTowards(&angles.x, &direction, step);
	*(int *)&this->owner->angles.y = angles.y;
	return this->angle == angles.y;
}

// Address: 0x000D2190
// Status: matching
// Turns the owner toward the target by at most step and tells whether it faces
// it within limit. The original copies the yaw over angles.x after the
// conversion (the store at +0x47; nothing reads it), which also fixes the
// order of the first loads.
BOOL CTrailWalker::TurnToward(D3DVECTOR * target, int step, int limit) {
	D3DVECTOR direction;
	vDiff(&direction, target, &this->owner->position);
	Angles angles;
	g_missionGeometry->TurnTowards(&angles.x, &direction, 0x8000);
	angles.x = angles.y;
	*(int *)&this->owner->angles.y = g_missionGeometry->MoveAngleTowards(*(int *)&this->owner->angles.y, angles.y, step);
	int difference = g_missionGeometry->AngleDifference(angles.y, this->angle);
	return max(difference, -difference) < limit;
}

// Address: 0x000D2220
// Status: matching
BOOL CTrailWalker::IsTrailClosed() {
	if (DistanceXZ(&this->owner->position.x, &this->points[this->count].x) < 4.0f) {
		float height = this->points[this->count].y - this->owner->position.y;
		if (height > -4.0f && height < 20.0f) {
			return TRUE;
		}
	}
	for (int i = 0; i < this->count - 10; i++) {
		if (vDist(&this->points[1 + i], &this->points[this->count]) < 2.0f) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x000D22E0
// Status: matching
// Draws the trail: the bones of the trail model (models[4]) are set from the
// points of the trail, each turned from the model's down {0, -1, 0} to the
// direction toward the next point (the last ones toward endDirection), 20 bones per
// draw of the model; the first draw starts at the bone that keeps the trail's
// end on bone 20. Then the end pieces and the head are drawn (models 3 or 5
// by the trail bone, and model 2 with the other one below it).
// The bone index k is declared with its 0 before the first bone is computed
// (k in ebx, the length in ebp); the end of the trail is copied field by
// field, and both directions share one dot and one rotation.
void CTrailWalker::DrawTrail() {
	Progress * trail = this->models[4];
	UINT i = this->walkIndex + 1;
	int length = this->count - this->walkIndex - 1;
	MGLROTATE rotation;
	trail->stage1AlphaOffset = this->light;
	float dot = vDot(&this->startDirection, &g_trailUp);
	PushMatrix();
	SetTranslateTransformedCoord(&this->points[1].x);
	if (FAbs(dot) < 0.999f) {
		vVecProd((D3DVECTOR *)rotation.axis, &g_trailUp, &this->startDirection);
		vNormalized((D3DVECTOR *)rotation.axis, (D3DVECTOR *)rotation.axis);
		rotation.angle = ASin(dot);
		Rotate(&rotation);
	} else if (dot < 0.0f) {
		*(D3DVECTOR *)rotation.axis = g_trailSide;
		rotation.angle = 0x8000;
		Rotate(&rotation);
	}
	int k = 0;
	int first = 20 - length % 19;
	for (; k < first; k++) {
		PushMatrix();
		TranslateTransformed(trail->meshes[k].nodeMatrix.m);
		StoreMatrix(trail->matrices[k].m);
		PopMatrix();
	}
	PopMatrix();
	while (i < (UINT)this->count) {
		for (; k < 20; i++, k++) {
			D3DVECTOR direction;
			if (i < (UINT)this->count - 2) {
				vDiff(&direction, &this->points[i + 2], &this->points[i + 1]);
			} else {
				direction.x = this->endDirection.x;
				direction.y = this->endDirection.y;
				direction.z = this->endDirection.z;
			}
			vNormalized(&direction, &direction);
			dot = vDot(&direction, &g_trailUp);
			PushMatrix();
			SetTranslateTransformedCoord(&this->points[i + 1].x);
			if (FAbs(dot) < 0.999f) {
				vVecProd((D3DVECTOR *)rotation.axis, &g_trailUp, &direction);
				vNormalized((D3DVECTOR *)rotation.axis, (D3DVECTOR *)rotation.axis);
				rotation.angle = ASin(dot);
				Rotate(&rotation);
			} else if (dot < 0.0f) {
				MGLROTATE flip;
				*(D3DVECTOR *)flip.axis = g_trailSide;
				flip.angle = 0x8000;
				Rotate(&flip);
			}
			TranslateTransformed(trail->meshes[k].nodeMatrix.m);
			StoreMatrix(trail->matrices[k].m);
			PopMatrix();
		}
		trail->SetShaderConstants();
		trail->DrawAt(trail);
		PushMatrix();
		trail->LoadMeshMatrix(0x13);
		StoreMatrix(trail->matrices[0].m);
		PopMatrix();
		k = 1;
	}
	PushMatrix();
	trail->LoadMeshMatrix(0x13);
	if (this->trailBone == 0x12) {
		this->models[3]->stage1AlphaOffset = this->light;
		this->models[3]->Draw(0, 0);
	} else {
		this->models[5]->stage1AlphaOffset = this->light;
		this->models[5]->Draw(0, 0);
	}
	Progress * other;
	if (this->trailBone == 0x12) {
		this->models[1]->LoadMeshMatrix(0xE);
		other = this->models[5];
	} else {
		this->models[1]->LoadMeshMatrix(0x12);
		other = this->models[3];
	}
	SetTranslateTransformedCoord(&g_trailOrigin.x);
	this->models[2]->stage1AlphaOffset = this->light;
	this->models[2]->Draw(0, 0);
	TranslateY(-1.271f);
	other->Draw(0, 0);
	PopMatrix();
}

// Address: 0x000D26C0
// Status: matching
void CTrailWalker::CreateEffects() {
	if (this->trailBone == 0xE) {
		this->models[1]->LoadMeshMatrix(13);
	} else {
		this->models[1]->LoadMeshMatrix(17);
		RotateY(0x8000);
	}
	D3DVECTOR vertex;
	TransformVertex(&vertex.x, &g_effectPoints[0].x);
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (effects != NULL) {
		effects->CreateEffect(0x49, &vertex, NULL);
	}
	TransformVertex(&vertex.x, &g_effectPoints[1].x);
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (effects != NULL) {
		effects->CreateEffect(0x49, &vertex, NULL);
	}
	TransformVertex(&vertex.x, &g_effectPoints[2].x);
	effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (effects != NULL) {
		effects->CreateEffect(0x49, &vertex, NULL);
	}
}

// Address: 0x000D27A0
// Status: matching
void CTrailWalker::DeleteEffects() {
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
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
// Status: matching
// Quality: stand-in (the sphere reached by a raw byte offset, and the extra model read through void pointer casts)
CTrailWalker::CTrailWalker(CFlock * owner) {
	EnemyFile * file = (EnemyFile *)FileGet(eFILETYPE_ENEMY, 0xB, 0, 0);
	this->models = file->models;
	this->animations = (Motion * *)file->animation;
	this->layerIndex_MAYBE = 6;
	this->boundSphere = *(D3DVECTOR4 *)((BYTE *)this->models[0]->secondMesh + 0x54);
	this->state = STATE_0;
	this->previous = 0;
	this->motion = MOTION_WALK;
	this->phase = 0;
	this->frame = 0;
	this->overlayFrame = 0;
	this->blendFrame = 0;
	this->animation = this->animations[0x2C];
	this->overlay = 0;
	this->blend = 0;
	this->second = 1;
	this->pose1 = NewAnimation(this->animations[0], 1);
	this->pose2 = NewAnimation(this->animations[0], 1);
	this->pose3 = NewAnimation(this->animations[0], 1);
	PoseTreeAtTime(this->models[0]->meshes, this->pose1, 0, this->animation, 0.0f);
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = 0x13F;
	this->body.collider = g_collisionManager.createColliderSphere(&g_trailBodySphere);
	this->body.mask1 = 2;
	this->body.mask2 = 1;
	this->body.results = NULL;
	this->feet.collider = g_collisionManager.createColliderSphere(&g_trailFootSphere);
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
		this->tag = g_lpTagManager.registerTag_MAYBE((TagData *)&g_trailTag, -1, -1, TRUE, 6.0f, 2, owner->m_ActID, -1);
		g_lpTagManager.SetTagActive(this->tag, FALSE);
		this->pointId = g_pointRegistry.AddMember(1, FALSE, -1, -1);
	} else {
		this->tag = -1;
		this->pointId = -1;
	}
	this->pointReleasePending = 0;
	this->tagFraction = 0.0f;
	this->tagFrame_MAYBE = 0.0f;
	void * * extra = (void * *)FileGet(eFILETYPE_ENEMY, 0x12, 0, 0);
	if (extra != NULL) {
		this->extraModel = (Progress *)*(void * *)*extra;
	} else {
		this->extraModel = NULL;
	}
	this->handle = -1;
}

// Address: 0x000D3A40
// Status: matching
// CTrailWalker::`scalar_deleting_destructor', generated with the vtable.

// The axes that the trail is tilted by: up {0, -1, 0} (0x002168E8; the model's
// down) and {1, 0, 0} (0x002168F4), and the point of the model that the trail
// starts from (0x00216900)

// Address: 0x00216830
TagData g_trailTag = { { { { -30.0f, -39.999996f, -30.0f }, { 30.0f, -39.999996f, -30.0f }, { 30.0f, -39.999996f, 30.0f }, { -30.0f, -39.999996f, 30.0f }, { 30.0f, -39.999996f, -30.0f }, { -30.0f, 40.000004f, -30.0f } }, { { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } } }, { 0.0f, 27.02425f, 0.018336f }, { { (UINT)g_tagMark_MAYBE }, 1 }, (eTAGTYPE)0, 0, { 0 }, { 0 }, { 0 } };

// Address: 0x002168E8
D3DVECTOR g_trailUp = { 0.0f, -1.0f, 0.0f };
// Address: 0x002168F4
D3DVECTOR g_trailSide = { 1.0f, 0.0f, 0.0f };
// Address: 0x00216900
D3DVECTOR4 g_trailOrigin = { 0.0f, -1.5478f, 0.0f, 0.0f };

// The two spheres of the colliders: the body (two parts, 0x00216910) and the
// feet (one part, 0x00216970)
// Address: 0x00216910
static ColliderSpherePart g_trailBodyParts[2] = {
	{ { 0.0f, 5.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0xB },
	{ { 0.0f, -5.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0xB }
};
// Address: 0x00216958
ColliderSphere g_trailBodySphere = { g_trailBodyParts, 2, { 0.0f, 0.0f, 0.0f, 10.0f } };
// Address: 0x00216970
static ColliderSpherePart g_trailFootPart = { { 0.0f, 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, 5, 0xB };
// Address: 0x00216994
ColliderSphere g_trailFootSphere = { &g_trailFootPart, 1, { 0.0f, 0.0f, 0.0f, 3.0f } };

// Four corners {-0.9, +-0.58, +-0.58} (0x002169AC; nothing in this object
// reads them)
// Address: 0x002169AC
D3DVECTOR g_boxCorners_MAYBE[4] = { { -0.9f, -0.58f, -0.58f }, { -0.9f, -0.58f, 0.58f }, { -0.9f, 0.58f, -0.58f }, { -0.9f, 0.58f, 0.58f } };

typedef void (CTrailWalker::*TrailWalkerState)();

// The states by their number (the field at 0x08). 0x000D4440 is listed for
// states 22 and 26.
// Address: 0x002169E0
TrailWalkerState g_trailStates[28] = {
	&CTrailWalker::State0, &CTrailWalker::AdvanceStage, &CTrailWalker::WaitForTurn, &CTrailWalker::StartTrail,
	&CTrailWalker::ExtendTrail, &CTrailWalker::State5, &CTrailWalker::RetractTrail, &CTrailWalker::ReturnToWalk,
	&CTrailWalker::WalkTrail, &CTrailWalker::Fall, &CTrailWalker::WaitForMotionEnd, &CTrailWalker::ToggleAnimation,
	&CTrailWalker::WaitForFacing, &CTrailWalker::StartTrailAtPlayer, &CTrailWalker::ExtendTrailToPlayer, &CTrailWalker::WaitForCounter,
	&CTrailWalker::RetractTrailSlowly, &CTrailWalker::RetractClosedTrail, &CTrailWalker::ReturnToStage, &CTrailWalker::RecoverB,
	&CTrailWalker::RecoverA, &CTrailWalker::KnockedDownA, &CTrailWalker::WaitKnockedDown, &CTrailWalker::KnockedDownB,
	&CTrailWalker::WaitKnockedDownB, &CTrailWalker::ThrownUp, &CTrailWalker::WaitKnockedDown, &CTrailWalker::FadeOut
};

// The points that the effects of the walk are put at (0x00216A50) and the
// point that the trail of the collision object starts with (0x00216A74)
// Address: 0x00216A50
D3DVECTOR g_effectPoints[3] = {
	{ -1.2f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, -1.3f },
	{ 0.0f, 0.0f, 1.3f }
};
// Address: 0x00216A74
GrindPathNode g_railStartNode = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };

// Address: 0x000D2AA0
// Status: matching
CTrailWalker::~CTrailWalker() {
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
	operator_delete_wrapper(this->pose1);
	operator_delete_wrapper(this->pose2);
	operator_delete_wrapper(this->pose3);
}

// Address: 0x000D3A60
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
void CTrailWalker::AdvanceStage() {
	this->counter++;
	if (this->counter >= 0x3C) {
		UINT stage = *(UINT *)&this->points[0].x;
		if (stage != 0) {
			if (this->owner->playerDistance < 400.0f) {
				this->state = STATE_WAIT_FOR_FACING;
				*(int *)&this->points[0].z = 0x168;
				if (stage < 3) {
					*(UINT *)&this->points[0].x = stage + 1;
				} else {
					*(UINT *)&this->points[0].x = 0;
				}
				this->counter = 0;
				if (!(this->owner->flags & 0x10000000)) {
					this->owner->flags |= 0x10000000;
					this->owner->RunCallback(8, (int)&this->owner->position);
				}
			} else if (this->counter >= 0x258) {
				*(UINT *)&this->points[0].x = 0;
			}
		} else {
			this->state = STATE_WAIT_FOR_TURN;
			*(UINT *)&this->points[0].x = 1;
			this->counter = 0;
		}
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3B30
// Status: matching
// Quality: stand-in (the trail flag read as an int through a cast over a float of the first point, the waypoint reached by a raw stride of 0x18, and the target assigned by a comma expression inside the condition only for the register its address forms in)
// The target is assigned inside the condition: a plain argument expression or a
// local initialized up front forms the address in edx, not eax.
void CTrailWalker::WaitForTurn() {
	D3DVECTOR * target;
	if (*(int *)&this->points[0].y == 1
	    || (target = (D3DVECTOR *)(this->waypoints + this->waypointIndex * 0x18), this->TurnTo(target, 0x222))) {
		this->state = STATE_START_TRAIL;
		this->motion = MOTION_BEFORE_TRAIL;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3B80
// Status: matching
void CTrailWalker::StartTrail() {
	if (this->phase == 2) {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		RotateY(((int *)&this->owner->angles)[1] + 0x8000);
		this->models[1]->Animate(this->pose1, 0.0f);
		this->models[1]->LoadMeshMatrix(this->trailBone);
		TransformVertex(&this->points[1].x, &g_trailOrigin.x);
		TransformNormal(&this->endDirection.x, &g_trailUp.x);
		this->CreateEffects();
		PopMatrix();
		this->count = 1;
		this->walkIndex = 0;
		this->extendSpeed_MAYBE = 0.0f;
		this->state = STATE_EXTEND_TRAIL;
		this->motion = MOTION_EXTEND_TRAIL;
		this->owner->flags |= 0x8000000;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3C50
// Status: matching
// Quality: stand-in (the trail flag written as an int through a cast over a float of the first point, and the waypoint reached by a raw stride of 0x18)
void CTrailWalker::ExtendTrail() {
	D3DVECTOR * target = (D3DVECTOR *)(this->waypoints + this->waypointIndex * 0x18);
	CFlock * owner = this->owner;
	if (!(owner->flags & 0x4000000)) {
		switch (this->AddTrailPoint(target, 0)) {
		case 0:
		case 3:
			this->owner->flags &= ~0x2000000;
			break;
		case 1:
			this->owner->flags |= 0x2000000;
			break;
		case 2:
			this->state = STATE_RETRACT_TRAIL;
			this->owner->flags &= ~0x6000000;
			break;
		}
		this->ReactToBodyHit();
		return;
	}
	this->position = this->points[this->walkIndex + 1];
	this->state = STATE_5;
	this->motion = MOTION_ON_TRAIL;
	owner->flags &= ~0x6000000;
	if (this->normal.y > 0.7f) {
		*(int *)&this->points[0].y = 0;
	} else if (this->normal.y < -0.7f) {
		*(int *)&this->points[0].y = 2;
	} else {
		*(int *)&this->points[0].y = 1;
	}
	this->DeleteEffects();
	this->owner->StopSoundHandle(&this->handle);
}

// Address: 0x000D3D80
// Status: matching
void CTrailWalker::RetractTrail() {
	this->ShortenTrail(3);
	if ((UINT)this->count <= 1) {
		this->state = STATE_RETURN_TO_WALK;
		this->motion = MOTION_RETRACTED;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3DB0
// Status: matching
// Quality: stand-in (the stage written as an int through a cast over a float of the first point)
void CTrailWalker::ReturnToWalk() {
	if (this->phase == 2) {
		this->state = STATE_ADVANCE_STAGE;
		*(int *)&this->points[0].x = 0;
		this->counter = 0x3C;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3DE0
// Status: matching
// Walks the trail point by point; at the end, on phase 2, steps waypointIndex by
// waypointStep with wrap-around in waypointCount. The original stores the index three
// times (sum, wrapped below, clipped above): the clip reads the member back
// (with a local VC7 drops the middle store), and the one call of ShortenTrail
// after the if/else puts `push 3` before `mov ecx, esi` as in the original.
void CTrailWalker::WalkTrail() {
	UINT index = this->walkIndex;
	if (index < (UINT)(this->walkEnd - 1)) {
		this->walkIndex = ++index;
		this->position = this->points[index + 1];
		this->TurnTo(&this->position, 0x222);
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
	this->ShortenTrail(3);
}

// Address: 0x000D3EB0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
void CTrailWalker::WaitForFacing() {
	if (*(int *)&this->points[0].y == 1 || this->TurnToward(&g_missionPlayer->playerPosition, 0x222, 0x1555)) {
		this->count = 1;
		this->walkIndex = 0;
		this->extendSpeed_MAYBE = 0.0f;
		this->state = STATE_START_TRAIL_AT_PLAYER;
		this->motion = MOTION_BEFORE_TRAIL_AT_PLAYER;
		this->owner->RunCallback(10, (int)&this->owner->position);
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3F20
// Status: matching
void CTrailWalker::StartTrailAtPlayer() {
	if (this->phase == 2) {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		RotateY(((int *)&this->owner->angles)[1] + 0x8000);
		this->models[1]->Animate(this->pose1, 0.0f);
		this->models[1]->LoadMeshMatrix(this->trailBone);
		TransformVertex(&this->points[1].x, &g_trailOrigin.x);
		TransformNormal(&this->endDirection.x, &g_trailUp.x);
		this->CreateEffects();
		PopMatrix();
		this->state = STATE_EXTEND_TRAIL_TO_PLAYER;
		this->motion = MOTION_EXTEND_TRAIL_TO_PLAYER;
		this->owner->flags |= 0x8000000;
		this->owner->RunCallback(0xC, (int)&this->owner->position);
	}
	this->ReactToBodyHit();
}

// Address: 0x000D3FE0
// Status: matching
void CTrailWalker::ExtendTrailToPlayer() {
	D3DVECTOR target = g_missionPlayer->playerPosition;
	if (!(this->owner->flags & 0x2000000)) {
		target.y += 10.0f;
	}
	if (!(this->owner->flags & 0x4000000)) {
		switch (this->AddTrailPoint(&target, 0)) {
		case 0:
			this->owner->flags &= ~0x2000000;
			this->ReactToBodyHit();
			return;
		case 1:
			this->owner->flags |= 0x2000000;
			this->ReactToBodyHit();
			return;
		case 2:
			this->state = STATE_WAIT_FOR_COUNTER;
			this->motion = MOTION_HOLD_TRAIL;
			this->owner->flags &= ~0x6000000;
			this->counter = 0;
			this->owner->StopSoundHandle(&this->handle);
			this->ReactToBodyHit();
			return;
		case 3:
			this->state = STATE_RETRACT_CLOSED_TRAIL;
			this->motion = MOTION_RETRACT_TRAIL;
			this->owner->flags &= ~0x6000000;
			this->counter = 0;
			break;
		}
		this->ReactToBodyHit();
		return;
	}
	this->state = STATE_WAIT_FOR_COUNTER;
	this->motion = MOTION_HOLD_TRAIL;
	this->owner->flags &= ~0x6000000;
	this->counter = 0;
	this->DeleteEffects();
	this->owner->StopSoundHandle(&this->handle);
	this->owner->RunCallback(0x27, (int)&this->owner->position);
}

// Address: 0x000D4150
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
void CTrailWalker::WaitForCounter() {
	this->counter++;
	if (this->counter > *(int *)&this->points[0].z) {
		this->state = STATE_RETRACT_TRAIL_SLOWLY;
		this->motion = MOTION_RETRACT_TRAIL;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D4180
// Status: matching
void CTrailWalker::RetractTrailSlowly() {
	this->ShortenTrail(1);
	if ((UINT)this->count <= 1) {
		this->state = STATE_RETURN_TO_STAGE;
		this->motion = MOTION_RETRACTED;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D41B0
// Status: matching
void CTrailWalker::RetractClosedTrail() {
	this->ShortenTrail(3);
	if ((UINT)this->count <= 1) {
		this->state = STATE_RETURN_TO_STAGE;
		this->motion = MOTION_RETRACTED;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D41E0
// Status: matching
void CTrailWalker::ReturnToStage() {
	if (this->phase == 2) {
		this->state = STATE_ADVANCE_STAGE;
		this->motion = MOTION_WALK;
		this->counter = 0;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D4200
// Status: matching
// Quality: stand-in (the stage written as an int through a cast over a float of the first point)
void CTrailWalker::RecoverB() {
	this->owner->flags &= ~0x1000000;
	this->position.y += this->owner->verticalSpeed;
	if (this->motion != MOTION_RECOVER_B) {
		this->state = STATE_ADVANCE_STAGE;
		*(int *)&this->points[0].x = 0;
		this->counter = 0x3C;
		this->owner->flags &= ~0x8000;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D4250
// Status: matching
// Quality: stand-in (the stage written as an int through a cast over a float of the first point)
void CTrailWalker::RecoverA() {
	this->owner->flags &= ~0x1000000;
	this->position.y += this->owner->verticalSpeed;
	if (this->motion != MOTION_RECOVER_A) {
		this->state = STATE_ADVANCE_STAGE;
		*(int *)&this->points[0].x = 0;
		this->counter = 0x3C;
		this->owner->flags &= ~0x8000;
	}
	this->ReactToBodyHit();
}

// Address: 0x000D42A0
// Status: matching
void CTrailWalker::KnockedDownA() {
	this->position.y += this->owner->verticalSpeed;
	this->ShortenTrail(3);
	if (this->phase == 2 && !(this->owner->flags & 0x80)) {
		this->state = STATE_WAIT_KNOCKED_DOWN_A;
		this->motion = MOTION_LYING_A;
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
// Status: matching
void CTrailWalker::KnockedDownB() {
	this->position.y += this->owner->verticalSpeed;
	this->ShortenTrail(3);
	if (this->phase == 2 && !(this->owner->flags & 0x80)) {
		this->state = STATE_WAIT_KNOCKED_DOWN_B;
		this->motion = MOTION_LYING_B;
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
// Status: matching
void CTrailWalker::WaitKnockedDownB() {
	this->ShortenTrail(3);
	this->counter++;
	if (this->counter > 0x78) {
		this->state = STATE_RECOVER_B;
		this->motion = MOTION_RECOVER_B;
	}
}

// Address: 0x000D43D0
// Status: matching
// Quality: stand-in (the trail flag written as an int through a cast over a float of the first point)
void CTrailWalker::ThrownUp() {
	this->position.y += this->owner->verticalSpeed;
	this->ShortenTrail(3);
	if (!(this->owner->flags & 0x80)) {
		this->state = STATE_WAIT_THROWN;
		this->motion = MOTION_LYING_THROWN;
		*(int *)&this->points[0].y = 0;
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
// Status: matching
void CTrailWalker::WaitKnockedDown() {
	this->ShortenTrail(3);
	this->counter++;
	if (this->counter > 0x78) {
		this->state = STATE_RECOVER_A;
		this->motion = MOTION_RECOVER_A;
	}
}

// Address: 0x000D2B90
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// Slot 0: runs the state, poses the model at the component's place and turn,
// updates the trail and shows the tag while the player is near.
void CTrailWalker::Update() {
	this->angle = *(int *)&this->owner->angles.y;
	(this->*g_trailStates[this->state])();
	this->UpdateAnimation();
	PushIdentityMatrix();
	SetTranslateTransformedCoord(&this->position.x);
	Rotate(&this->rotation);
	RotateY(*(int *)&this->owner->angles.y + 0x8000);
	this->QueryCollisions();
	if (this->tag != -1 && !(this->owner->flags & 1)) {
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
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// Slot 1: the trail, then the tag: when the player has sprayed it, the
// component ends (state 0x1B); the point of the effect follows the model.
void CTrailWalker::LateUpdate_MAYBE() {
	this->ResolveCollisions();
	if (this->owner->flags & 0x2000) {
		return;
	}
	if (g_missionGeometry->UpdateTag((UINT *)&this->tag, &this->tagFrame_MAYBE, &this->tagFraction)) {
		this->owner->flags |= 0x2000;
		this->state = STATE_FADE_OUT;
		this->motion = MOTION_SPRAYED;
		this->counter = 0;
		this->owner->GiveBackCount(1);
		this->pointReleasePending = 1;
		this->owner->RunCallback(0x11, (int)&this->owner->position);
	} else {
		AddManagerPoint(this->owner->kind, &this->owner->position);
	}
	if (this->pointId != -1) {
		PushMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		Rotate(&this->rotation);
		RotateY(*(int *)&this->owner->angles.y + 0x8000);
		this->models[0]->Animate(this->pose1, 0.0f);
		this->models[0]->LoadMeshMatrix(9);
		D3DVECTOR place;
		TransformVertex(&place.x, NULL);
		PopMatrix();
		g_pointRegistry.SetPointPosition(this->pointId, &place);
	}
}

// Address: 0x000D2D80
// Status: matching
// Quality: stand-in (the sphere reached by a raw byte offset, and the trail flag read as an int through a cast over a float of the first point)
// Slot 2: draws the model (pass 8) with its shadow and the extra model, or
// takes the position of the model in view space (pass 7).
void CTrailWalker::Draw(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 8: {
		if (this->pointReleasePending != 0) {
			g_missionGeometry->ReleasePoint(&this->pointId);
			this->pointReleasePending = 0;
		}
		g_missionGeometry->UpdatePointSprite(this->pointId);
		Progress * model;
		if (this->owner->flags & 0x8000000) {
			model = this->models[1];
		} else {
			model = this->models[0];
		}
		PushMatrix();
		Rotate(&this->rotation);
		RotateY(*(int *)&this->owner->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility((FadeObject *)model, &this->boundSphere, 100.0f, 500.0f, 700.0f);
		if (this->visibility == 0) {
			PopMatrix();
		} else {
			if (this->visibility == 1) {
				model->flags |= 0x10;
				this->models[this->layerIndex_MAYBE]->flags &= ~0x10;
				this->models[this->layerIndex_MAYBE]->flags |= 0x10;
			} else if (this->visibility == 2) {
				model->flags |= 0x10;
				this->models[this->layerIndex_MAYBE]->flags &= ~0x10;
				this->models[this->layerIndex_MAYBE]->flags |= 0x10;
			} else {
				model->flags &= ~0x10;
				this->models[this->layerIndex_MAYBE]->flags &= ~0x10;
			}
			if (this->owner->flags & 0x8000) {
				g_missionGeometry->DrawTagProgress(this->tag);
			}
			((EnemyModel *)model)->tagGlowFrom_MAYBE = this->tagFraction;
			((EnemyModel *)model)->tagGlowTo_MAYBE = this->tagFrame_MAYBE;
			model->alphaOverride = this->blink * model->alphaOverride;
			model->stage1AlphaOffset = this->light;
			model->Draw(this->pose1, 0.0f);
			this->models[this->layerIndex_MAYBE]->alphaOverride = model->alphaOverride;
			this->models[this->layerIndex_MAYBE]->stage1AlphaOffset = this->light;
			this->models[this->layerIndex_MAYBE]->DrawAt(model);
			PopMatrix();
			if (this->extraModel != NULL && *(int *)&this->points[0].y == 0 && this->state != STATE_5 &&
				(this->visibility == 2 || this->visibility == 1)) {
				g_pMGameGLInterface->SetBlendFunc(0x306, 0);
				RotateY(g_missionPlayer->angle);
				this->extraModel->Draw(0, 0);
				g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			}
		}
		if (this->owner->flags & 0x8000000) {
			PopMatrix();
			this->DrawTrail();
			PushMatrix();
		}
		break;
	}
	case 7:
		TransformVertex(&this->boundSphere.x, (float *)((BYTE *)this->models[0]->secondMesh + 0x54));
		this->owner->m_fZ = this->boundSphere.z;
		break;
	}
}

// Address: 0x000D3040
// Status: matching
// Quality: stand-in (the sphere reached by a raw byte offset, and the trail flag read as an int through a cast over a float of the first point)
// Slot 3: as slot 2 without the sounds, the tag and the pose.
void CTrailWalker::DrawEvent_MAYBE(unsigned phase) {
	SetTranslateTransformedCoord(&this->owner->position.x);
	switch (phase) {
	case 8: {
		Progress * model;
		if (this->owner->flags & 0x8000000) {
			model = this->models[1];
		} else {
			model = this->models[0];
		}
		PushMatrix();
		Rotate(&this->rotation);
		RotateY(*(int *)&this->owner->angles.y + 0x8000);
		this->visibility = g_missionGeometry->GetVisibility((FadeObject *)model, &this->boundSphere, 100.0f, 500.0f, 700.0f);
		if (this->visibility == 0) {
			PopMatrix();
		} else {
			if (this->visibility == 1) {
				model->flags |= 0x10;
				this->models[this->layerIndex_MAYBE]->flags &= ~0x10;
				this->models[this->layerIndex_MAYBE]->flags |= 0x10;
			} else if (this->visibility == 2) {
				model->flags |= 0x10;
				this->models[this->layerIndex_MAYBE]->flags &= ~0x10;
				this->models[this->layerIndex_MAYBE]->flags |= 0x10;
			} else {
				model->flags &= ~0x10;
				this->models[this->layerIndex_MAYBE]->flags &= ~0x10;
			}
			((EnemyModel *)model)->tagGlowFrom_MAYBE = this->tagFraction;
			((EnemyModel *)model)->tagGlowTo_MAYBE = this->tagFrame_MAYBE;
			model->alphaOverride = this->blink * model->alphaOverride;
			model->stage1AlphaOffset = this->light;
			model->Draw(0, 0);
			this->models[this->layerIndex_MAYBE]->alphaOverride = model->alphaOverride;
			this->models[this->layerIndex_MAYBE]->stage1AlphaOffset = this->light;
			this->models[this->layerIndex_MAYBE]->DrawAt(model);
			PopMatrix();
			if (this->extraModel != NULL && *(int *)&this->points[0].y == 0 && this->state != STATE_5 &&
				(this->visibility == 2 || this->visibility == 1)) {
				g_pMGameGLInterface->SetBlendFunc(0x306, 0);
				RotateY(g_missionPlayer->angle);
				this->extraModel->Draw(0, 0);
				g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			}
		}
		if (this->owner->flags & 0x8000000) {
			PopMatrix();
			this->DrawTrail();
			PushMatrix();
		}
		break;
	}
	case 7:
		TransformVertex(&this->boundSphere.x, (float *)((BYTE *)this->models[0]->secondMesh + 0x54));
		this->owner->m_fZ = this->boundSphere.z;
		break;
	}
}

// Address: 0x000D32A0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// State 5: walks the trail one point a frame, turned to it and tilted to the
// slope; at the end it stands at 0xED4 and picks the next place (state 10),
// near the end of a short trail it stops (state 8).
void CTrailWalker::State5() {
	UINT next = ++this->walkIndex;
	if (next >= (UINT)this->count) {
		this->position = this->hitPoint;
		this->state = STATE_WAIT_FOR_MOTION_END;
		this->motion = MOTION_CHOSEN_ONCE;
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
	if (*(int *)&this->points[0].y == 0 && (int)(this->count - next) <= 0x18) {
		this->position = this->points[next + 1];
		this->TurnTo(&this->position, 0x222);
		this->rotation.angle = 0;
		this->state = STATE_WALK_TRAIL;
		this->motion = MOTION_TRAIL_END;
		this->walkEnd = this->count;
		return;
	}
	this->position = this->points[next + 1];
	this->TurnTo(&this->position, 0x222);
	PushIdentityMatrix();
	RotateY(*(int *)&this->owner->angles.y + 0x8000);
	this->models[1]->Animate(this->pose1, 0.0f);
	this->models[1]->LoadMeshMatrix(this->trailBone);
	D3DVECTOR up;
	TransformNormal(&up.x, &g_trailUp.x);
	PopMatrix();
	D3DVECTOR direction;
	vDiff(&direction, &this->points[this->walkIndex + 1], &this->points[this->walkIndex]);
	if (vNormalizedEx(&direction, &direction) > 0.0f) {
		float slope = vDot(&direction, &up);
		if (FAbs(slope) < 0.999f) {
			vVecProd((D3DVECTOR *)this->rotation.axis, &up, &direction);
			vNormalized((D3DVECTOR *)this->rotation.axis, (D3DVECTOR *)this->rotation.axis);
			this->rotation.angle = ASin(slope);
		}
	}
}

// Address: 0x000D34B0
// Status: matching
// Quality: stand-in (a member is read or written through a pointer cast to another type)
// When the body touches the stage: on the trail it bounces off and, if the
// player boosts, is knocked over to one side (states 0x15 and 0x17); off the
// trail it is thrown up (state 0x19).
void CTrailWalker::ReactToBodyHit() {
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
	int mode = *(int *)&this->points[0].y;
	if (mode == 0) {
		g_missionGeometry->ReflectContact(&this->hitDirection, (ColliderResult *)hit, 0.0f, 1.0f);
		if (this->hitDirection.x != 0.0f || this->hitDirection.z != 0.0f) {
			this->hitDirection.y = 0.0f;
			vNormalized(&this->hitDirection, &this->hitDirection);
		}
	} else {
		g_missionGeometry->DirectionFromAngles((int *)&this->owner->angles, &this->hitDirection.x);
		this->owner->flags |= 0x1000000;
		this->owner->verticalSpeed = 0.1f;
		this->state = STATE_THROWN_UP;
		this->motion = MOTION_THROWN_UP;
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->owner->position.x);
		Rotate(&this->rotation);
		RotateY(*(int *)&this->owner->angles.y + 0x8000);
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
	vVecProd(&side, (D3DVECTOR *)this->owner->offset, &this->hitDirection);
	if (side.y >= 0.0f) {
		this->owner->verticalSpeed = 0.92592591f;
		this->state = STATE_KNOCKED_DOWN_A;
		this->motion = MOTION_KNOCKED_DOWN_A;
	} else {
		this->owner->verticalSpeed = 0.92592591f;
		this->state = STATE_KNOCKED_DOWN_B;
		this->motion = MOTION_KNOCKED_DOWN_B;
	}
	this->owner->flags &= 0xF9FF7FFF;
	this->owner->flags |= 0x1000000;
	this->DeleteEffects();
	this->owner->RunCallback(0x10, (int)&this->owner->position);
}

// Address: 0x000D36A0
// Status: matching
// Adds a point to the trail towards target, turning the direction of the
// trail (endDirection) to it by at most 0x222; returns 2 when the trail is full, 3
// when it closes on itself, 1 when target is nearer than 30, else 0.
// unused is not read.
int CTrailWalker::AddTrailPoint(D3DVECTOR * target, int unused) {
	D3DVECTOR direction;
	vDiff(&direction, target, &this->points[this->count]);
	float distance = vNormalizedEx(&direction, &direction);
	if (0.0f < distance) {
		float cosine = vDot(&direction, &this->endDirection);
		if (FAbs(cosine) < 0.999f) {
			MGLROTATE turn;
			vVecProd((D3DVECTOR *)turn.axis, &this->endDirection, &direction);
			vNormalized((D3DVECTOR *)turn.axis, (D3DVECTOR *)turn.axis);
			int angle = ASin(cosine) & 0xFFFF;
			turn.angle = g_missionGeometry->MoveAngleTowards(0, angle, 0x222);
			PushMatrix();
			Rotate(&turn);
			TransformNormal(&this->endDirection.x, &this->endDirection.x);
			PopMatrix();
		} else if (cosine < 0.0f) {
			vInverse(&this->endDirection, &this->endDirection);
		}
	}
	this->points[this->count + 1] = this->points[this->count];
	this->extendSpeed_MAYBE += 0.027777778f;
	if (this->extendSpeed_MAYBE > 2.7777777f) {
		this->extendSpeed_MAYBE = 2.7777777f;
	}
	vAddProd(&this->points[this->count + 1], &this->endDirection, 2.7777777f);
	if (this->owner->IsSoundHandlePlaying(this->handle)) {
		this->owner->PlaySoundAt(this->handle, &this->points[this->count + 1]);
	} else {
		this->handle = this->owner->RunCallback(0x26, (int)&this->points[this->count + 1]);
	}
	if ((UINT)++this->count >= 0x12B) {
		this->count = 0x12B;
		this->DeleteEffects();
		return 2;
	}
	if (this->IsTrailClosed()) {
		this->DeleteEffects();
		return 3;
	}
	if (distance < 30.0f) {
		return 1;
	}
	return 0;
}

// Address: 0x000D38D0
// Status: matching
// Takes count points off the end of the trail and turns its direction to the
// new last segment; when the trail would get shorter than where the walk is,
// it is reset to one point.
void CTrailWalker::ShortenTrail(UINT count) {
	if ((UINT)this->count > this->walkIndex + count) {
		this->count -= count;
		vDiff(&this->endDirection, &this->points[this->count + 2], &this->points[this->count + 1]);
		vNormalized(&this->endDirection, &this->endDirection);
		if (this->owner->IsSoundHandlePlaying(this->handle)) {
			this->owner->PlaySoundAt(this->handle, &this->points[this->count + 1]);
		} else {
			this->handle = this->owner->RunCallback(0x26, (int)&this->points[this->count + 1]);
		}
		if ((UINT)this->count < 1) {
			this->count = 1;
		}
	} else {
		this->count = 1;
		this->owner->flags &= ~0x8000000;
		this->DeleteEffects();
		this->owner->StopSoundHandle(&this->handle);
	}
}

// Address: 0x000D39C0
// Status: matching
// Makes the component for a mission object and hands the object its sound
// callback.
void __cdecl MakeComponent(CFlock * object, MissionRecord * record) {
	CTrailWalker * machine = new CTrailWalker(object);
	object->m_ActFlag = (eACTFLAG)(object->m_ActFlag | 0x100);
	machine->owner = object;
	machine->waypoints = (DWORD)record->data;
	machine->waypointCount = record->count;
	object->walker = (CMissionMachine_MAYBE *)machine;
	object->callback = RequestEventSound;
}

// The states of the component (g_trailStates lists them by number). Each ends
// by running ReactToBodyHit, the part that all of them share. The word at 0x84
// counts the stages of a cycle, the word at 0x88 holds the mode of the walk
// (both are the first points of the trail while the component stands).

