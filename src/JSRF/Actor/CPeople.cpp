// CompileFlags: /Ogityb2 /GF /GX /Gy
/* CPeople: objects that follow a path and scatter when a player comes near. CPeopleList makes them from
a table. */

#include "CPeople.hpp"
#include "../Core/DrawDistance.hpp"
#include "../Core/TickRate.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../../MUSASHI/MMath.hpp"

float __cdecl fmin(float x, float y);
float __cdecl fmax(float x, float y);

static BOOL stepToEnd(Motion * animation, float * frame);

// Address: 0x000C2420
CPeople::CPeople(BYTE * record) {
	this->record = (PeoplePathRecord *)record;
	this->state = 0;
	this->kind = *record;
	this->lastVariant = 0;
	this->cameraDistance = 0.0f;
	this->next = NULL;
	this->flags = 2;
	memset(&this->query, 0, sizeof(this->query));
	this->query.mask = 0xC37;
}

// Address: 0x000C2470
CPeople::~CPeople() {
}

// Address: 0x000C2FE0
void CPeople::Draw() {
	TranslateCoord(&this->position.x);
	this->visibility = this->GetVisibility(g_peopleShared->models[this->kind]);
	if (this->visibility != 0 && !(this->flags & 2)) {
		if (this->visibility == 3) {
			CModel * object = g_peopleShared->models[this->kind];
			RotateY(this->heading + 0x8000);
			object->stage1VOffset = this->light;
			object->alphaOverride = (400.0f * DrawScale() - this->cameraDistance) * (0.01f / DrawScale());
			object->Draw(this->animation, this->frame);
		} else if (this->visibility != 1) {
			CModel * object = g_peopleShared->models[this->kind];
			RotateY(this->heading + 0x8000);
			object->stage1VOffset = this->light;
			object->alphaOverride = 1.0f;
			object->Draw(this->animation, this->frame);
		}
	}
}

// Address: 0x000C30C0
// Loops the animation in place
void CPeople::Stand() {
	this->StepFrame(this->animation, &this->frame);
}

// Address: 0x000C3100
void CPeople::PlayToEnd() {
	stepToEnd(this->animation, &this->frame);
}

// Address: 0x000C3140
// Starts the flight, which lasts longer for some variants
void CPeople::StartFleeing() {
	this->frame = 0.0f;
	this->state = 6;
	if (this->variant == 0) {
		this->duration = 18.0f;
	} else if (this->variant == 1) {
		this->duration = 27.0f;
	} else if (this->variant == 4) {
		this->duration = 34.0f;
	} else if (this->variant == 2) {
		this->duration = 18.0f;
	}
	playSound(eSFXFILE_SE_PPLE, g_peopleSounds[this->kind].soundID, &this->position);
	this->QueryCollisions();
}

// Address: 0x000C31B0
// Flies along the direction. Lands when the animation is over.
void CPeople::Flee() {
	if (!(this->flags & 1)) {
		this->state = 0;
		return;
	}
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &this->direction.x);
	this->target.x = this->direction.x * this->speed * g_step + this->target.x;
	this->target.y = this->vy * g_step + this->target.y;
	this->target.z = this->direction.z * this->speed * g_step + this->target.z;
	this->StepFrame(this->animation, &this->frame);
	float frame = this->frame;
	if (this->variant == 3) {
		if (frame >= 23.0f) {
			this->speed = 0.0f;
			this->frame = 0.0f;
			this->angles.y = this->heading;
			this->animation = g_peopleShared->sharedAnimations[11];
			this->state = 8;
		}
	} else if (this->duration <= frame) {
		this->angles.y = this->heading;
		this->speed = 0.0f;
		this->frame = 0.0f;
		if (this->record->playLandingFirst != 0) {
			this->animation = g_peopleShared->sharedAnimations[0];
			this->state = 7;
		} else {
			this->animation = g_peopleShared->sharedAnimations[2];
			this->state = 8;
		}
	}
	if (this->kind == 0x2C || this->kind == 0x2D || this->kind == 0x2E || this->kind == 0x2F) {
		if (this->frame >= 17.0f) {
			this->speed = 0.0f;
			this->angles.y = this->heading;
			this->animation = g_peopleShared->variantAnimations[38];
			this->frame = 0.0f;
			this->state = 8;
		}
	} else if (this->kind == 0x28 || this->kind == 0x29 || this->kind == 0x2A || this->kind == 0x2B) {
		if (this->frame >= 17.0f) {
			this->speed = 0.0f;
			this->angles.y = this->heading;
			this->animation = g_peopleShared->variantAnimations[36];
			this->frame = 0.0f;
			this->state = 8;
		}
	}
	this->QueryCollisions();
}

