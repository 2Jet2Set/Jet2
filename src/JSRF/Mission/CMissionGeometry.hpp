/* JSRF Decompilation: JSRF/Mission/CMissionGeometry.hpp
Declarations for the object at 0x000C12F0 (see CMissionGeometry.cpp): the class
CMissionGeometry, a set of geometry and tag helpers with no data of its own. A
single instance (the pointer at 0x00257CE8) is the receiver of all of them;
most do not read it.
*/

#ifndef CMISSIONGEOMETRY_HPP
#define CMISSIONGEOMETRY_HPP

#include "../Player/PlayerHelpers.hpp" // vector helpers, CPlayer, CSysTagManager, CPointRegistry, IsSoundPlaying, SetSoundPosition3D
#include "../Player/PlayerMethodsTwo.hpp" // SegmentStageHit, SetWindowMissionFigures
#include "../Stage/CPointRegistry.hpp" // RegisteredPoint
#include "MissionPlayerState.hpp" // MissionPlayerState
#include "CTalkEvent.hpp" // PlayerCamera
#include "../../MUSASHI/MMatrix.hpp"

void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);
void __fastcall vAddProd(D3DVECTOR * u, D3DVECTOR * v, float a);
void __fastcall vSub(D3DVECTOR * u, D3DVECTOR * v);
void __fastcall vInverse(D3DVECTOR * out, D3DVECTOR * v);
void __fastcall vSubScaleAdd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v, float a);

// Marks a point as drawn (mode 0 to 3) for the action that is drawing
void __cdecl UpdatePlayerWindowSprite(UINT playerId, UINT key, UINT operation);

// Direction (0, 0, 1) that DirectionFromAngles turns by a set of angles
extern float g_unitZ[5];
// Table read by GetSoundGroup
extern int g_soundGroupOfKind[];

// Something with a fade factor at 0x58 (the Progress objects of the effects)
// Layout: stand-in (a padded view cast over Progress to reach one member)
struct FadeObject {
	BYTE  pad_0x00[0x58];
	float fade; // 0x58
};

// A walk along a polyline of points (WalkPath)
struct PathPoints {
	GrindPathNode * points; // 0x00
	int             count;  // 0x04
};
struct PathWalker {
	PathPoints * path;      // 0x00
	D3DVECTOR        position;  // 0x04
	int              segment;   // 0x10, index of the point the walk is after
	float            fraction;  // 0x14, along the segment
	BOOL             backwards; // 0x18
};

// The class with vtable 0x001CDC58: the destructor is its only virtual function
struct CMissionGeometry {
	CMissionGeometry();
	virtual ~CMissionGeometry();                                                // scalar deleting destructor 0x000C1F00

	void  DirectionFromAngles(int * angles, float * out);
	int   GetVisibility(FadeObject * object, D3DVECTOR4 * position, float nearLimit, float fadeStart, float farLimit);
	int   AngleBetween(D3DVECTOR * a, D3DVECTOR * b);
	int   AngleDifference(int from, int to);
	int   MoveAngleTowards(int angle, int target, int step);
	void  ReflectContact(D3DVECTOR * out, ColliderResult * contact, float a, float b);
	void  TurnToSide(float * direction, int * angles, int halfTurn);
	BOOL  IsPlayerReachable();
	BOOL  IsWallFlags_MAYBE(UINT flags);
	void  UpdatePointSprite(int point);
	void  ReleasePoint(int * point);
	void  DrawTagProgress(UINT tag);
	int   GetSoundGroup(int index);
	BOOL  WalkPath(PathWalker * walker, float distance, D3DVECTOR * direction);
	BOOL  NearestContactOffset(D3DVECTOR * out, SegmentHits * contacts, void * * hit, UINT mask);
	BOOL  UpdateTag(UINT * tag, float * frontState, float * outFraction);
	void  NudgeDirection(D3DVECTOR * a, D3DVECTOR * b);
	void  ShowTextOverlay();
	void  RefreshTagPosition(UINT tag);
	void  TurnTowards(int * angles, D3DVECTOR * direction, int step);
};

#endif
