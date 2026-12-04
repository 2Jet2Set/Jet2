/* JSRF Decompilation: JSRF/Graffiti/CSprayer.hpp
Declarations for the object at 0x000E96E0 (see CSprayer.cpp): the
component CSprayer (vtable 0x001CEE78, 0x1F4 bytes) of a mission object, a
state machine that plays a route of points with a model, four collider spheres
and a helper object, derived from CMissionComponent_MAYBE.
*/

#ifndef CSPRAYER_HPP
#define CSPRAYER_HPP

#include "../Actor/CPathEnemy.hpp" // EnemyModel, EnemyContact, AddManagerPoint
#include "../Actor/CRouteWalker.hpp" // CMissionComponent_MAYBE, CFlock
#include "../Mission/MissionObjectManager.hpp" // MissionRecord, g_missionPlayer, g_missionGeometry
#include "../Stage/CSysTagManager.hpp" // CEffectManager
#include "../Actor/CTrailWalker.hpp" // NewAnimation
#include "../Player/CPlayer.hpp" // ColliderSphereQuery
#include "../Player/PlayerHelpers.hpp" // vDiff, g_pointRegistry
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

// The helper object that sits at 0x30 of the component (0x6C bytes; its
// constructor is 0x000EB830, and its other methods are in the range after
// CSprayer). Only what the component reads is named; the constructor
// writes -1 over the first six words.
struct CSpray {
	DWORD sprayKind;
	UINT  rails[5];
	int   sounds[8];       // 0x18, two groups of four sound handles
	int   handle;          // 0x38, a sound handle
	UINT  tags[4];         // 0x3C, the ids of the tags that RegisterTags registers
	// Layout: stand-in (floats declared as DWORD, read and written through casts)
	DWORD tagFraction[4];
	DWORD tagGlowTo_MAYBE[4];

	CSpray(DWORD kind);                    // 0x000EB830
	void MakeRails();
	void FreeRails();
	void PlaceRails(Progress * model);
	void RegisterTags(UINT actId);
	void RemoveTags();
	void RefreshTags(Progress * model);
	UINT CountPaintedTags(UINT * flags);
	void SetPosePaint(Progress * model);
	void DrawTags(Progress * model);
};

// The file FileGet(eFILETYPE_ENEMY, 0xC, 0, 0) returns: the models at 0x00,
// the table of the animations at 0x18 and the collisions at 0x20
struct SprayerFile {
	Progress * *  models;       // 0x00
	BYTE          pad_0x04[0x14];
	Motion * * animations;  // 0x18
	BYTE          pad_0x1C[4];
	CollisionTreeNode * *      collisions;   // 0x20
};

// The fields from 0x04 to 0x2F. The component derives from CMissionComponent_MAYBE, from
// these and from the helper (CSpray) at 0x30: the original constructor
// stores the vtable of CMissionComponent_MAYBE and runs the helper's constructor before
// it stores its own vtable (a member would be constructed after the vtable
// store), and the state table has 8-byte entries (pointers to members of a
// class with multiple inheritance) and a dynamic initializer.
// Layout: stand-in (members of the base class as a struct of their own, which puts CSpray at 0x30)
struct SprayerFields {
	CFlock *      owner;       // 0x04
	int                 state;       // 0x08, index in g_sprayerStates
	BYTE                pad_0x0C[4];
	int                 counter;     // 0x10
	D3DVECTOR           position;    // 0x14
	BYTE                pad_0x20[0xC];
	float               light;       // 0x2C, from LightStack::LightValue
};

struct CSprayer : CMissionComponent_MAYBE, SprayerFields, CSpray {
	BYTE                pad_0x9C[4];
	D3DVECTOR *         points;      // 0xA0
	UINT                count;       // 0xA4
	UINT                round;       // 0xA8
	UINT                index;       // 0xAC
	D3DVECTOR4          position4;   // 0xB0, the model's place in view space
	BYTE                pad_0xC0[4];
	int                 markTimer;    // 0xC4
	UINT                marksDropped;    // 0xC8
	int                 effects[5];  // 0xCC
	int                 handles[4];  // 0xE0
	int                 markUp[4]; // 0xF0
	int                 topEffect;   // 0x100
	int                 placeEffects[3]; // 0x104
	Progress * *        models;      // 0x110
	Progress *          model;       // 0x114
	Motion * *    animations;  // 0x118
	Motion *             motion;   // 0x11C
	Motion *      blendMotion;   // 0x120
	Motion *      overlayMotion_MAYBE;   // 0x124
	Motion *              pose;        // 0x128
	float               motionFrame;   // 0x12C, the frame of motion
	float               blendFrame;   // 0x130
	float               overlayFrame_MAYBE;   // 0x134
	float               frame6_MAYBE;   // 0x138
	float               frame13_MAYBE;   // 0x13C, the frame of animation 0x13
	float               blendWeight;   // 0x140
	int                 phase;       // 0x144
	int                 lastPhase;   // 0x148, the phase that RunPhase saw last
	int                 phaseStep;   // 0x14C, 0 until the phase has started
	ColliderSphereQuery bodies[4];   // 0x150
	ObjectCollisionNode *              collision;   // 0x1E0
	ObjectCollisionEntry entry;  // 0x1E4
	int                 point;       // 0x1EC
	int                 releasePoint_MAYBE;   // 0x1F0

	CSprayer(CFlock * owner);                         // 0x000EA3B0
	virtual ~CSprayer();                                    // 0x000EA570, scalar deleting destructor 0x000EACB0
	virtual void Update();                                    // 0x000EA6A0
	virtual void LateUpdate_MAYBE();                                    // 0x000E96E0
	virtual void Draw(unsigned phase);                    // 0x000E97F0
	virtual void DrawEvent_MAYBE(unsigned phase);                    // 0x000E9A40

	// The states that g_sprayerStates lists by number
	void State0();
	void State1();
	void State2();
	void State3();
	void State4();
	void State5();
	void State6();
	void StartWalk();
	void State8();
	void State9();

	BOOL TurnToNextPoint();
	void QueueMarkColliders();
	void GetMarkPosition(D3DVECTOR * out);
	void GetMarkPositions(D3DVECTOR out[5]);
	void FollowMarks();
	BOOL WalkToNextPoint();
	void RunPhase();                                        // 0x000ED010, in SprayerPhases

	// The phases that g_sprayerPhases lists by number (SprayerPhases)
	void Phase0();
	void Phase1();
	void Phase2();
	void Phase3();
	void Phase4();
	void Phase5();
	void Phase6();
	void Nop0Arg();
};

typedef void (CSprayer::*SprayerState)();
extern SprayerState g_sprayerStates[11];
extern SprayerState g_sprayerPhases[7];

// Called by the states with a place (0x000EB160), and the sound callback that
// the factory stores in the owner (0x000EB750)
void __cdecl MakeSprayRing(CFlock * object, D3DVECTOR * position);
int __cdecl RequestSpraySound(UINT id, D3DVECTOR * position);

// The factory (0x000EAC20): makes the component of a mission object
void __cdecl MakeSprayer(CFlock * object, MissionRecord * record);

#endif
