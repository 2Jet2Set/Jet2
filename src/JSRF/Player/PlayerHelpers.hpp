/* JSRF Decompilation: JSRF/Player/PlayerHelpers.hpp
Declarations for the object that holds the methods of CPlayer
(0x0007E830-0x000850BC). The class itself is in JSRF/CPlayer.hpp.

The class CPlayerHolder is declared in CPlayerHolder.hpp (its file keeps the address name).
*/

#ifndef PLAYERHELPERS_HPP
#define PLAYERHELPERS_HPP

#include "CPlayer.hpp"
#include "../Mission/RacePathManager.hpp" // CSysRacePathManager, TrianglePlane, g_talkRegistry
#include "../Mission/TalkCharLive.hpp" // TalkCharLive, TalkCharRecord, MatrixAngles
#include "../Mission/CTalkEvent.hpp" // CTalkEvent, PlayerCamera
#include "../Mission/CMission.hpp" // SomePerPlayerObjMember
#include "../Stage/CSysTagManager.hpp" // CSysTagManager, TagData, CEffectManager
#include "../Hud/Timer.hpp" // PortalMember
#include "PlayerEffects.hpp" // CPlayerEffects, CWindEffect, CSkateRibbon, CSkateRibbonAlt_MAYBE
#include "../../MUSASHI/MMatrix.hpp"
#include "../Actor/CSysTeleporterManager.hpp"

extern CSysPortalManager         g_PortalManager;
extern CSysTeleporterManager     g_TeleporterManager;
extern CSysPlaneRegionManager    g_PlaneRegionManager;
extern CSysBoxRegionManager      g_BoxRegionManager;
extern CSysExitNameRegionManager g_ExitNameRegionManager;
extern CSysCameraRegionManager   g_CameraRegionManager;
extern CSysDeathWarpManager      g_DeathWarpManager;
extern CSysChallengeRegionManager g_ChallengeRegionManager;
extern CSysRouteSectionManager           g_routeSectionManager;
extern CPointRegistry           g_pointRegistry;
extern CSysTagManager            g_lpTagManager;

// MUSASHI vector helpers (fastcall: first two arguments in ecx, edx)
void  __fastcall vSum(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vVecProd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
float __fastcall vNorm(D3DVECTOR * v);
float __fastcall vNormalizedEx(D3DVECTOR * out, D3DVECTOR * v);
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);
float __fastcall Sin(int x);
float __fastcall Cos(int x);
float __cdecl    FSqrt(float x);

// Signed difference of two 16-bit angles (cdecl)
int AngleDiff(int a, int b);

#include "../../MUSASHI/CollisionPlane.hpp"

// A collision contact (0x124 bytes): its plane and the penetration depth.
// PushOut2 takes two of these, SumPushes an array. CPlayer::
// SweepSphere collects them: the corners of the triangles merged into the
// plane, and the surface of the first one.
struct CollisionContact {
	CollisionPlane plane;      // 0x00
	float            depth;      // 0x20
	D3DVECTOR        points[20]; // 0x24
	UINT             pointCount; // 0x114
	UINT             flags;      // 0x118, surface flags (0x100 tested)
	UINT             attribute;  // 0x11C, surface kind
	DWORD            madeBySphere; // 1 when made by SweepSphere, 0 by SweepBody
};

#include "../../MUSASHI/CollisionPlane.hpp"
float __cdecl IntersectPlanes(float * out, float * planeA, float * planeB);

// A line given by a point and a direction (0x20 bytes), as SlopeAngle
// builds it for IntersectLinePlane
struct SlopeLine {
	D3DVECTOR start;     // 0x00
	DWORD     unused_0x0C;
	D3DVECTOR direction; // 0x10
	DWORD     unused_0x1C;
};

// A model node walked by CPlayer::SetModelColour: an array of materials
// (0x20 bytes each, the texture at +0x10), a child and a sibling
struct ModelMaterial {
	BYTE pad_0x00[0x10];
	int  texture; // 0x10
	BYTE pad_0x14[0x20 - 0x14];
};
struct ModelNode {
	BYTE                pad_0x00[0x0C];
	ModelMaterial * materials;     // 0x0C
	UINT                materialCount; // 0x10
	BYTE                pad_0x14[0x64 - 0x14];
	ModelNode *     child;         // 0x64
	ModelNode *     next;          // 0x68
};

// Text overlay helpers of the player camera (cdecl)
void __cdecl SetWindowParts(UINT ActID, UINT parts, int show);
void __cdecl UpdateWindowSprite(UINT ActID, UINT key, D3DVECTOR * point, UINT operation);

// Action class with vtable 0x001CD048 (made by CPlayer::spray_MAYBE): counts
// down from 60 frames, then copies two values into a tag of g_lpTagManager
// and deletes itself
struct SprayTagTimer : CActBase {
	int   framesLeft;
	UINT  tagId;
	DWORD backTagState2_MAYBE; // copied to +0xAC of the tag
	DWORD tagValue_MAYBE; // copied to +0xB0 of the tag

