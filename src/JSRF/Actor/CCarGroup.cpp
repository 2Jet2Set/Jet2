/* CCarGroup: moves the cars (CTrackCar) along their tracks */

#include "CCarGroup.hpp"
#include "../Files/Files.hpp"
#include "../Files/MotionFile.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../Core/TickRate.hpp"

// Gets the last frame's heading for the body's roll. The roll is updated once a frame because a tick's change is too
// small for whole angle units. Returns FALSE on ticks between frames.
static BOOL RollHeading(CTrackCar * child, int * heading) {
	if (g_step == 1.0f) {
		return TRUE;
	}
	if (!g_frame) {
		return FALSE;
	}
	float * last = TickRest(child, 8);
	if (!(child->drive.flags & 0x4000000)) {
		*heading = (int)*last;
	}
	*last = (float)child->angles[1];
	return TRUE;
}

// Address: 0x000B3E10
// Binary search between points first and last for the one whose distance range holds `distance`. Returns -1 if none.
int CCarGroup::FindTrackSegment(CarTrackPoint * table, float distance, UINT first, UINT last) {
	int result = -1;
	if ((float)table[first].distance <= distance && distance <= (float)table[last].distance) {
		if ((float)table[first].distance <= distance && distance < (float)table[first + 1].distance) {
			result = first;
		} else if (distance >= (float)table[last].distance) {
			result = last;
		} else {
			int mid = rint((float)first + (float)(last - first) * 0.5f);
			result = this->FindTrackSegment(table, distance, first + 1, mid);
			if (result == -1) {
				result = this->FindTrackSegment(table, distance, mid, last);
			}
		}
	}
	return result;
}

// Address: 0x000B3F40
int CCarGroup::IsBlockedByCar(CTrackCar * child) {
	UINT found;
	for (UINT i = 0; i < 10; i++) {
		if (this->cars[i] != 0) {
			CActBase * car = g_lpActMan->GetAction(this->cars[i]);
			if (car != NULL && car->m_ActID == child->m_ActID) {
				found = i;
				break;
			}
		}
	}
	for (UINT i = 0; i < 10; i++) {
		if (this->cars[i] != 0) {
			CActBase * car = g_lpActMan->GetAction(this->cars[i]);
			if (car != NULL && car->m_ActID != child->m_ActID) {
				float gap = ((CTrackCar *)car)->drive.distance - child->drive.distance;
				if (gap > 0.0f && gap <= child->drive.lookAhead * 3.5) {
					return 1;
				}
				if (gap == 0.0f && found > i) {
					return 1;
				}
			}
		}
	}
	return 0;
}

// Address: 0x000B4000
void CCarGroup::MakeTrackCurves() {
	for (int i = 0; i < 2; i++) {
		if (this->tracks[i] != NULL) {
			D3DVECTOR4 * copy = (D3DVECTOR4 *)AllocAligned16(this->tracks[i]->entryCount << 4);
			CarTrackPoint * source = this->points[i];
			this->pointCopies[i] = copy;
			for (UINT j = 0; j < this->tracks[i]->entryCount; j++) {
				copy[j].x = source[j].position.x;
				copy[j].y = source[j].position.y;
				copy[j].z = source[j].position.z;
			}
			MakeLinearCurve(copy, 0x10, this->tracks[i]->entryCount, &this->curves[i]);
		}
	}
}

// Address: 0x000B4090
void CCarGroup::DeleteCarByActID(eACTID ActID) {
	for (int i = 0; i < 10; i++) {
		if (this->cars[i] == ActID) {
			CActBase * car = g_lpActMan->GetAction(ActID);
			if (car != NULL) {
				car->SetDelete(car);
				car->SetDeleteChild(car->m_lpChild);
				this->cars[i] = (eACTID)0;
				this->carCount--;
			}
			return;
		}
	}
}

// Address: 0x000B40F0
void CCarGroup::DeleteAllCars() {
	for (int i = 0; i < 10; i++) {
		this->DeleteCar(i);
	}
}