// Address: 0x000C3350
// Plays the animation once, then goes to state 8
void CPeople::PlayLanding() {
	if (!(this->flags & 1)) {
		this->state = 0;
		return;
	}
	if (stepToEnd(this->animation, &this->frame)) {
		return;
	}
	this->animation = g_peopleShared->sharedAnimations[2];
	this->frame = 0.0f;
	this->state = 8;
}

// Address: 0x000C33C0
void CPeople::StayLanded() {
	if (!(this->flags & 1)) {
		this->state = 0;
		return;
	}
	this->StepFrame(this->animation, &this->frame);
}

// Address: 0x000C3410
// Moves to the target on the ground: traces a segment and takes the first hit that isn't a wall
void CPeople::MoveOnGround() {
	D3DVECTOR from;
	D3DVECTOR to;
	if ((this->speed == 0.0f && this->vy == 0.0f) || !(this->flags & 1)) {
		return;
	}
	if (this->query.results.stageResultCnt > 0 || this->query.results.objectResultCnt > 0) {
		SegmentHits probe;
		from = this->position;
		from.y = from.y + 3.0f;
		to = this->target;
		to.y = to.y - 1.0f;
		if (g_collisionManager.TraceSegment(&this->query.results, &from, &to, &probe, 0xFFFF, -1)) {
			void * hit;
			if (!g_collisionManager.NearestContact(&probe, &hit)) {
				SegmentStageHit * tri = (SegmentStageHit *)hit;
				if (g_missionGeometry->IsWallFlags(tri->flags)) {
					this->AlignToStageHit(tri);
					SegmentStageHit * stage = probe.stage;
					for (UINT i = 0; i < probe.stageCnt; i++) {
						if (!g_missionGeometry->IsWallFlags(stage->flags)) {
							this->target.y = stage->point.y;
							goto moved;
						}
					}
				} else {
					this->target.x = tri->point.x;
					this->target.y = tri->point.y;
					this->target.z = tri->point.z;
					goto moved;
				}
			} else {
				SegmentObjectHit * object = (SegmentObjectHit *)hit;
				if (g_missionGeometry->IsWallFlags(object->tri.flags)) {
					this->AlignToObjectHit(object);
					SegmentObjectHit * objects = (&probe)->object;
					for (UINT i = 0; i < (&probe)->objectCnt; i++) {
						if (!g_missionGeometry->IsWallFlags(objects->tri.flags)) {
							this->target.y = objects->tri.point.y;
							goto moved;
						}
					}
				} else {
					this->target.x = object->tri.point.x;
					this->target.y = object->tri.point.y;
					this->target.z = object->tri.point.z;
					goto moved;
				}
			}
		}
	}
	if (this->vy > 0.0f) {
		this->vy = 0.0f;
	}
	this->vy = this->vy - 0.027777778f * g_step;
	if (this->vy < -0.2777778f) {
		this->vy = -0.2777778f;
	}
	goto done;
moved:
	{
		D3DVECTOR direction;
		direction.x = this->target.x - this->position.x;
		direction.y = 0.0f;
		direction.z = this->target.z - this->position.z;
		g_missionGeometry->TurnTowards(&this->angles.x, &direction, TickWhole(TickRest(this, 0), 0x38E));
		// this tick's rise as a speed per frame
		this->vy = (this->target.y - this->position.y) / g_step;
	}
done:
	this->angles.x = 0;
	this->position = this->target;
}