	SprayTagTimer(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT tag, DWORD * values);
	virtual ~SprayTagTimer();
	virtual void Exec0Default();
};

#include "CPlayerHolder.hpp"

// PlayerSetup (the per-player block of the mission
// manager's child 0xB, handed to CPlayer::CPlayer) is defined in
// CMission.hpp, next to CPlayerSlots.

#include "../Effect/CRibbonTrail.hpp"

// Parameters of MakeRibbon (0x2C bytes)
struct PlayerRibbonParam {
	D3DVECTOR position; // 0x00
	float     width;    // 0x0C
	int       maxPoints; // 30 for the player's effects
	int       colour;   // 0x14, -1
	void *    texFile;  // 0x18, the texture file
	float     alphaStart;
	float     acrossFirst_MAYBE;
	float     alphaEnd;
	float     acrossSecond_MAYBE;
};
void MakeRibbon(CActBase * lpParent, eACTID ActID, struct TrailParam * param);

// Actions CPlayer::CPlayer makes for the player; the classes are named
// after their vtables, the sizes are those of the operator new calls;
// CPlayerEffects, CWindEffect, CSkateRibbon and CSkateRibbonAlt_MAYBE are declared in
// PlayerEffects.hpp
struct PointDrawAction : CActBase {
	int point; // 0x44, a point of CPointRegistry
	PointDrawAction(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int point);
	virtual ~PointDrawAction();

	virtual void DrawListDefault(unsigned phase); // 0x0009CBE0
};

UINT getMissionFlags5Inverted();

void __fastcall vAdd(D3DVECTOR * u, D3DVECTOR * v);

// Sound or effect handles (cdecl): whether one still plays, stop it, move it
BOOL IsSoundPlaying(int handle);
BOOL StopSound(int handle);
BOOL SetSoundPosition3D(int handle, D3DVECTOR * position);

// Exec functions of the movement states (MovementStateFunc *[27]; a NULL
// entry does nothing)
typedef void (CPlayer::*MovementStateFunc)();
extern MovementStateFunc g_movementStateFuncs1[27];

// Exec1Default functions of the movement states (0x0020D8A8, after
// g_movementStateFuncs1)
extern MovementStateFunc g_movementStateFuncs2[28];
// Bone indices of the three positions CPlayer::Exec1Default keeps (0x0020D918)
extern UINT g_exec1BoneIndices[3];

// Overlay helpers (cdecl)
void __cdecl SetWindowEffectState(UINT ActID, UINT entry, D3DVECTOR * point, int on);
void __cdecl FadeWindowPictures(UINT ActID, int show);
BOOL __cdecl IsWindowPictureFadeDone(UINT ActID);
// Defined in JSRF/PauseScreen (declared there too)
void SetMenuFlag(int kind, BOOL set);
void ThrowProjectile(D3DVECTOR * position, D3DVECTOR * direction, int target, int type);

// The object at 0x001EB938 that spawns the ball
#include "CCarriedBall.hpp"
#include "../Actor/CSysTeleporterManager.hpp"

// A model of the current player file: a Progress with four colour values and
// a direction (0x90 bytes at least)
struct PlayerModel : Progress {
	float     shaderValues[4]; // 0x74, shader values of the parts (DrawPlayer)
	D3DVECTOR shadowDirection; // 0x84, direction of the shadow model (shadowModel)
};

// A bone of a part (0x20 bytes, eight from 0x50 in the part)
struct PlayerPartBone {
	float position[3];
	float radius_MAYBE;
	UINT  node;
	BOOL  enabled;
	BYTE  pad_0x18[8];
};

// One of the ten parts in the current player file (0x250 bytes): the settings
// attachCurrentPlayerFiles_MAYBE copies into the part's CClothGrid_MAYBE, and
// the bones of its collision spheres
struct PlayerPart {
	float gravity;
	float velocityScale;
	float anchorPull;
	float windStrength;
	float firstWindX;
	float firstWindY;
	float firstWindZ;
	DWORD unused_0x1C;
	float lastWindX;
	float lastWindY;
	float lastWindZ;
	DWORD unused_0x2C;
	float modelHeight;      // the height of the part's model
	UINT  node;             // 0x34
	BOOL  shown;            // 0x38
	float wobbleStrength;   // 0x3C
	BOOL  lit;              // 0x40, uses the player's colour values
	BYTE  pad_0x44[0x50 - 0x44];
	PlayerPartBone bones[8]; // 0x50
	BYTE  pad_0x150[0x250 - 0x150];
};

extern ColliderCylinder g_PlayerColliderCylinderTemplate;
extern PlayerParams g_playerParams;

#endif
