/* JSRF Decompilation: JSRF/Actor/CFlock.hpp
Declarations for the object at 0x000C5830 (see CFlock.cpp): the mission
object CFlock (vtable 0x001CDFF0) and the node of its path
(CPathNode, vtable 0x001CE1B8). Moved here from MissionObjectManager.hpp,
which includes this file.
*/

#ifndef CFLOCK_HPP
#define CFLOCK_HPP

#include "../Mission/MissionPlayerState.hpp" // MissionObjectNode, MissionPlayerState
#include "../../MUSASHI/MMatrix.hpp"

struct CMissionMachine_MAYBE;
struct CMissionComponent_MAYBE;
struct CFlock;

// Three 16-bit angles in 32 bits each, copied as a structure
struct Angles {
	int x;
	int y;
	int z;
};

// The region of a mission object in its stage data, read by the test of its
// regionKind (g_regionTests), each in its own shape
union MissionRegion {
	D3DVECTOR corners[4];   // IsInQuadRegion: four corners around the object
	struct {
		int   angle;        // IsInSectorRegion: the widest angle from the heading
		float radius;
	} sector;
	float     radius;       // IsInCircleRegion
	D3DVECTOR segment[2];   // HasCrossedRegion, HasCrossedRegionOneWay: the line to cross
};

// A node of the path of a mission object (vtable 0x001CE1B8, 0x78 bytes).
// Offsets are from the start of the node. Slot 0 links the node to its owner,
// slot 1 unlinks it; derived node classes (0x001CE1C0, 0x001CE1C8, where it
// sits at offset 0x44 of the object) override the second.
struct CPathNode {
	D3DVECTOR     position;        // 0x04
	Angles    angles;          // 0x10
	float         speed;           // 0x1C
	float         fall;            // 0x20, added to the height every frame
	D3DVECTOR     wanderCentre_MAYBE;        // 0x24
	float         distance;        // 0x30, to the player
	D3DVECTOR4    sphere;        // 0x34, the centre and radius of the model's bounding sphere
	float         light;        // 0x44
	int           soundHandle;        // 0x48
	UINT          flags;           // 0x4C, 2, 0x40 and 0x80000000 are tested
	DWORD         index_MAYBE;        // 0x50
	int           point;           // 0x54, a point of CPointRegistry and CMissionGeometry, -1 for none
	int           pointHeld;        // 0x58
	int           pickupSpawned;        // 0x5C
	D3DVECTOR     origin;          // 0x60
	CFlock * owner;          // 0x6C
	CPathNode * prev;           // 0x70
	CPathNode * next;           // 0x74

	virtual void AddToPath(CPathNode * prev, CFlock * owner, DWORD index);  // 0x000C6090, makes the node the first or the next of the path
	virtual void RemoveFromPath();                                                   // 0x000C60C0, takes the node out of the path
};

// The mission object (vtable 0x001CDFF0, 0xEC bytes); only the fields that the
// functions of this object use are named
struct RouteStep;

struct CFlock : CActBase {
	D3DVECTOR position;       // 0x44, the place of the object; it starts at home (0x80)
	Angles    angles;       // 0x50, the heading (three angles); it starts at homeAngles (0x8C)
	float     speed;       // 0x5C, the speed along the heading
	float     verticalSpeed;       // 0x60, the vertical speed (falls when negative)
	int       startNode;       // 0x64, the node of the graph that the route starts in
	DWORD     timer;       // 0x68, a frame counter of the states
	int       pathCount;       // 0x6C, a count of path nodes
	float     playerDistance;       // 0x70, the distance to the player
	D3DVECTOR offset;       // 0x74, the walker's offset from the object
	D3DVECTOR home;       // 0x80, the place the object was made at
	Angles    homeAngles;       // 0x8C, the heading the object was made with
	int       memberCount;       // 0x98, a count taken from the record, at most 5 for the default kind
	UINT      kind;           // 0x9C, the record's kind
	int       regionKind;       // 0xA0, the index of the test of the region in g_regionTests
	UINT      flags;          // 0xA4, 0x10, 0x20, 0x800, 0x2000, 0x10000 are tested
	D3DVECTOR * target;     // 0xA8, the point the walk goes toward (the player, or the follow point of the object before)
	D3DVECTOR followPoint;   // 0xAC, where the object after this one in the chain follows
	int       targetNode;       // 0xB8, -1; the node of the graph that the route ends in
	RouteStep * route;       // 0xBC, the route (a ring of RouteStep made by MakeStepRing)
	DWORD     unused_0xC0;
	RouteStep * routeBuffer;       // 0xC4, the same ring (freed by the destructor)
	D3DVECTOR * formation;     // 0xC8, the places of the members (a table of vectors)
	MissionRegion * region;       // 0xCC, the record's third word; the region for the tests
	CPathNode * first;    // 0xD0, the first node of its path
	CMissionComponent_MAYBE * walker;  // 0xD4, the walk of the object (its state machine)
	CMissionMachine_MAYBE * flockState_MAYBE;  // 0xD8, the state machine of the flock, which keeps the current node of the path
	DWORD     unused_0xDC;       // 0xDC
	CFlock * chainPrev;  // 0xE0, the object before this one in a chain
	CFlock * chainNext;  // 0xE4, the object after
	int       (__cdecl * callback)(int event, D3DVECTOR * position); // 0xE8, the sound and event callback of the kind

	CFlock(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CFlock();                               // 0x000C6150, scalar deleting destructor 0x000C6670
	virtual void Exec0Default();                           // 0x000C58A0
	virtual void Exec1Default();                           // 0x000C5910
	virtual void DrawListDefault(unsigned phase);         // 0x000C5940
	virtual void DrawListFreezeCam(unsigned phase);       // 0x000C5970
	virtual void DrawListUncoveredPause(unsigned phase);  // inline, folded into 0x000B3DE0

	BOOL IsPlayerInRegion();
	BOOL IsInRange_MAYBE(float distance);   // returns TRUE, folded into 0x00033800
	BOOL StartRoute();
	int  UpdateRoute();
	void GiveBackCount(int count);
	int  RunCallback(int event, D3DVECTOR * position);
	void StopSoundHandle(int * handle);
	BOOL IsSoundHandlePlaying(int handle);
	void PlaySoundAt(int sound, D3DVECTOR * position);
	BOOL IsInQuadRegion(D3DVECTOR * point);
	BOOL IsInSectorRegion(D3DVECTOR * point);
	BOOL IsInCircleRegion(D3DVECTOR * point);
	RouteStep * MakeStepRing(int count);
	BOOL IntersectLines(D3DVECTOR * out, float * a, float * b);
	BOOL HasCrossedRegion(D3DVECTOR * point);
	BOOL HasCrossedRegionOneWay(D3DVECTOR * point);
};

// The tests of the region of an object by the index in regionKind
typedef BOOL (CFlock::*RegionTest)(D3DVECTOR * point);
extern RegionTest g_regionTests[5];


// The crossing of two lines in the XZ plane, each given by two points (6 floats)

#endif
