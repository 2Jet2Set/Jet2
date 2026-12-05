/* JSRF Decompilation: JSRF/Event/PlayerCameraModes.hpp
Declarations for the object 0x000A2820-0x000A8298: the
camera modes of PlayerCamera, its constructor and Exec0Default, and the
player state action CPlayerInput. The classes themselves are declared
in JSRF/Mission/CTalkEvent.hpp (PlayerCamera) and JSRF/Player/CPlayer.hpp
(CPlayerInput).

*/

#ifndef PLAYERCAMERAMODES_HPP
#define PLAYERCAMERAMODES_HPP

#include <math.h>
#include "../Player/PlayerHelpers.hpp" // CPlayer, PlayerCamera, PlayerSetup
#include "../../MUSASHI/MMatrix.hpp"

// Angle helpers (cdecl): TurnAngle moves the first 16-bit angle towards
// the second by at most the third; Approach does the same for floats
int   TurnAngle(int angle, int target, int step);
float Approach(float value, float target, float step);

float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
float __fastcall DistanceXZ(float * from, float * to);
float __cdecl    fmin(float a, float b);
float __cdecl    fmax(float a, float b);

// Overlay helpers of the player camera (cdecl)
eACTID MakeWindow(CActBase * parent);
void __cdecl SetWindowPartFlags(UINT ActID, UINT mask, int on);

// Camera presets: an eye offset and a field of view (0x2153A0), the
// eye and target offsets of the lock-on and graffiti cameras (0x2153E8,
// 0x00215400) and the camera offsets of the modes (0x2153DC to 0x21543C)
extern D3DVECTOR g_chaseEyeOffset;
extern UINT      g_chaseFov;
extern UINT      g_cameraFov;
extern D3DVECTOR g_wallEyeOffset;
extern D3DVECTOR g_verticalGrindEyeOffset;
extern D3DVECTOR g_verticalGrindTargetOffset;
extern D3DVECTOR g_playerTargetOffset;
extern D3DVECTOR g_lockOnOffsets[2];
extern D3DVECTOR g_graffitiOffsets[2];
extern D3DVECTOR g_halfpipeAirEyeOffset;
extern D3DVECTOR g_halfpipeAirTargetOffset;
extern D3DVECTOR g_handplantEyeOffset;
extern D3DVECTOR g_handplantTargetOffset;

// A screen vertex of the fade quad (0x1C bytes); the camera keeps four at
// 0x00215458 and six 16-bit indices at 0x00215528
struct BoostQuadVertex {
	float x;
	float y;
	float z;
	float u0;
	float v0;
	float u1;
	float v1;
};
extern BoostQuadVertex g_boostQuadVertices[4];
extern WORD             g_boostQuadIndices[6];

// Hit records of CSysColiManager::NearestContact (the stage hit is StageHit of
// JSRF/Actor/Ball.hpp, which cannot be included with PlayerHelpers):
// the point of a stage hit is at 0x2C, that of an object hit at 0x50
// Layout: stand-in (padded views of the stage and object hit records standing for their real types)
struct StageHitPoint {
	BYTE      pad_0x00[0x2C];
	D3DVECTOR point; // 0x2C
};
struct ObjectHitPoint {
	BYTE      pad_0x00[0x50];
	D3DVECTOR point; // 0x50
};

// Viewports by the number of player cameras (GetGlobal 12) and screen
extern D3DRECT g_viewportsByPlayerCount[5][4];

// Camera mode functions: run when a mode is entered (0x00215534), each
// Exec0Default (0x00215570) and each Exec1Default (cameraModeFunctions)
typedef void (PlayerCamera::*PlayerCameraModeFunc)();
extern PlayerCameraModeFunc g_modeEnterFunctions[15];
extern PlayerCameraModeFunc g_modeExec0Functions[15];
extern PlayerCameraModeFunc cameraModeFunctions[15];

// Routes of computer players (CPlayerInput state 4). A route
// (SomePerPlayerObjMember::path) is a list of entries; an entry is a
// condition graph (type 0) or a target (type 1). A target is a set of path
// graphs and a kind of goal (0: a point of g_CarriedBall, 1: the player of
// g_CarriedBall, 2: any player of another team).
struct PathNode {
	BYTE      pad_0x00[0x90]; // volume tested with someVecsDirectionCheck
	D3DVECTOR position;       // 0x90
	UINT      kind;           // 0x9C, 0: goal, 1: also presses button 1, 2: end, 3: presses button 2
	BYTE      pad_0xA0[0xAC - 0xA0];
	float     stickMagnitude; // 0xAC, 0 to 1
	UINT      flags;          // 0xB0, copied to CPlayerInput::nodeFlags
	int       * sectionIndices; // 0xB4, arguments of IsSectionBlocked
	int       sectionCount;   // 0xB8
	UINT *    neighbours;     // 0xBC
	UINT      neighbourCount; // 0xC0
	BYTE      pad_0xC4[0xD0 - 0xC4];
};
struct PathGraph {
	UINT           condition;      // 0x00, IsConditionMet
	int            conditionValue; // 0x04
	BYTE           pad_0x08[0x10 - 0x08];
	PathNode *     nodes;          // 0x10
	UINT           nodeCount;      // 0x14
	int            * sectionIndices; // 0x18, arguments of IsSectionBlocked
	int            sectionCount;   // 0x1C
};
struct RouteTarget {
	UINT        goalKind;   // 0x00
	PathGraph * graphs;     // 0x04
	int         graphCount; // 0x08
};
struct RouteEntry {
	UINT   type;      // 0x00, 0: PathGraph, 1: RouteTarget
	void * content;   // 0x04
};
struct Route {
	RouteEntry * entries;      // 0x00
	UINT         entryCount;   // 0x04
	int          sections;     // 0x08, arguments of g_routeSectionManager.AddSectionRegion
	UINT         sectionCount; // 0x0C
};

#include "../Actor/TeleporterMember.hpp"

int  FlagsTaken();
extern UINT someControllerMapping[8];
int  xyToAngle(float x, float y);
UINT Random();

struct ScreenQuadVertex {
	float x;
	float y;
	DWORD colour;
	float unused_0x0C;
	float u_MAYBE;  // 0x10
	float v_MAYBE;  // 0x14
};

// The vertices the fade passes use (the quad at 0x00215458 has 0x1C bytes a
// vertex, the one at 0x002154C8 and the overlay at 0x00215740 have 0x18)
struct BoostQuadVertexView {
	float x;
	float y;
	float z;
	float u0;
	float v0;
	float u1;
	float v1;
};

#endif