// Address: 0x000B4150
int CCarGroup::AddCar(UINT flags, UINT id, float startDistance, float speed) {
	if (this->carCount > 10) {
		return 0;
	}
	int slot = this->FindFreeCar();
	if (slot == -1) {
		return 0;
	}
	UINT index = id & 0x3FF;
	CarSpec * table = (CarSpec *)FileGet(eFILETYPE_CAROBJ, this->fileIndex, 7, 1);
	CarSpec carSpec = table[index];
	carSpec.flags |= flags;
	carSpec.speed = speed;
	int actId = g_lpActMan->GetFreeActionID(eACTID_CARGROUP_MIN, eACTID_CARGROUP_MAX);
	new CTrackCar(this, (eACTID)actId, (eACTFLAG)0x200100, &carSpec, startDistance);
	this->cars[slot] = (eACTID)actId;
	this->carCount++;
	return actId;
}

// Address: 0x000B4290
void CCarGroup::SpawnGroupCars(int replaceCars) {
	if (replaceCars != 0) {
		this->DeleteAllCars();
	}
	for (int n = 0; n < 10; n++) {
		if (this->group.carIds[n] != -1) {
			int slot = this->FindFreeCar();
			if (slot != -1) {
				int actId = g_lpActMan->GetFreeActionID(eACTID_CARGROUP_MIN, eACTID_CARGROUP_MAX);
				this->AddCar(0, this->group.carIds[n], this->group.carStartDistances[n], 1.0f);
				this->cars[slot] = (eACTID)actId;
				this->carCount++;
			}
		}
	}
}

// Address: 0x000B4330
CCarGroup::CCarGroup(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, CarGroupSpec * spec, int makeCars)
	: CActBase(lpParent, ActID, Flags) {
	if (spec != NULL) {
		this->carCount = 0;
		this->flags = 0;
		for (int i = 0; i < 2; i++) {
			this->tracks[i] = NULL;
			this->pointCopies[i] = NULL;
			this->curves[i] = NULL;
			this->extraCurves[i] = NULL;
			this->extraBuffers[i] = NULL;
		}
		for (int i = 0; i < 10; i++) {
			this->cars[i] = (eACTID)0;
		}
		this->spec = *spec;
		UINT id = this->spec.id;
		UINT file = id >> 10;
		if (file < 5) {
			this->fileIndex = file + 1;
		} else {
			this->fileIndex = 0;
		}
		UINT entry = id - (file << 10);
		CarGroupRecord * table = (CarGroupRecord *)FileGet(eFILETYPE_CAROBJ, this->fileIndex, 7, 0);
		this->group = table[entry];
		for (int i = 0; i < 2; i++) {
			if (this->group.trackKeys[i] != -1) {
				this->tracks[i] = (CarTrack *)FileGet(eFILETYPE_CAROBJ, this->fileIndex, 0, this->group.trackKeys[i]);
				this->points[i] = (CarTrackPoint *)(this->tracks[i] + 1);
			}
		}
		if (this->tracks[0] == NULL) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			this->flags |= 0x80000000;
		} else {
			this->MakeTrackCurves();
			if (makeCars == 1) {
				this->SpawnGroupCars(1);
			}
		}
	}
}

// Address: 0x000B46D0
void CCarGroup::PointOnTrackAt(int lane, float distance, D3DVECTOR * out) {
	this->PointOnTrack(lane, distance, out);
}

static inline float readFloat(float & x) { return *(volatile float *)&x; }

