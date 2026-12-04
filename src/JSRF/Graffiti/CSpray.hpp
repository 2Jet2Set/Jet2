/* JSRF Decompilation: JSRF/Graffiti/CSpray.hpp
Declarations for the object at 0x000EB750 (see CSpray.cpp): the sound
callback of the component CSprayer and the methods of its helper
CSpray (declared in CSprayer.hpp), with the data they read.
*/

#ifndef CSPRAY_HPP
#define CSPRAY_HPP

#include "CSprayer.hpp" // CSpray, RequestSpraySound
#include "../Stage/CSysTagManager.hpp" // TagData, g_lpTagManager
#include "../Actor/CTrailWalker.hpp"
#include "../Player/PlayerMethodsTwo.hpp" // ObjectGrindPathNode

// The model of the helper poses as CSpray::SetPosePaint sets it: four
// floats at 0x74 and four words at 0x88 (the entries are picked by g_sprayPoseSlots)
// Layout: stand-in (a view cast over the model for two of its arrays)
struct SprayPoseProgress : Progress {
	float paintLevels[4];
	DWORD unused_0x84;
	DWORD glowLevels[4];
};

// Tag records of the four marks (kind 0 uses all four, kind 1 the first three)
extern TagData     g_sprayTagMiddle;
extern TagData     g_sprayTagPosX;
extern TagData     g_sprayTagNegX;
extern TagData     g_sprayTagBottom;
// By collider list: the points, the normals and the nodes of the model that carry them
extern D3DVECTOR * g_sprayRailPointLists[6];
extern D3DVECTOR * g_sprayRailNormalLists[6];
extern int *       g_sprayRailMeshLists[6];
// The total of the paint that sets the flag 0x10000 of the owner, by kind
extern float       g_sprayPaintNeeded[2];
// The entries of the pose that the paint of each of the four sprays sets
extern int         g_sprayPoseSlots[4];

#endif
