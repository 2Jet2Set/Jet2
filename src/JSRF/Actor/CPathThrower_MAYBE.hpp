/* JSRF Decompilation: JSRF/Actor/CPathThrower_MAYBE.hpp
Declarations for the object at 0x000E3720 (see CPathThrower_MAYBE.cpp): the mission
object CPathThrower_MAYBE (vtable 0x001CED20, 0x22C bytes), a member of a group that
the factory 0x000E4E10 makes for a mission object, and the machine that walks
the group (CShadowVolumes, its methods follow 0x000E5030).
*/

#ifndef CPATHTHROWER_MAYBE_HPP
#define CPATHTHROWER_MAYBE_HPP

#include "CPathEnemy.hpp" // AnimationTable, EnemyModel, g_missionPlayer, g_missionGeometry
#include "ThrownObject.hpp" // ColliderCylinderQuery
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "CRouteWalker.hpp" // CMissionComponent_MAYBE
#include "../Effect/CLensFlare.hpp" // CQuadBatch, Progress
#include "../Mission/RacePathManager.hpp" // g_lighting, g_alphaBlendEnabled
#include "../Player/PlayerSnapshot.hpp" // g_lightStack.ptrIntoArray1
#include "../../MUSASHI/MMatrix.hpp"

void __cdecl AddManagerPoint(int pointId_MAYBE, D3DVECTOR * position);
struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);

// What the group reads of the entry of a member in the record of the mission
// object (0x20 bytes): where it starts, how it faces and the points that it
// walks to
struct PathRecord {
	D3DVECTOR   position;   // 0x00
	Angles  angles;     // 0x0C
	UINT        count;      // 0x18
	D3DVECTOR * points;     // 0x1C
};
struct PathRecords {
	BYTE             pad_0x00[0x0C];
	UINT             count;     // 0x0C
	PathRecord * records;   // 0x10
};

// The file FileGet(eFILETYPE_ENEMY, 0x10, 0, 0) returns
struct PathThrowerFile {
	Progress **   models;       // 0x00
	BYTE          pad_0x04[0x14];
	AnimationTable * animation;   // 0x18
	BYTE          pad_0x1C[4];
	CollisionTreeNode * * collision; // 0x20
};

// The model that an object of the chain draws (a Progress at 0x0C)
// Layout: stand-in (a padded view standing for the model table of a member)
struct ShadowBody {
	BYTE       pad_0x00[0x0C];
	Progress * model;      // 0x0C
};

// What the draw reads of an object of the chain of the owner (the chain links
// the nodes at 0x44 of the objects, so the object is 0x44 before its node)
// Layout: stand-in (a padded view of a member reached back from its path node, with the node pointer held as an int)
struct ShadowObject {
	BYTE             pad_0x00[0x90];
	UINT             flags;        // 0x90, 0x2000 and 0x1000000 hide the object
	BYTE             pad_0x94[0x24];
	int              next;         // 0xB8, the node after
	int              kind;         // 0xBC, 2 draws the shadow volume
	BYTE             pad_0xC0[0x34];
	D3DVECTOR        direction;    // 0xF4
	float            scale;        // 0x100
	float            matrix[16];   // 0x104
	BYTE             pad_0x144[0x20];
	ShadowBody * body;         // 0x164
};

// The machine of the group (vtable 0x001CED6C, 0x3C bytes): darkens the screen
// around the objects of the group with stencil volumes
struct CShadowVolumes : CMissionComponent_MAYBE {
	CFlock *    owner;      // 0x04
	BYTE              pad_0x08[0x28];
	CQuadBatch * buffer;     // 0x30
	BYTE              pad_0x34[8];

	CShadowVolumes();                                          // 0x000E5380
	virtual void Update() {}
	virtual void LateUpdate_MAYBE() {}
	virtual void Draw(unsigned phase);                 // 0x000E5030
	virtual void DrawEvent_MAYBE(unsigned phase);                 // inline, folded into 0x000AEE80
	virtual ~CShadowVolumes();                                 // 0x000E53D0, scalar deleting destructor 0x000E5430
};

struct CPathThrower_MAYBE : CActBase, CPathNode {
	int                      state;          // 0xBC, index of the state function in g_pathThrowerStates
	int                      counter;        // 0xC0
	int                      turn;       // 0xC4, the turn
	int                      tilt;       // 0xC8, the tilt
	D3DVECTOR                target;         // 0xCC, the point it walks to
	UINT                     index;          // 0xD8, of the point
	D3DVECTOR                probeFrom;       // 0xDC
	D3DVECTOR                probeTo;       // 0xE8
	D3DVECTOR                normal;         // 0xF4
	float                    length;         // 0x100
	float                    matrix[16];     // 0x104
	int                      turnSpeed;      // 0x144
	UINT                     cooldown_MAYBE;      // 0x148
	D3DVECTOR4               drawSphere;      // 0x14C
	D3DVECTOR *              points;         // 0x15C
	UINT                     pointCount;     // 0x160
	Progress **              models;         // 0x164
	AnimationTable *           file;           // 0x168
	Motion *           pose;           // 0x16C, the pose the model is animated with
	Motion *           startPose;      // 0x170, copy of pose that the blend at the end starts from
	float                    secondFrame_MAYBE;      // 0x174
	float                    finishBlend;    // 0x178, 0 to 1 once the member is finished (flag 0x2000)
	ObjectCollisionEntry entry;          // 0x17C
	BYTE                     pad_0x184[0x24];
	CollisionQuery           query;          // 0x1A8
	ColliderCylinderQuery    cylinderQuery;  // 0x1EC
	UINT                     shortRail;      // 0x210, a rail (MakeRail)
	UINT                     longRail;      // 0x214
	int                      tag;            // 0x218
	float                    tagGlowFrom_MAYBE;      // 0x21C
	float                    tagGlowTo_MAYBE;      // 0x220
	int                      sound;          // 0x224
	int                      sound2;         // 0x228

	CPathThrower_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, PathRecord * record);   // 0x000E45D0
	virtual ~CPathThrower_MAYBE();                                       // 0x000E3830, scalar deleting destructor 0x000E48F0
	virtual void Exec0Default();                                   // 0x000E4910
	virtual void Exec1Default();                                   // 0x000E4F10
	virtual void DrawListDefault(unsigned phase);                // 0x000E3930
	virtual void DrawListFreezeCam(unsigned phase);              // 0x000E3BB0
	virtual void DrawListUncoveredPause(unsigned phase);         // inline, folded into 0x000B3DE0

	void EnterAimAtPlayer();
	void EnterWalk();
	void EnterFinished();
	void UpdateCollision();
	void UpdatePose();
	int  TurnToTarget();
	int  FindFarthestContact(SegmentHits * hits, void * * best);
	void SteerAlongPoints();
	void ThrowAtPlayer();
	void PushOutOfWalls();

	// Not virtual
	void State5();                                           // the empty state 5, folded into 0x00011C90
};

// The state functions of the members, by state number (filled at start-up)
typedef void (CPathThrower_MAYBE::*PathThrowerState)();
extern PathThrowerState g_pathThrowerStates[];

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayGroupSound(int event, D3DVECTOR * position);

// Makes the group of a mission object
void __cdecl MakePathGroup(CFlock * owner, PathRecords * record);

#endif