// Address: 0x000B46E0
// Puts the car midway between the track points at its distance and one step ahead, then sets its heading and turn
// angles. The step changes by up to 0.2 a frame to keep the points a car length apart.
void CCarGroup::MoveAlongTrack(CTrackCar * child) {
	D3DVECTOR a;
	D3DVECTOR b;
	D3DVECTOR d;
	this->PointOnTrack(child->drive.lane, child->drive.distance, &a);
	if (child->drive.lookAhead == 0.0f) {
		child->drive.lookAhead = 1.0f;
	}
	this->PointOnTrack(child->drive.lane, readFloat(child->drive.distance) + child->drive.lookAhead, &b);
	d.x = b.x - a.x;
	d.y = b.y - a.y;
	d.z = b.z - a.z;
	float length = vNorm(&d);
	if (length < child->drive.length) {
		child->drive.lookAhead = child->drive.lookAhead + 0.2f * g_step;
		this->PointOnTrack(child->drive.lane, child->drive.lookAhead + child->drive.distance, &b);
		d.x = b.x - a.x;
		d.y = b.y - a.y;
		d.z = b.z - a.z;
		vNorm(&d);
	} else if (FAbs(length - child->drive.length) >= 1.0f && length > child->drive.length) {
		child->drive.lookAhead = child->drive.lookAhead - 0.2f * g_step;
		if (child->drive.lookAhead < 0.0f) {
			child->drive.lookAhead = 0.0f;
		}
		this->PointOnTrack(child->drive.lane, child->drive.lookAhead + readFloat(child->drive.distance), &b);
		d.x = b.x - a.x;
		d.y = b.y - a.y;
		d.z = b.z - a.z;
		vNorm(&d);
	}
	int heading = child->angles[1];
	child->position.x = (a.x + b.x) * 0.5f;
	child->position.y = (a.y + b.y) * 0.5f;
	child->position.z = (a.z + b.z) * 0.5f;
	child->angles[1] = ATan((d.x * -1.0f), (d.z * -1.0f));
	if (b.y != a.y) {
		child->angles[0] = ATan(b.y - a.y, child->drive.length);
	}
	if (child->drive.flags & 0x4000000) {
		heading = child->angles[1];
	}
	if (RollHeading(child, &heading)) {
		if (heading == child->angles[1]) {
			if (child->partAngles[1][2] > 0) {
				child->partAngles[1][2] -= (int)(child->spec.speed * 182.04445f);
				if (child->partAngles[1][2] <= 0) {
					child->partAngles[1][2] = 0;
				}
			} else if (child->partAngles[1][2] < 0) {
				child->partAngles[1][2] -= (int)(child->spec.speed * -182.04445f);
				if (child->partAngles[1][2] >= 0) {
					child->partAngles[1][2] = 0;
				}
			}
		} else {
			float degrees = (float)(heading - child->angles[1]) * 0.0054931640625f;
			degrees = degrees * 0.008333334f;
			child->partAngles[1][2] += (int)(degrees * (child->spec.speed * 0.75f) * 182.04445f);
		}
	}
	this->PointOnTrack(child->drive.lane, child->drive.lookAhead * 3.0f + child->drive.distance, &b);
	d.x = b.x - child->position.x;
	d.y = b.y - child->position.y;
	d.z = b.z - child->position.z;
	child->partAngles[0][1] = ATan(d.x * -1.0f, d.z * -1.0f) - child->angles[1];
	child->position.x = this->spec.position.x + child->position.x;
	child->position.y = this->spec.position.y + child->position.y;
	child->position.z = this->spec.position.z + child->position.z;
}

// out = from * (1 - t) + to * t
inline void BlendVector(D3DVECTOR * out, D3DVECTOR * from, D3DVECTOR * to, float t) {
	out->x = (to->x * t) + (1.0f - t) * from->x;
	out->y = (to->y * t) + (1.0f - t) * from->y;
	out->z = (to->z * t) + (1.0f - t) * from->z;
}

