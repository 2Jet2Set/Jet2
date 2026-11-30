/* JSRF Decompilation: JSRF/RibbonTrail.hpp
Types of the object 0x00013FF0-0x00014954 (provisional name until evidence
names the object): CRibbonTrail, the action that draws a ribbon trail behind
a point (vtable 0x001C4500, 0xC0 bytes). CPlayer makes three of them for the
player (PlayerHelpers.hpp declares the members it calls).
*/

#ifndef RIBBONTRAIL_HPP
#define RIBBONTRAIL_HPP

#include <string.h>
#include "Action.hpp"
#include "SaveData.hpp" // g_scratchPad
#include "../MUSASHI/MMatrix.hpp"
#include <xtl.h>

#include "../MUSASHI/CVertexBuffer.hpp"

// A vertex of the ribbon (0x18 bytes), two per point
struct TrailVertex {
	D3DVECTOR position;  // 0x00
	DWORD     colour;    // 0x0C
	float     v;         // 0x10, fades from alphaEnd along the ribbon
	DWORD     across_MAYBE; // 0x14, second texture coordinate (the vertex format 0x142 is position, colour, one texture set)
};

// The points a ribbon keeps for one drawing action (0x14 bytes): a ring of
// positions from first to last, and the last one that was drawn
struct TrailEntry {
	eACTID      drawActID;  // 0x00, the action whose draw phase it is for
	UINT        first;      // 0x04, oldest point
	UINT        last;       // 0x08, newest point
	UINT        lastDrawn;  // 0x0C
	D3DVECTOR * points;     // 0x10, maxPoints of them
};

#include "CRibbonTrail.hpp"

void MakeRibbon(CActBase * lpParent, eACTID ActID, TrailParam * param);
void AddRibbonPoint(eACTID index);

float __fastcall vNormalizedEx(D3DVECTOR * out, D3DVECTOR * v);
void  __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
void  __fastcall vSum(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vVecProd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);

extern BOOL g_lighting;
extern int g_texIndexPerStage[4];

#endif
