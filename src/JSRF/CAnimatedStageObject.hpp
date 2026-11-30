/* JSRF Decompilation: JSRF/CAnimatedStageObject.hpp
Declarations for the object at 0x000AFEE0 (the action with vtable
0x001CD7F8, CAnimatedStageObject): one placed stage object made of up to ten animated
models. When something touches it, it plays its animations one after the
other. See CAnimatedStageObject.cpp for how the object's edges were found.
*/

#ifndef CANIMATEDSTAGEOBJECT_HPP
#define CANIMATEDSTAGEOBJECT_HPP

#include "CSwingDoors_MAYBE.hpp" // Motion, Progress, StageObjectPlacement, ColliderResult
#include "PlayerHelpers.hpp" // vNorm
#include "../MUSASHI/MMatrix.hpp"

// One animation of the record: a model and the motion it plays
struct AnimationStep {
	int  model;      // 0x00, key of the model (FileGet kind 2), -1 for none
	int  motion;     // 0x04, key of the motion (FileGet kind 3), -1 for none
	DWORD unused_0x08;
	int  frames;     // 0x0C, how long the animation runs (state 3)
};

// Record of the stage object file (FileGet type 6, kind 5, 9) that the
// placement selects (0xB8 bytes)
struct AnimationSequence {
	UINT             flags;           // 0x00
	DWORD            unused_0x04;
	int              animCount;       // 0x08, number of animations in use
	int              collisionKey;    // 0x0C, key of the collision file (FileGet kind 4), -1 for none
	DWORD            unused_0x10;
	int              effect;          // 0x14, effect for PlayObjectSound, -1 for none
	AnimationStep anims[10];       // 0x18
};

// The action with vtable 0x001CD7F8
struct CAnimatedStageObject : CActBase {
	int                      hitCount_MAYBE;
	StageObjectPlacement    placement;     // 0x48
	AnimationSequence         data;          // 0x70
	int                      regionHandle;     // handle from CStageRegions::FindRegion
	float                    regionValue;
	int                      drawn;     // set when drawn
	int                      visible;     // set when visible
	Progress *      model;         // 0x138, models[0]
	Progress *      models[10];    // 0x13C
	Motion *     motion;        // 0x164, motions[0]
	Motion *     motions[10];   // 0x168
	float                    frame;         // 0x190, frame of the playing motion
	int                      anim;          // 0x194, the animation playing
	int                      lastAnim_MAYBE;
	UINT                     fileIndex;     // 0x19C
	int                      soundHandle;     // last result of PlayObjectSound
	D3DVECTOR                position;      // 0x1A4
	int                      angles[3];     // 0x1B0
	float                    scale[3];      // 0x1BC
	D3DVECTOR                sphereCenter;
	D3DVECTOR                homePosition_MAYBE;
	D3DVECTOR                velocity;      // 0x1E0
	int                      alpha;         // 0x1EC
	float                    matrix[16];    // 0x1F0
	int                      visibility;     // result of TestModelVisible
	float                    depth;     // depth from TestModelVisible, becomes m_fZ
	int                      counter;       // 0x238, frames in the animation
	UINT                     state;         // 0x23C
	float                    radius;        // 0x240
	ColliderSphereQuery      sphereQuery;   // 0x244
	ColliderSphere           collider;      // 0x268
	CollisionTreeNode *                   collisionFile;     // collision file (FileGet kind 4)
	ObjectCollisionNode *                   collisionObject;     // its collision object (CSysColiManager::MakeObject)
	ObjectCollisionEntry collisionEntry;     // registered each frame with CSysColiManager

	CAnimatedStageObject(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, StageObjectPlacement * placement);
	virtual ~CAnimatedStageObject();                               // 0x000B0190
	virtual void Exec0Default();                           // 0x000B0210
	virtual void Exec1Default();                           // 0x000B0600
	virtual void DrawListDefault(unsigned phase);        // 0x000B06E0
	virtual void Exec0Event();                             // inline, folded into 0x000AECC0
	virtual void Exec1Event();                             // inline, folded into 0x000AEE80
	virtual void DrawListEvent(unsigned phase);          // inline, folded into 0x000AE660
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
