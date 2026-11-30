/* JSRF Decompilation: JSRF/CPointRegistry.hpp
Types of the object at 0x0006DA80-0x0006E90F (provisional name until evidence
names the object): CPointRegistry, a table of registered points that queries
search each frame, and CTextureSlots, the texture slots by key (CTextureSlots.hpp).
*/

#ifndef CPOINTREGISTRY_HPP
#define CPOINTREGISTRY_HPP

#include "Action.hpp"
#include <xtl.h>
#include "PlaneRegionManager.hpp"

// A registered point (0x5C bytes, operator new in AddMember). The bucket
// lookups by id walk the next link of the list of all points, not the bucket
// link (every lookup in the original does this).
struct RegisteredPoint {
	D3DVECTOR         position;   // 0x00
	int               type;       // 0x0C, bit of a query's type mask
	int               id;         // 0x10
	BOOL              enabled;    // 0x14
	int               owner;      // 0x18, the object it belongs to; a query with excludeOwner skips it
	BOOL              lockTarget_MAYBE; // 0x1C, a query that tests it takes it whatever the distance
	int               team;       // 0x20, -1 for none, else tested against a query's queryTeam
	DWORD             hitValues[4]; // 0x24, values of the chained queries that hit this point
	UINT              hitCount;   // 0x34, count of hitValues
	DWORD             pickValues[4]; // 0x38, values of the queries that picked this point
	UINT              pickCount;  // 0x48, count of pickValues
	RegisteredPoint *   bucketNext; // 0x4C
	RegisteredPoint * * bucketPrev; // 0x50
	RegisteredPoint *   next;       // 0x54
	RegisteredPoint * * prev;       // 0x58
};

// A query (at least 0x6C bytes, owned by the caller; CPlayer::QueueLockOn
// adds them each frame with AddQuery)
struct PointQuery {
	D3DVECTOR         position;   // 0x00
	D3DVECTOR         direction;  // 0x0C
	D3DVECTOR         segmentStart; // 0x18, the segment the nearest point is measured from
	D3DVECTOR         segmentEnd;   // 0x24
	int               angle;      // 0x30, Cos(angle / 2) limits the direction
	float             minDistance; // 0x34, least distance
	float             maxDistance[3]; // 0x38, greatest distance per point type
	float             heightAbove; // 0x44, height range above
	float             heightBelow; // 0x48, height range below
	BOOL              chained_MAYBE; // 0x4C, records its value in the points hit by the previous result
	DWORD             value;      // 0x50, value stored in the points hit
	int               excludeOwner; // 0x54, points with this owner are skipped
	int               result;     // 0x58, id of the point found, or -1
	DWORD             typeMask;   // 0x5C
	int               teamMode_MAYBE; // 0x60, 0: points of queryTeam are skipped, 1: only they pass
	int               queryTeam;  // 0x64
	PointQuery *   next;       // 0x68
};

// MUSASHI vector helpers
float __fastcall Cos(int x);
void  __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);
float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);
// Distance of a point to a query (both as floats)
float __fastcall DistanceXZ(float * point, float * query);
// Nearest point on the segments of a query (third argument)

// Registered points and the queries that search them each frame (global
// 0x00251F78, vtable 0x001CC618, 0x818 bytes)
struct CPointRegistry {
	struct RegisteredPoint *   buckets[256];     // 0x004, by the low byte of the id
	struct RegisteredPoint * * bucketTails[256]; // 0x404
	struct RegisteredPoint *   points;           // 0x804
	struct RegisteredPoint * * pointsTail;       // 0x808
	struct PointQuery *   queries;          // 0x80C
	struct PointQuery * * queriesTail;      // 0x810
	int                      nextId;           // 0x814

	CPointRegistry();
	virtual ~CPointRegistry();

	int                    AddMember(int type, BOOL lockTarget_MAYBE, int owner, int team);
	struct RegisteredPoint * FindPoint(int id);
	void                   clearFieldsInSomeLinkedList();
	void                   calledDuringExec();
	void                   SetPointEnabled(int id, BOOL enabled);
	void                   AddQuery(struct PointQuery * query);
	void                   RemovePoint(int id);
	void                   SetPointPosition(int id, D3DVECTOR * position);
};
extern CPointRegistry g_pointRegistry;

#endif
