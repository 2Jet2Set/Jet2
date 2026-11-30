/* JSRF Decompilation: JSRF/CMissionGeometry.cpp
Object 0x000C12F0-0x000C200F: the class CMissionGeometry (vtable 0x001CDC58).
Evidence for the edges: 0x000C12F0 only stores the vtable and is called by the
initializer at 0x000C04D0 (as the constructor of the global behind 0x00257CE8);
the vtable has one slot, the scalar deleting destructor 0x000C1F00. The
functions between them are called with ecx loaded from 0x00257CE8 at their
callers (thiscall on the instance, which most of them ignore), and the last one,
0x000C1F20, ends at 0x000C2004. The next function, 0x000C2010, stores the vtable
of the effect class CScatterEffectFx_MAYBE (CScatterEffect_MAYBE). The previous function,
0x000C1270, belongs to the class of the sound list (unit_000C0EB0).
*/

#include "CMissionGeometry.hpp"
#include "CScatterEffect_MAYBE.hpp"
#include "../MUSASHI/MMath.hpp"

// Address: 0x000C12F0
// Status: matching
CMissionGeometry::CMissionGeometry() {
}

inline CMissionGeometry::~CMissionGeometry() {
}

// Address: 0x000C1300
// Status: matching
// Turns the direction (0, 0, 1) by the angles (x is negated) into out.
void CMissionGeometry::DirectionFromAngles(int * angles, float * out) {
	PushIdentityMatrix();
	RotateY(angles[1]);
	RotateX(-angles[0]);
	RotateZ(angles[2]);
	TransformNormal(out, g_unitZ);
	PopMatrix();
}

// Address: 0x000C1340
// Status: matching
// Single exit through `result`, set before the fade store and with an `else` for 0: with
// returns in each branch the object is loaded into eax and the result set after the store
// (found by permute.py; a result variable without the else gave the same bytes as returns).
// Tells whether a sphere is in view and how visible the object is: 1 up to
// near, 2 up to fadeStart (full fade), 3 up to farLimit with the fade factor falling
// from 1 to 0; 0 beyond far or outside the view. The fade is stored in the object.
int CMissionGeometry::GetVisibility(FadeObject * object, D3DVECTOR4 * position, float nearLimit, float fadeStart, float farLimit) {
	int result;
	float depth = position->z;
	if (!(depth > farLimit) && g_pMGameGLInterface->SphereVisibility(position)) {
		if (depth <= nearLimit) {
			result = 1;
			object->fade = 1.0f;
		} else if (depth < fadeStart) {
			result = 2;
			object->fade = 1.0f;
		} else {
			result = 3;
			object->fade = (farLimit - depth) / (farLimit - fadeStart);
		}
	} else {
		result = 0;
	}
	return result;
}

// Address: 0x000C13E0
// Status: matching
// The angle whose sine is the cosine of the angle between two vectors; 0 when one is null.
int CMissionGeometry::AngleBetween(D3DVECTOR * a, D3DVECTOR * b) {
	float dot = vDot(a, b);
	float lengthA = vNorm(a);
	float product = vNorm(b) * lengthA;
	if (product == 0.0f) {
		return 0;
	}
	return ASin(dot / product);
}

// Address: 0x000C1440
// Status: matching
// The signed difference of two 16-bit angles.
int CMissionGeometry::AngleDifference(int from, int to) {
	return (short)(to - from);
}

// Address: 0x000C1450
// Status: matching
// Moves an angle towards the target by at most step.
int CMissionGeometry::MoveAngleTowards(int angle, int target, int step) {
	int difference = (short)(target - angle);
	if (difference > step) {
		return angle + step;
	}
	if (difference < -step) {
		return angle - step;
	}
	return target;
}

// Address: 0x000C1490
// Status: matching
// Reflects the two velocities of a contact (scaled by a and b) in its normal.
void CMissionGeometry::ReflectContact(D3DVECTOR * out, ColliderResult * contact, float a, float b) {
	D3DVECTOR u;
	D3DVECTOR v;
	D3DVECTOR w;
	vProd(&u, &contact->selfOffset, a);
	vProd(&v, &contact->otherOffset, b);
	D3DVECTOR * normal = &contact->normal;
	float dotU = vDot(&u, normal);
	float dotV = vDot(&v, normal);
	vProd(&w, normal, dotV + dotU);
	vProd(&v, &v, dotU + dotU);
	vSub(&u, &v);
	vSum(out, &u, &w);
}