// Address: 0x000C3670
void CPeople::MoveAlongPath() {
	if (this->TurnToPathPoint()) {
		UINT index = this->pathIndex;
		if (!(index < (UINT)(this->record->count - 1))) {
			this->pathStep = -1;
		} else if (index <= 0) {
			this->pathStep = 1;
		}
		this->pathIndex = this->pathStep + index;
	}
	float forward[3];
	g_missionGeometry->DirectionFromAngles(&this->angles.x, forward);
	this->target.x = forward[0] * this->speed * g_step + this->target.x;
	this->target.y = forward[1] * this->speed * g_step + this->target.y;
	this->target.z = forward[2] * this->speed * g_step + this->target.z;
}

// Address: 0x000C36F0
// When a player comes near, picks a variant that differs from the last, its animation and its speed. In flight it
// only moves.
void CPeople::TryFlee() {
	int add = 0;
	if (this->state == 6) {
		this->MoveOnGround();
		return;
	}
	// once a frame
	if (this->state > 1 && g_frame) {
		if (this->IsPlayerComing()) {
			this->frame = 0.0f;   // the old one may be past the new animation's end
			this->state = 5;
			if (this->distance < 18.0f) {
				add = 2;
			}
			while (this->variant == this->lastVariant) {
				this->variant = StepRng(&g_peopleShared->random) % 3 + add;
			}
			this->lastVariant = this->variant;
			this->TurnToPlayerSide(g_peopleShared->angles[this->nearest].y);
			if (this->variant == 3) {
				this->speed = g_peopleShared->speeds[this->nearest] * 3.5f;
			} else if (this->variant == 4) {
				this->speed = g_peopleShared->speeds[this->nearest] * 3.2f;
			} else {
				this->speed = g_peopleShared->speeds[this->nearest] * 1.1f;
			}
			if (this->speed < 0.23148148f) {
				this->speed = 0.23148148f;
			}
			if (this->speed > 0.6944444f) {
				this->speed = 0.6944444f;
			}
		}
	}
}

// Address: 0x000C3800
void CPeople::Walk() {
	this->position = this->target;
	this->MoveAlongPath();
	this->StepFrame(this->animation, &this->frame);
}

// Address: 0x000C2480
// Finds the nearest player, updates the heading unless flying, and runs the state
void CPeople::Update() {
	this->distance = 1000.0f;
	this->nearest = 0;
	for (UINT i = 0; i < g_peopleShared->count; i++) {
		float distance = vDist(&this->position, &g_peopleShared->positions[i]);
		if (distance < this->distance) {
			this->distance = distance;
			this->nearest = i;
		}
	}
	if (this->state != 6 && this->state != 5) {
		this->heading = this->angles.y;
	}
	// States 0 and 1 set the object up and wait for it to be seen, once a frame. Clearing bit 0x10 makes the next
	// draw reset the visible flag. That's also once a frame, because a tick's draw may be skipped.
	if (g_frame || this->state > 1) {
		(this->*g_peopleStates[this->state])();
	}
	if (g_frame) {
		this->flags &= ~0x10;
	}
}

// Address: 0x000C2500
void CPeople::DrawFaded() {
	TranslateCoord(&this->position.x);
	RotateY(this->heading + 0x8000);
	g_peopleShared->models[this->kind]->alphaOverride = this->cameraDistance * 0.06666667f;
	g_peopleShared->models[this->kind]->Draw(this->animation, this->frame);
}

// Address: 0x000C2560
void CPeople::DrawShadow() {
	if (this->record->variant < 0x10 || this->record->variant > 0x15) {
		TranslateCoord(&this->position.x);
		RotateY(g_peopleShared->shadowAngle);
		if (this->kind < 0x28) {
			g_peopleShared->models[39]->Draw(0, 0);
		} else {
			g_peopleShared->models[48]->Draw(0, 0);
		}
	}
}

// Address: 0x000C25D0
void CPeople::DrawOutline() {
	TranslateCoord(&this->position.x);
	RotateY(this->heading + 0x8000);
	g_peopleShared->models[this->kind]->Animate(this->animation, this->frame);
	g_peopleShared->models[this->kind]->DrawOutline();
}

