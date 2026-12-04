/* JSRF Decompilation: JSRF/Actor/TrackCarGroup.hpp
Declarations for the object at 0x000ACDB0 (0x000ACDB0-0x000AD79F plus the scalar
deleting destructor at 0x000AD7A0): the constructor, destructor and helpers of
the action with vtable 0x001CD6E8 (CTrackCar, a car that follows a track of
its owner). Its Exec0Default, Exec1Default and the contact test follow in
TrackCarMethods (0x000AD7C0-0x000ADE88), which belongs to the same object; the two
files declare the class separately until they are merged.
*/

#ifndef TRACKCARGROUP_HPP
#define TRACKCARGROUP_HPP

#include "../Stage/CFallingStageObjects.hpp" // ColliderResult, ObjectCollisionEntry, Progress
#include "../Player/PlayerHelpers.hpp" // vNorm
#include "../../MUSASHI/MMatrix.hpp"

// What the entries of CCarGroup::tracks point to (the file is
// FileGet(eFILETYPE_CAROBJ, file, 0, key)): a header of two counts, then the
// points (CCarGroup::points points at them)
struct CarTrack {
	UINT entryCount; // 0x00
	UINT length; // 0x04, the distance at which the last point lies
};

// A point of a track (0x10 bytes): the distance along the track and where it is
struct CarTrackPoint {
	UINT      distance; // 0x00
	D3DVECTOR position; // 0x04
};

// What a track becomes (MakeLinearCurve makes it from the points): a curve of MUSASHI
#include "../../MUSASHI/CurveBase.hpp"

// What the constructor of CCarGroup is given (0x28 bytes), copied to
// CCarGroup::spec
struct CarGroupSpec {
	D3DVECTOR position; // 0x00
	int       angles[3]; // 0x0C
	float     scale[3];  // 0x18
	UINT      id;       // 0x24, file number * 0x400 + index in the file
};

// The record the id selects (FileGet(eFILETYPE_CAROBJ, file, 7, 0), 0x68 bytes),
// copied to CCarGroup::group
struct CarGroupRecord {
	int   flags;          // bit 31: the cars are not on a track
	int   unused_0x04;
	int   trackKeys[2];   // 0x08, FileGet kind 0 (the track), -1 for none
	int   unused_0x10;
	int   unused_0x14;
	int   carIds[10];     // 0x18, id (file number * 0x400 + index) of each car to make, -1 for none
	float carSpeeds[10];  // 0x40, handed to the cars as their starting distance
};

// The parent action of CTrackCar (vtable 0x001CD8C8, its constructor is
// CCarGroup::CCarGroup; it makes the cars in AddCar): a set of up to ten cars
// that drive along one or two tracks. Its methods are in CCarGroup.
struct CCarGroup : CActBase {
	UINT                     fileIndex;      // 0x44
	CarGroupSpec    spec;           // 0x48
	DWORD                    unused_0x70;
	ICurve *              extraCurves_MAYBE[2];    // released in the destructor
	BYTE                     pad_0x7C[0x84 - 0x7C];
	void *                   extraBuffers_MAYBE[2];    // freed in the destructor
	eACTID                   cars[10];       // 0x8C, action ids, 0 for none
	CarTrackPoint * points[2];      // 0xB4, in the tracks
	UINT                     carCount;       // 0xBC
	ICurve *              curves[2];      // 0xC0, made from the points
	D3DVECTOR4 *             pointCopies[2]; // 0xC8, what the curves were made from
	UINT                     flags;          // 0xD0, bit 31: no track, the action deletes itself
	CarGroupRecord           group;          // 0xD4
	CarTrack *               tracks[2];      // 0x13C

	CCarGroup(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, CarGroupSpec * spec, int makeCars);
	virtual ~CCarGroup();

	// Is there a free place among the cars (-1: no)
	inline int FindFreeCar() {
		for (int i = 0; i < 10; i++) {
			if (this->cars[i] == 0) {
				return i;
			}
		}
		return -1;
	}
	// Deletes the car in a place
	inline void DeleteCar(UINT index) {
		if (index < 10 && this->cars[index] != 0) {
			CActBase * car = g_lpActMan->GetAction(this->cars[index]);
			if (car != NULL) {
				car->SetDelete(car);
				car->SetDeleteChild(car->m_lpChild);
				this->cars[index] = (eACTID)0;
				this->carCount--;
			}
		}
	}