// Address: 0x000C1530
// Status: matching
// Turns the heading in angles[1] by a quarter turn (a half turn more when
// halfTurn is nonzero) to the side the direction lies on, relative to the
// direction that the angles give. When either direction has no length the
// heading is only turned by the offset, and the second angle is computed for nothing.
// Original defect: heading is not set when the forward direction has no length (C4701);
// it is not read then. VC7 homes it in the dead slot of halfTurn and loads it from there on that path.
void CMissionGeometry::TurnToSide(float * direction, int * angles, int halfTurn) {
	BOOL straight = FALSE;
	int offset = halfTurn != 0 ? 0x4000 : -0x4000;
	float forward[3];
	PushIdentityMatrix();
	RotateY(angles[1]);
	RotateX(-angles[0]);
	RotateZ(angles[2]);
	TransformNormal(forward, g_unitZ);
	PopMatrix();
	int heading;
	if (forward[2] == 0.0f && forward[0] == 0.0f) {
		straight = TRUE;
	} else {
		heading = ATan(forward[0], forward[2]);
	}
	int target;
	if (direction[2] == 0.0f && direction[0] == 0.0f) {
		straight = TRUE;
	} else {
		target = ATan(direction[0], direction[2]);
	}
	if (straight) {
		angles[1] += offset;
		return;
	}
	if ((short)(heading - target) < 0) {
		angles[1] = target - offset;
	} else {
		angles[1] = target + offset;
	}
}

// Address: 0x000C1630
// Status: matching
// Not while the player boosts; otherwise when the movement state of the frame before was
// undefined, skate or air (prevMovement of the player state).
BOOL CMissionGeometry::IsPlayerReachable() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	if (player != NULL && player->boostTimer > 0) {
		return FALSE;
	}
	return 2 >= g_missionPlayer->prevMovement;
}

// Address: 0x000C1670
// Status: matching
BOOL CMissionGeometry::IsWallFlags_MAYBE(UINT flags) {
	if ((flags & 0x24) == 0 && (flags & 0x800) == 0) {
		return FALSE;
	}
	return TRUE;
}

// Address: 0x000C1690
// Status: matching
void CMissionGeometry::UpdatePointSprite(int point) {
	if (point != -1) {
		eACTID drawing = g_lpActMan->m_CurrentDrawActID;
		RegisteredPoint * p = g_pointRegistry.FindPoint(point);
		UINT i = 0;
		if (p->hitCount > 0) {
			DWORD * cursor = &p->hitValues[0];
			do {
				if (drawing == *cursor) {
					UpdatePlayerWindowSprite(drawing, point, 0);
					UpdatePlayerWindowSprite(drawing, point, 1);
					return;
				}
				i++;
				cursor++;
			} while (i < p->hitCount);
		}
		i = 0;
		if (p->pickCount > 0) {
			DWORD * cursor = &p->pickValues[0];
			do {
				if (drawing == *cursor) {
					UpdatePlayerWindowSprite(drawing, point, 2);
					UpdatePlayerWindowSprite(drawing, point, 0);
					return;
				}
				i++;
				cursor++;
			} while (i < p->pickCount);
		}
		UpdatePlayerWindowSprite(drawing, point, 3);
	}
}

// Address: 0x000C1730
// Status: matching
void CMissionGeometry::ReleasePoint(int * point) {
	if (*point != -1) {
		UpdatePlayerWindowSprite(g_lpActMan->m_CurrentDrawActID, *point, 3);
		g_pointRegistry.RemovePoint(*point);
		*point = -1;
	}
}

// Address: 0x000C1770
// Status: matching
void CMissionGeometry::DrawTagProgress(UINT tag) {
	if (g_missionPlayer != NULL && tag != -1) {
		CSysTagManagerChild * child = g_lpTagManager.FindTag(tag);
		if (child != NULL && child->stamina > 0.0f) {
			float position[3];
			float matrix[16];
			PushMatrix();
			SetTranslateTransformedCoord(&child->data->position.x);
			TransformVertex(position, NULL);
			IdentityMatrix();
			StoreMatrix(matrix);
			SetTranslateTransformedCoord(position);
			((Progress *)g_missionPlayer->tagModel)->Draw(g_missionPlayer->tagMotion, g_missionPlayer->tagFrame);
			PopMatrix();
		}
	}
}

// Address: 0x000C1810
// Status: matching
// The sound group of a mission object kind.
int CMissionGeometry::GetSoundGroup(int index) {
	return g_soundGroupOfKind[index];
}