// Address: 0x000C2630
// Resets the object to the start of its path, at a random animation frame
void CPeople::Place() {
	this->position = *this->record->path;
	this->target = *this->record->path;
	this->angles = this->record->angles;
	this->speed = g_peopleSpeeds[this->record->variant].speed;
	this->vy = 0.0f;
	this->flags = 2;
	this->state = 1;
	this->pathIndex = 1;
	this->pathStep = 1;
	this->animation = g_peopleShared->variantAnimations[this->record->variant];
	this->frame = g_peopleShared->random.get() * ((float)this->animation->frames - 1.0f);
	this->light = g_lightStack.LightValue(&this->position, -1);
}

// Address: 0x000C2700
void CPeople::WaitUnseen() {
	if (!(this->flags & 1)) {
		this->flags &= ~2;
		if (this->record->count == 1) {
			this->state = 3;
			this->speed = 0.0f;
		} else {
			this->state = 2;
		}
	}
}

// Address: 0x000C2730
// Queues a collision query for the box from position to target, or clears the results if it isn't moving
void CPeople::QueryCollisions() {
	if ((this->speed == 0.0f && this->vy == 0.0f) || !(this->flags & 1)) {
		this->query.results.objectResultCnt = 0;
		this->query.results.stageResultCnt = 0;
		return;
	}
	D3DVECTOR from = this->position;
	from.y = from.y + 3.0f;
	D3DVECTOR to = this->target;
	to.y = to.y - 1.0f;
	this->query.bounds.min.x = fmin(from.x, to.x);
	this->query.bounds.min.y = fmin(from.y, to.y);
	this->query.bounds.min.z = fmin(from.z, to.z);
	this->query.bounds.max.x = fmax(from.x, to.x);
	this->query.bounds.max.y = fmax(from.y, to.y);
	this->query.bounds.max.z = fmax(from.z, to.z);
	g_collisionManager.addQuery(&this->query, -1);
}

// Address: 0x000C2840
// Puts the target in front of the stage triangle that was hit and turns to run along it
void CPeople::AlignToStageHit(SegmentStageHit * hit) {
	PaddedVector forward;
	PaddedVector slope;
	PaddedVector side;
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward.x);
	slope.x = hit->normal.x;
	slope.z = hit->normal.z;
	forward.y = 0.0f;
	slope.y = 0.0f;
	this->target.x = slope.x * 3.0f + hit->point.x;
	this->target.y = hit->point.y;
	this->target.z = slope.z * 3.0f + hit->point.z;
	vVecProd(&side, &slope, &forward);
	int angle = ATan(slope.x, slope.z);
	if (side.y > 0.0f) {
		angle -= 0x4000;
	} else {
		angle += 0x4000;
	}
	this->angles.y = angle;
}

// Address: 0x000C2900
// As AlignToStageHit, for an object's triangle
void CPeople::AlignToObjectHit(SegmentObjectHit * hit) {
	PaddedVector forward;
	PaddedVector slope;
	PaddedVector side;
	g_missionGeometry->DirectionFromAngles(&this->angles.x, &forward.x);
	slope.x = hit->tri.normal.x;
	slope.z = hit->tri.normal.z;
	forward.y = 0.0f;
	slope.y = 0.0f;
	this->target.x = slope.x * 3.0f + hit->tri.point.x;
	this->target.y = hit->tri.point.y;
	this->target.z = slope.z * 3.0f + hit->tri.point.z;
	vVecProd(&side, &slope, &forward);
	int angle = ATan(slope.x, slope.z);
	if (side.y > 0.0f) {
		angle -= 0x4000;
	} else {
		angle += 0x4000;
	}
	this->angles.y = angle;
}

// Address: 0x000C29C0
// Returns 0 not visible, 1 within 15, 2 within 300, 3 beyond. Sets flag 1 when visible.
int CPeople::GetVisibility(CModel * object) {
	int result;
	D3DVECTOR4 sphere = object->wholeMesh->sphere;
	result = 0;
	TransformVertex(&sphere.x, &sphere.x);
	float depth = FAbs(sphere.z);
	this->cameraDistance = depth;
	if (!(this->flags & 0x10)) {
		this->flags = (this->flags & ~1) | 0x10;
	}
	if (depth < 400.0f * DrawScale()) {
		if (g_pMGameGLInterface->SphereVisibility(&sphere)) {
			this->flags |= 1;
			if (this->cameraDistance <= 15.0f) {
				result = 1;
			} else {
				if (this->cameraDistance < 300.0f * DrawScale()) {
					result = 2;
				} else {
					result = 3;
				}
			}
		}
	}
	return result;
}