	int  FindTrackSegment(CarTrackPoint * table, float distance, UINT first, UINT last);
	int  IsBlockedByCar(struct CTrackCar * child);
	void MakeTrackCurves();
	void DeleteCarByActID(eACTID ActID);
	void DeleteAllCars();
	int  AddCar(UINT flags, UINT id, float startDistance, float speed);
	void SpawnGroupCars(int replaceCars);
	void PointOnTrack(int lane, float distance, D3DVECTOR * out);
	void PointOnTrackAt_MAYBE(int lane, float distance, D3DVECTOR * out);
	void MoveAlongTrack(struct CTrackCar * child);
	void MoveAlongBlendedTrack(struct CTrackCar * child);
};

// What the constructor of CTrackCar is given (0x18 bytes): the car's
// settings, copied to CTrackCar::spec
struct CarSpec {
	UINT  flags;       // 0x00, bit 31: not on a track
	UINT  id;          // 0x04, file number * 0x400 + index in the file
	int   soundCue;    // tag of the effect, -1 for none
	DWORD unused_0x0C;
	DWORD unused_0x10;
	float speed;
};

// The action with vtable 0x001CD6E8
struct CTrackCar : CActBase {
	int                       regionHandle;      // handle from CStageRegions::FindRegion
	int                       regionValue_MAYBE;
	int                       effectHandle_MAYBE;
	D3DVECTOR                 previous;      // 0x50, position of the last frame
	int                       prevAngles[3]; // 0x5C
	int                       prevPartAngles[2][3]; // copy of partAngles
	float                     deceleration;
	D3DVECTOR                 partOffsets_MAYBE[2];
	D3DVECTOR                 velocity;      // 0x9C, position minus previous
	float                     matrix[16];    // 0xA8
	int                       visibility;
	float                     depth;      // depth of the model, becomes the action's m_fZ
	int                       reserved_MAYBE;
	UINT                      state;         // 0xF4
	UINT                      parkedFrames;      // frames in state 4
	UINT                      fileIndex;     // 0xFC
	int                       soundHandle;     // last result of PlayObjectSound
	CollisionTreeNode *                    collisionFile;     // collision file (FileGet kind 5)
	ObjectCollisionNode *                    collisionObject;     // its collision object (CSysColiManager::MakeObject)
	ObjectCollisionEntry  collisionEntry;     // registered each frame with CSysColiManager
	ColliderSphereQuery       sphereQuery;   // 0x114
	ColliderSphere            collider;      // 0x138
	ColliderBoxPart *     boxTemplate;   // 0x150, FileGet kind 8
	ColliderBoxQuery          boxQuery;      // 0x154
	ColliderBox           box;           // 0x178
	CarSpec          spec;          // 0x190
	Progress *                model;         // 0x1A8, FileGet kind 2; 0 while inactive
	Progress *                tiltedModel_MAYBE;     // FileGet kind 3, only when spec.flags has bit 29
	UINT                      flags;         // 0x1B0
	int                       segmentIndex_MAYBE;
	int                       lane;     // index into CCarGroup::tracks
	float                     distance;
	float                     length;
	float                     lookAhead;
	float                     speed;
	float                     blendStartDistance_MAYBE;
	float                     unused_0x1D0;
	float                     frontBlend;
	float                     rearBlend;
	float                     blendStep;
	D3DVECTOR                 position;      // 0x1E0
	int                       angles[3];     // 0x1EC
	float                     scale[3];      // 0x1F8
	int                       partAngles[2][3];

	CTrackCar(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, CarSpec * spec, float startDistance);
	virtual ~CTrackCar();
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void TurnBack(CCarGroup * owner);
	void Accelerate(CCarGroup * owner);
	void MoveAlongTrack(CCarGroup * owner);
	void ResetCar();
	void TurnByDistanceMoved();
	int  LaneSide();
	UINT ContactSide(ColliderResult ** results);
};

// The callers pass edx = 0 as a second argument, which RotateCoord ignores
void __fastcall RotateCoord(int * angles, int unused);

// Draws a Progress model's frame depth for the cull test
int TestModelVisible(struct Progress * model, float * out);

// The mesh node of a model (0x14 holds its translation)
// Layout: stand-in (a padded view of the mesh node, returned for a ProgressMesh)
struct CarMeshNode {
	BYTE      pad_0x00[0x14];
	D3DVECTOR translation; // 0x14
};
CarMeshNode * FindNthMesh(ProgressMesh * meshes, int index);

#endif