// Address: 0x000C1820
// Status: matching
// Walks distance along a polyline from the position a walker holds (backwards
// when it is set to) and gives the direction of the segment it ends on. A
// walk that leaves either end carries on in the direction of the first or
// last segment; the result tells that it did.
// The points are indexed (VC7 makes the two walking pointers and keeps step * 0x18 for them),
// each arm works out the fraction itself, and the distance from the start of the segment is a
// local of its own, which VC7 homes in the slot of the parameter.
BOOL CMissionGeometry::WalkPath(PathWalker * walker, float distance, D3DVECTOR * direction) {
	GrindPathNode * points = walker->path->points;
	int count = walker->path->count;
	float fraction = walker->fraction;
	int index = walker->segment;
	BOOL extended = FALSE;
	D3DVECTOR position = walker->position;
	D3DVECTOR dir;
	float length = vDist(&points[index - 1].pos, &points[index].pos);
	int step;
	float travelled;
	if (walker->backwards != 0) {
		step = -1;
		travelled = (1.0f - fraction) * length;
	} else {
		step = 1;
		travelled = length * fraction;
	}
	float along = travelled + distance;
	do {
		if (along > length) {
			index += step;
			if (index <= 0) {
				position = points[0].pos;
				vDiff(&dir, &points[1].pos, &points[0].pos);
				vNormalized(&dir, &dir);
				vAddProd(&position, &dir, along - length);
				extended = TRUE;
				break;
			}
			if (index < count) {
				along -= length;
				length = vDist(&points[index - 1].pos, &points[index].pos);
			} else {
				GrindPathNode * last = points + count - 1;
				position = last->pos;
				vDiff(&dir, &last->pos, &points[count - 2].pos);
				vNormalized(&dir, &dir);
				vAddProd(&position, &dir, along - length);
				extended = TRUE;
				break;
			}
			fraction = along / length;
		} else if (along < 0.0f) {
			index -= step;
			if (index <= 0) {
				position = points[0].pos;
				vDiff(&dir, &points[1].pos, &points[0].pos);
				vNormalized(&dir, &dir);
				vAddProd(&position, &dir, -along);
				extended = TRUE;
				break;
			}
			if (index < count) {
				length = vDist(&points[index - 1].pos, &points[index].pos);
				along += length;
			} else {
				GrindPathNode * last = points + count - 1;
				position = last->pos;
				vDiff(&dir, &last->pos, &points[count - 2].pos);
				vNormalized(&dir, &dir);
				vAddProd(&position, &dir, along);
				extended = TRUE;
				break;
			}
			fraction = along / length;
		} else {
			fraction = along / length;
		}
		vDiff(&dir, &points[index].pos, &points[index - 1].pos);
		if (walker->backwards != 0) {
			fraction = 1.0f - fraction;
		}
		position = points[index - 1].pos;
		vAddProd(&position, &dir, fraction);
		vNormalized(&dir, &dir);
	} while (along > length);
	walker->position = position;
	walker->segment = index;
	walker->fraction = fraction;
	*direction = dir;
	return extended;
}

// Address: 0x000C1B30
// Status: matching
// Picks the nearest contact of the two lists that has a flag of the mask and
// sums the normals of the others (weighted by how far they turn from it).
// The contacts are indexed (VC7 makes the walking pointers and the counts of the two searches itself),
// the vector is cleared with memset, and the offset of the contact found goes through a copy of its own.
BOOL CMissionGeometry::NearestContactOffset(D3DVECTOR * out, SegmentHits * contacts, void * * hit, UINT mask) {
	float nearest = 1000.0f;
	void * found = NULL;
	int kind = 0;
	int objectHit = 0;
	for (UINT i = 0; i < contacts->stageCnt; i++) {
		if ((contacts->stage[i].flags & mask) != 0 && contacts->stage[i].distance < nearest) {
			nearest = contacts->stage[i].distance;
			found = &contacts->stage[i];
			kind = 1;
		}
	}
	for (UINT i = 0; i < contacts->objectCnt; i++) {
		if ((contacts->object[i].tri.flags & mask) != 0 && contacts->object[i].tri.distance < nearest) {
			nearest = contacts->object[i].tri.distance;
			found = &contacts->object[i];
			kind = 2;
			objectHit = 1;
		}
	}
	if (kind == 0) {
		memset(out, 0, sizeof(*out));
		*hit = NULL;
		return objectHit;
	}
	*hit = found;
	D3DVECTOR offset;
	if (kind == 1) {
		offset = ((SegmentStageHit *)found)->offset;
	} else {
		offset = ((SegmentObjectHit *)found)->tri.offset;
	}
	D3DVECTOR average;
	average = offset;
	*out = offset;
	vNormalized(&average, &average);
	for (UINT i = 0; i < contacts->stageCnt; i++) {
		if ((mask & contacts->stage[i].flags) != 0 && found != &contacts->stage[i]) {
			D3DVECTOR other;
			vNormalized(&other, &contacts->stage[i].offset);
			float dot = vDot(&other, &average);
			float weight;
			if (dot > 0.0f) {
				weight = 1.0f - dot;
			} else {
				weight = 1.0f;
			}
			vAddProd(out, &contacts->stage[i].offset, weight);
		}
	}
	for (UINT i = 0; i < contacts->objectCnt; i++) {
		if ((contacts->object[i].tri.flags & mask) != 0 && found != &contacts->object[i]) {
			D3DVECTOR other;
			vNormalized(&other, &contacts->object[i].tri.offset);
			float dot = vDot(&other, &average);
			float weight;
			if (dot > 0.0f) {
				weight = 1.0f - dot;
			} else {
				weight = 1.0f;
			}
			vAddProd(out, &contacts->object[i].tri.offset, weight);
		}
	}
	return objectHit;
}