// Address: 0x000C2AA0
BOOL CPeople::IsPlayerComing() {
	float strength = g_peopleShared->speeds[this->nearest];
	if (strength == 0.0f) {
		return FALSE;
	}
	if (!(this->distance > 12.0f)) {
		return TRUE;
	}
	PaddedVector toObject;
	vDiff(&toObject, &this->position, &g_peopleShared->positions[this->nearest]);
	float length = vNormalizedEx(&toObject, &toObject);
	if (length > strength * 30.0) {
		return FALSE;
	}
	if (vDot(&toObject, (D3DVECTOR *)g_peopleShared->directions[this->nearest]) < 0.866f) {
		return FALSE;
	}
	vVecProd(&toObject, &toObject, (D3DVECTOR *)g_peopleShared->directions[this->nearest]);
	this->nearestSide = toObject.y;
	return TRUE;
}

// Address: 0x000C2B70
// Turns to the side of the nearest player and picks the animation by kind and variant
void CPeople::TurnToPlayerSide(int angle) {
	int turned = angle + 0x8000;
	if (this->nearestSide > 0.0f) {
		this->angles.y = turned + 0x4000;
		if (this->kind == 0x2C || this->kind == 0x2D || this->kind == 0x2E || this->kind == 0x2F) {
			this->animation = g_peopleShared->sharedAnimations[17];
		} else if (this->kind == 0x28 || this->kind == 0x29 || this->kind == 0x2A || this->kind == 0x2B) {
			this->animation = g_peopleShared->sharedAnimations[15];
		} else if (this->variant == 0) {
			this->animation = g_peopleShared->sharedAnimations[5];
		} else if (this->variant == 1) {
			this->animation = g_peopleShared->sharedAnimations[7];
		} else if (this->variant == 4) {
			this->animation = g_peopleShared->sharedAnimations[9];
		} else if (this->variant == 3) {
			int side = g_peopleShared->angles[this->nearest].y;
			turned = side + 0x8000;
			this->angles.y = side - 0x1555;
			this->animation = g_peopleShared->sharedAnimations[10];
		} else if (this->variant == 2) {
			this->animation = g_peopleShared->sharedAnimations[13];
		}
	} else {
		this->angles.y = turned - 0x4000;
		if (this->kind == 0x2C || this->kind == 0x2D || this->kind == 0x2E || this->kind == 0x2F) {
			this->animation = g_peopleShared->sharedAnimations[16];
		} else if (this->kind == 0x28 || this->kind == 0x29 || this->kind == 0x2A || this->kind == 0x2B) {
			this->animation = g_peopleShared->sharedAnimations[14];
		} else if (this->variant == 0) {
			this->animation = g_peopleShared->sharedAnimations[4];
		} else if (this->variant == 1) {
			this->animation = g_peopleShared->sharedAnimations[6];
		} else if (this->variant == 4) {
			this->animation = g_peopleShared->sharedAnimations[8];
		} else if (this->variant == 3) {
			int side = g_peopleShared->angles[this->nearest].y;
			turned = side + 0x8000;
			this->angles.y = side + 0x1555;
			this->animation = g_peopleShared->sharedAnimations[10];
		} else if (this->variant == 2) {
			this->animation = g_peopleShared->sharedAnimations[12];
		}
	}
	this->heading = turned;
}

// Address: 0x000C2DE0
// Turns toward the next path point and away from a player in the way. TRUE when within g_pathTolerance of it.
BOOL CPeople::TurnToPathPoint() {
	PaddedVector toPoint;
	D3DVECTOR cross;
	D3DVECTOR toPlayer;
	float limit = g_pathTolerance;
	vDiff(&toPoint, &this->record->path[this->pathIndex], &this->position);
	g_missionGeometry->TurnTowards(&this->angles.x, &toPoint, TickWhole(TickRest(this, 0), 0x38E));
	toPoint.y = 0.0f;
	if (this->distance < 12.0f) {
		toPlayer.x = g_peopleShared->positions[this->nearest].x - this->position.x;
		toPlayer.y = 0.0f;
		toPlayer.z = g_peopleShared->positions[this->nearest].z - this->position.z;
		if (vDot(&toPlayer, &toPoint) > 0.0f) {
			vVecProd(&cross, &toPoint, &toPlayer);
			int turn = TickWhole(TickRest(this, 1), 0x500);
			if (cross.y < 0.0f) {
				this->angles.y += turn;
			} else {
				this->angles.y -= turn;
			}
		}
	}
	if (toPoint.x * toPoint.x + toPoint.z * toPoint.z > limit * limit) {
		return FALSE;
	}
	return TRUE;
}

