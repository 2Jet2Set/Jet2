/* JSRF Decompilation: JSRF/Mission/CObjectiveTarget.hpp
Declarations for the object at 0x000E7670 (see CObjectiveTarget.cpp): the mission
object CObjectiveTarget (vtable 0x001CEDF0, second vtable 0x001CEDE8 at 0x44,
0x104 bytes), a member of a group that the factory 0x000E7D70 makes for a
mission object, and the machine of the group (CMemberDrawer).
*/

#ifndef COBJECTIVETARGET_HPP
#define COBJECTIVETARGET_HPP

#include "../Actor/CPathEnemy.hpp" // EnemyModel, Progress, AddManagerPoint
#include "../Effect/CMotionTrail.hpp" // EnemyFile
#include "../Actor/CRouteWalker.hpp" // CMissionComponent_MAYBE, ReturnsNull_MAYBE
#include "../Stage/CFadingModel.hpp" // SpawnFadingModel
#include "../Player/CPlayer.hpp" // ColliderSphere, ColliderSphereQuery
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

// What the group reads of the entry of a member in the record of the mission
// object (0x1C bytes): where it starts, how it faces and a word whose bit 0
// picks the animation
struct ObjectiveMember {
	D3DVECTOR  position;   // 0x00
	Angles angles;     // 0x0C
	UINT       flags;      // 0x18
};
struct ObjectiveGroupRecord {
	BYTE                 pad_0x00[0x0C];
	UINT                 count;     // 0x0C
	ObjectiveMember * records;   // 0x10
};

// The file FileGet(eFILETYPE_ENEMY, 0x0F, 0, 0) returns
struct ObjectiveFile {
	Progress * *  models;       // 0x00
	BYTE          pad_0x04[0x14];
	Motion * *     animations;   // 0x18, two
};

struct CObjectiveTarget : CActBase, CPathNode {
	int                 state;      // 0xBC, index of the state function in g_objectiveTargetStates
	int                 counter;    // 0xC0
	UINT                index;      // 0xC4, of the objective that the member stands for
	EnemyModel * model;      // 0xC8
	Progress *          extraModel_MAYBE;   // 0xCC
	Motion *             animation;  // 0xD0
	float               frame;      // 0xD4, a random start
	ColliderSphereQuery body;       // 0xD8
	int                 pointId;    // 0xFC
	int                 releasePoint_MAYBE;  // 0x100

	CObjectiveTarget(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, ObjectiveMember * record, UINT index);   // 0x000E7A60
	virtual ~CObjectiveTarget();                                       // 0x000E76F0, scalar deleting destructor 0x000E7C80
	virtual void Exec0Default();                                   // 0x000E7770
	virtual void Exec1Default();                                   // 0x000E7CA0

	void DrawMember();
	void State0();
	void State2();
	void State3();
	void DeleteMember();
	void LoopIdle();
};

// The state functions of the members, by state number (filled at start-up)
typedef void (CObjectiveTarget::*ObjectiveTargetState)();
extern ObjectiveTargetState g_objectiveTargetStates[];

// The machine of the group (vtable 0x001CEE30, 0x30 bytes): draws the members
struct CMemberDrawer : CMissionComponent_MAYBE {
	CFlock * owner;      // 0x04
	BYTE           pad_0x08[0x28];

	virtual void Update() {}
	virtual void LateUpdate_MAYBE() {}
	virtual void Draw(unsigned phase);                 // 0x000E7A00
	virtual void DrawEvent_MAYBE(unsigned phase);                 // inline, folded into 0x000AEE80
	// No destructor of its own: the compiler's is 0x000E7EB0, the scalar deleting destructor is folded into 0x000CD890
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayObjectiveSound(int eventId, D3DVECTOR * position);

// Makes the group of a mission object
void __cdecl MakeObjectiveGroup(CFlock * owner, ObjectiveGroupRecord * record);

#endif
