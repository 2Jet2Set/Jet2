/* JSRF Decompilation: JSRF/Stage/CMotionStageObjects.hpp
Declarations for the object at 0x000B0A20 (the action with vtable
0x001CD838, CMotionStageObjects): a set of placed stage objects, each with a model
and motions and a collision sphere or box, of the shape of CFallingStageObjects
(CFallingStageObjects). The constructor and destructor (0x000B0A20-0x000B1289) and
the methods (0x000B1290-0x000B2D3F, with the scalar deleting destructor at
0x000B2D00) are written in CMotionStageObjects.cpp.
*/

#ifndef CMOTIONSTAGEOBJECTS_HPP
#define CMOTIONSTAGEOBJECTS_HPP

#include "CStageParentObject.hpp" // ColliderBox, Progress, StageObjectPlacement, StageObjectManagerView
#include "../Actor/CSwingDoors_MAYBE.hpp" // Motion
#include "../../MUSASHI/MMatrix.hpp"

// Record of the stage object file (FileGet type 6, kind 5, 4) that the
// placement of an object selects (0x38 bytes)
struct MotionSetRecord {
	UINT      flags;        // 0x00, bit 0 and bit 1 pick the kind of the object, bit 21 a box collider
	DWORD     modelKey;     // 0x04, key of the model (FileGet kind 2)
	int       motionKey;    // 0x08, key of the motion (FileGet kind 3)
	float     radius;       // 0x0C, radius of the collision sphere, 0 to take the model's
	int       collisionKey; // 0x10, key of the collision file (FileGet kind 4), -1 for none
	int       boxKey;       // 0x14, key of the box (FileGet kind 7)
	D3DVECTOR offset;       // 0x18, of the object from the placement
	float     angles[3];    // 0x24, its rotation in degrees
	DWORD     soundCue;
	int       motionKey2;   // 0x34, key of a second motion (kinds 1 and 2)
};

// One object of CMotionStageObjects (0x1E0 bytes)
struct MotionStageEntry {
	int                      active;       // 1 for an object of its own, 0 where a nested set took over
	UINT                     kind;           // 0x04, 1 or 2 from the flags of the record
	UINT                     stateFlags;       // bit 30: a contact was seen
	StageObjectPlacement    placement;      // 0x0C
	MotionSetRecord         data;           // 0x34
	int                      regionHandle;
	float                    regionValue;
	int                      drawn;
	int                      visible;
	int                      placed_MAYBE;
	UINT                     fileIndex;      // 0x80
	int                      soundHandle;
	float                    frameStep;       // 0.5 for the models 0x812 and 0x813, else 1
	Progress *      model;          // 0x8C
	Motion *     activeMotion;       // the motion in use
	Motion *     motion;         // 0x94
	float                    frame;          // 0x98, frame of the motion in use
	Motion *     motion2;        // 0x9C
	float                    frame2;       // frame of the second motion
	Motion *     blend;          // 0xA4, made by NewAnimation (kind 1)
	D3DVECTOR                position;       // 0xA8
	int                      angles[3];      // 0xB4
	float                    scale[3];       // 0xC0
	D3DVECTOR                sphereCenter;
	D3DVECTOR                homePosition_MAYBE;
	D3DVECTOR                velocity;       // 0xE4
	int                      turnAngle;
	int                      alpha;          // 0xF4
	float                    matrix[16];     // 0xF8
	int                      visibility;      // result of TestModelVisible
	float                    depth;      // depth from TestModelVisible, becomes m_fZ
	int                      touched_MAYBE;
	int                      state;          // 0x144, 10 when there is no model
	float                    radius;         // 0x148
	UINT                     railCount;      // number of collision handles in rails
	UINT *                   rails;      // rails (MakeRail), made for the model 0xC45
	ColliderSphereQuery      sphereQuery;    // 0x154
	ColliderSphere           collider;       // 0x178
	ColliderBoxPart *   boxTemplate;      // FileGet kind 7, the box the collider follows
	ColliderBoxQuery      boxQuery;       // 0x194
	ColliderBox         collider7;      // 0x1B8
	CollisionTreeNode *                   collisionFile;      // collision file (FileGet kind 4)
	ObjectCollisionNode *  collisionObject;      // its collision object (CSysColiManager::MakeObject)
	ObjectCollisionEntry collisionEntry;      // registered each frame with CSysColiManager
};

// The action with vtable 0x001CD838
struct CMotionStageObjects : CActBase {
	MotionStageEntry * objects; // 0x44
	UINT              count;   // 0x48

	CMotionStageObjects(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placements, UINT count);
	virtual ~CMotionStageObjects();                               // 0x000B1130
	virtual void Exec0Default();                           // 0x000B1290
	virtual void Exec1Default();                           // 0x000B12D0
	virtual void DrawListDefault(unsigned phase);        // 0x000B2D20
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void DrawEntry(UINT index);
	void DrawEntryAtFrameZero(UINT index);
	void PlaceEntry(UINT index);
	void PlaceTurnedEntry(UINT index);
	void FirstUpdateByState(UINT index);
	void SecondUpdateKind0(UINT index);
	void FirstUpdateKind1(UINT index);
	void SecondUpdateKind2(UINT index);
	void Nop1Arg(unsigned unused);      // what the table holds for a state with nothing to do
};

// The update functions of the three kinds (0x000B1770, 0x000B24D0 and
// 0x000B1770; 0x000B2270, 0x00011C80, which does nothing, and 0x000B2B60),
// called with the index of the entry
typedef void (CMotionStageObjects::* MotionEntryUpdate)(UINT index);
extern MotionEntryUpdate g_firstUpdateMethods[3];
extern MotionEntryUpdate g_secondUpdateMethods[3];

// Takes the model key of a record. The constructor makes a nested set in place of an object when this is nonzero and the action flags have bit 3 set
int IsNestedSetModel(UINT modelKey);

Motion * NewAnimation(Motion * anim, UINT frames);
// Poses a model: the info of its model, the blend motion, 0, and a motion with its frame twice
void PoseTreeAdded(struct ProgressMesh * root, struct Motion * dst, int frame, struct Motion * a, float timeA, struct Motion * b, float timeB);
void operator_delete_wrapper(void * ptr);

#endif