// Address: 0x000C2EF0
void CPeople::StepFrame(Motion * animation, float * frame) {
	float next = *frame + 0.5f * g_step;
	*frame = next;
	if (next >= (float)animation->frames) {
		*frame = 0.0f;
	}
}

// Steps the frame up to the animation's last. FALSE once there.
static inline BOOL stepToEnd(Motion * animation, float * frame) {
	if (*frame < (float)animation->frames - 1.0f) {
		*frame += 0.5f * g_step;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00215E50
PeopleState g_peopleStates[9] = {
	&CPeople::Place,
	&CPeople::WaitUnseen,
	&CPeople::Walk,
	&CPeople::Stand,
	&CPeople::PlayToEnd,
	&CPeople::StartFleeing,
	&CPeople::Flee,
	&CPeople::PlayLanding,
	&CPeople::StayLanded
};

// Address: 0x00215E74
float g_unusedPeopleSpeeds[2] = {
	0.0f, 1.3888888f
};

// Address: 0x00215E7C
float g_pathTolerance = 10.0f;

// Address: 0x00215E80
float g_unusedPeopleDistances[4] = {
	170.0f, 300.0f, 20.0f, 1.0f
};

// Address: 0x00215E90
PeopleSound g_peopleSounds[47] = {
	{ 0, 0, 0 },
	{ 0, 1, 0 },
	{ 0, 2, 0 },
	{ 0, 3, 0 },
	{ 0, 4, 0 },
	{ 0, 5, 0 },
	{ 0, 6, 0 },
	{ 0, 0, 0 },
	{ 0, 1, 0 },
	{ 0, 2, 0 },
	{ 0, 3, 0 },
	{ 0, 4, 0 },
	{ 0, 7, 0 },
	{ 0, 8, 0 },
	{ 0, 9, 0 },
	{ 0, 0xa, 0 },
	{ 0, 0xb, 0 },
	{ 0, 0xc, 0 },
	{ 0, 0xd, 0 },
	{ 0, 0xe, 0 },
	{ 0, 0xf, 0 },
	{ 0, 7, 0 },
	{ 0, 8, 0 },
	{ 0, 9, 0 },
	{ 0, 0xa, 0 },
	{ 0, 0xb, 0 },
	{ 0, 0xc, 0 },
	{ 0, 0xd, 0 },
	{ 0, 0xe, 0 },
	{ 0, 0xf, 0 },
	{ 0, 7, 0 },
	{ 0, 8, 0 },
	{ 0, 9, 0 },
	{ 0, 0x1f, 0 },
	{ 0, 0x1e, 0 },
	{ 0, 5, 0 },
	{ 0, 0xa, 0 },
	{ 0, 6, 0 },
	{ 0, 0xb, 0 },
	{ 0, -1, 0 },
	{ 0, -1, 0 },
	{ 0, -1, 0 },
	{ 0, -1, 0 },
	{ 0, -1, 0 },
	{ 0, -1, 0 },
	{ 0, -1, 0 },
	{ 0, -1, 0 }
};

// Address: 0x00216008
PeopleSpeed g_peopleSpeeds[40] = {
	{ 0.1388889f, 0 },
	{ 0.1388889f, 0 },
	{ 0.09259259f, 0 },
	{ 0.1388889f, 0 },
	{ 0.23148148f, 0 },
	{ 0.18518518f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.46296296f, 0 },
	{ 0.46296296f, 0 },
	{ 0.46296296f, 0 },
	{ 0.46296296f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.7407407f, 0 },
	{ 0.7407407f, 0 },
	{ 0.7407407f, 0 },
	{ 0.7407407f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 },
	{ 0.0f, 0 }
};