// Address: 0x000B4A70
// MoveAlongTrack on two lanes, blended by rearBlend here and frontBlend one step ahead
void CCarGroup::MoveAlongBlendedTrack(CTrackCar * child) {
	float fade = child->drive.rearBlend;
	int lane = child->drive.lane;
	int other = (lane == 0);
	D3DVECTOR p[2];
	D3DVECTOR a;
	D3DVECTOR b;
	D3DVECTOR d;
	if (fade >= 1.0f) {
		fade = 1.0f;
	}
	this->PointOnTrack(lane, child->drive.distance, &p[0]);
	this->PointOnTrack(other, child->drive.distance, &p[1]);
	BlendVector(&a, &p[0], &p[1], fade);
	fade = child->drive.frontBlend;
	if (fade >= 1.0f) {
		fade = 1.0f;
	}
	this->PointOnTrack(lane, child->drive.lookAhead + child->drive.distance, &p[0]);
	this->PointOnTrack(other, child->drive.lookAhead + child->drive.distance, &p[1]);
	BlendVector(&b, &p[0], &p[1], fade);
	d.x = b.x - a.x;
	d.y = b.y - a.y;
	d.z = b.z - a.z;
	float length = vNorm(&d);
	if (length < child->drive.length) {
		child->drive.lookAhead = child->drive.lookAhead + 0.2f * g_step;
		this->PointOnTrack(lane, child->drive.lookAhead + child->drive.distance, &p[0]);
		this->PointOnTrack(other, child->drive.lookAhead + child->drive.distance, &p[1]);
		BlendVector(&b, &p[0], &p[1], fade);
		d.x = b.x - a.x;
		d.y = b.y - a.y;
		d.z = b.z - a.z;
	} else if (FAbs(length - child->drive.length) >= 1.0f && length > child->drive.length) {
		child->drive.lookAhead = child->drive.lookAhead - 0.2f * g_step;
		if (child->drive.lookAhead < 0.0f) {
			child->drive.lookAhead = 0.0f;
		}
		this->PointOnTrack(lane, child->drive.lookAhead + child->drive.distance, &p[0]);
		this->PointOnTrack(other, child->drive.lookAhead + child->drive.distance, &p[1]);
		b.x = (p[1].x * fade) + (1.0f - fade) * p[0].x;
		b.y = (p[1].y * fade) + (1.0f - fade) * p[0].y;
		b.z = (p[1].z * fade) + (1.0f - fade) * p[0].z;
		d.x = b.x - a.x;
		d.y = b.y - a.y;
		d.z = b.z - a.z;
		vNorm(&d);
	}
	int heading = child->angles[1];
	child->position.x = (a.x + b.x) * 0.5f;
	child->position.y = (a.y + b.y) * 0.5f;
	child->position.z = (a.z + b.z) * 0.5f;
	child->angles[1] = ATan((d.x * -1.0f), (d.z * -1.0f));
	if (b.y != a.y) {
		child->angles[0] = ATan(b.y - a.y, child->drive.length);
	}
	if (child->drive.flags & 0x4000000) {
		heading = child->angles[1];
	}
	if (RollHeading(child, &heading)) {
		if (heading == child->angles[1]) {
			if (child->partAngles[1][2] > 0) {
				child->partAngles[1][2] -= (int)(child->spec.speed * 182.04445f);
				if (child->partAngles[1][2] <= 0) {
					child->partAngles[1][2] = 0;
				}
			} else if (child->partAngles[1][2] < 0) {
				child->partAngles[1][2] -= (int)(child->spec.speed * -182.04445f);
				if (child->partAngles[1][2] >= 0) {
					child->partAngles[1][2] = 0;
				}
			}
		} else {
			float degrees = (float)(heading - child->angles[1]) * 0.0054931640625f;
			degrees = degrees * 0.008333334f;
			child->partAngles[1][2] += (int)(degrees * (child->spec.speed * 0.75f) * 182.04445f);
		}
	}
	this->PointOnTrack(child->drive.lane, child->drive.lookAhead * 3.0f + child->drive.distance, &b);
	d.x = b.x - child->position.x;
	d.y = b.y - child->position.y;
	d.z = b.z - child->position.z;
	child->partAngles[0][1] = ATan(d.x * -1.0f, d.z * -1.0f) - child->angles[1];
	child->position.x = this->spec.position.x + child->position.x;
	child->position.y = this->spec.position.y + child->position.y;
	child->position.z = this->spec.position.z + child->position.z;
}

// Address: 0x000B4490
CCarGroup::~CCarGroup() {
	for (int i = 0; i < 10; i++) {
		this->DeleteCar(i);
	}
	CStageObjectManager * action = (CStageObjectManager *)g_lpActMan->GetAction(eACTID_STAGEOBJECTMANAGER);
	if (action != NULL) {
		action->ForgetAction(this->m_ActID);
	}
	for (int i = 0; i < 2; i++) {
		if (this->extraCurves[i] != NULL) {
			this->extraCurves[i]->Release();
		}
		if (this->extraBuffers[i] != NULL) {
			operator delete(this->extraBuffers[i]);
		}
		if (this->curves[i] != NULL) {
			this->curves[i]->Release();
			this->curves[i] = NULL;
		}
		if (this->pointCopies[i] != NULL) {
			FreeAligned16(this->pointCopies[i]);
			this->pointCopies[i] = NULL;
		}
	}
}

// Address: 0x000B45A0
void CCarGroup::PointOnTrack(int lane, float distance, D3DVECTOR * out) {
	CarTrack * track = this->tracks[lane];
	CarTrackPoint * table = this->points[lane];
	float last = (float)track->length - 1.0f;
	if (distance > last) {
		distance = last;
	}
	int segment = this->FindTrackSegment(table, distance, 0, track->entryCount - 1);
	float t = (distance - (float)table[segment].distance) / (float)(table[segment + 1].distance - table[segment].distance);
	if (t > 1.0f) {
		t = 1.0f;
	} else if (t < 0.0f) {
		t = 0.0f;
	}
	__declspec(align(16)) D3DVECTOR point;
	this->curves[lane]->SelectSegment(segment);
	this->curves[lane]->InterpolateSegment((float *)&point, t);
	out->x = point.x;
	out->y = point.y;
	out->z = point.z;
}