// Address: 0x000C1D40
// Status: matching
BOOL CMissionGeometry::UpdateTag(UINT * tag, float * frontState, float * outFraction) {
	if (*tag != -1) {
		CSysTagManagerChild * child = g_lpTagManager.FindTag(*tag);
		if (child != NULL) {
			float fraction = 1.0f - child->stamina / child->maxStamina;
			*outFraction = fraction;
			if (fraction > 0.0f) {
				*frontState = (float)(child->frontTagState & 7) * 0.25f;
			}
			if (child->stamina > 0.0f) {
				return FALSE;
			}
			g_lpTagManager.RemoveTag(*tag);
			*tag = -1;
		}
	}
	return TRUE;
}

// Address: 0x000C1DF0
// Status: matching
void CMissionGeometry::NudgeDirection(D3DVECTOR * a, D3DVECTOR * b) {
	D3DVECTOR copy;
	copy.x = a->x;
	copy.y = a->y;
	copy.z = a->z;
	if (vDot(&copy, b) < 0.0f) {
		vInverse(&copy, &copy);
	}
	vSubScaleAdd(b, &copy, b, 0.25f);
	vNormalized(b, b);
}

// Address: 0x000C1E60
// Status: matching
void CMissionGeometry::ShowTextOverlay() {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(player->cameraActID);
	if (camera != NULL) {
		SetWindowMissionFigures(camera->textOverlayID_MAYBE, 1);
	}
}

// Address: 0x000C1EA0
// Status: matching
void CMissionGeometry::RefreshTagPosition(UINT tag) {
	CSysTagManagerChild * child = g_lpTagManager.FindTag(tag);
	if (child != NULL) {
		g_lpTagManager.RefreshTag(tag);
		float position[3];
		TransformVertex(position, &child->data->position.x);
		position[1] -= 5.0f;
		g_lpTagManager.SetTagPosition(tag, (D3DVECTOR *)position);
	}
}

// Address: 0x000C1F00
// Status: matching
// CMissionGeometry::`scalar_deleting_destructor', generated with the vtable.

inline int turnBy(int current, int target, int step);

// Address: 0x000C1F20
// Status: matching
// Turns the angles towards the direction, each by at most step.
void CMissionGeometry::TurnTowards(int * angles, D3DVECTOR * direction, int step) {
	if (FAbs(direction->x) < 0.001f && FAbs(direction->z) < 0.001f) {
		return;
	}
	PushIdentityMatrix();
	int yaw = ATan(direction->x, direction->z);
	RotateY(-yaw);
	float local[3];
	TransformNormal(local, &direction->x);
	int pitch = ATan(local[1], FAbs(local[2]));
	pitch = turnBy(angles[0], pitch, step);
	int current = angles[1];
	angles[0] = pitch;
	angles[1] = turnBy(current, yaw, step);
	angles[2] = 0;
	PopMatrix();
}

// An angle moved towards another by at most step.
inline int turnBy(int current, int target, int step) {
	int difference = (short)(target - current);
	if (difference > step) {
		return current + step;
	} else if (difference < -step) {
		return current - step;
	}
	return target;
}

extern float g_unitZ[5];

// Address: 0x00215DF0
int g_soundGroupOfKind[24] = { 0x23, 0x25, 0x28, 0x27, 0x23, 0x27, 0x29, 0x2a, 0x2b, 0x28, 0x2e, 0x2f, 0x2c, 0x30, -1, 0x2d, 0x24, 0x22, 0x22, 0x31, -1, -1, -1, -1 };
