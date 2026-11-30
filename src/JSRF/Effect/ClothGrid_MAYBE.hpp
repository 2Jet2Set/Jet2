/* JSRF Decompilation: JSRF/Effect/ClothGrid_MAYBE.hpp
Types of the first half of the object whose vtable is 0x001C454C
(CClothGrid_MAYBE, 0x118 bytes), 0x15420-0x15B9F: the model of an actor drawn
as a grid of nodes that hang from the model's first mesh and swing like
hair or cloth. Each row of the grid is a chain of columns nodes; the nodes
are moved by a Verlet step (position and previous position), pulled towards
the anchors the meshes give them, kept at the length of their chain links,
pushed out of the spheres in the vector list, and the meshes are posed on
them. The second half (0x15BA0-0x16038) is in the same file.
*/

#ifndef CLOTHGRID_MAYBE_HPP
#define CLOTHGRID_MAYBE_HPP

#include "CLensFlare.hpp" // Progress
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>
#include "../Stage/PlaneRegionManager.hpp"

// One node of the grid (0x5C bytes)
struct ClothGridNode_MAYBE {
	D3DVECTOR position;      // 0x00
	D3DVECTOR previous;      // 0x0C, position of the last step
	D3DVECTOR velocity;      // 0x18, position minus previous
	D3DVECTOR anchor;         // 0x24, where the mesh of the node is
	D3DVECTOR up;            // 0x30, the direction the node's mesh points along
	D3DVECTOR alongDir;      // 0x3C, towards the next node of the row
	float     alongLength;   // 0x48, length of the link to the next node of the row
	float     downLength;    // 0x4C, length of the link to the node of the next row
	D3DVECTOR normal;        // 0x50
};


#include "CClothGrid_MAYBE.hpp"

void  __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vSum(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vAddProd(D3DVECTOR * u, D3DVECTOR * v, float a);
void  __fastcall vMultNorm(D3DVECTOR * out, D3DVECTOR * v, float a);
void  __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
float __fastcall vNormalizedEx(D3DVECTOR * out, D3DVECTOR * v);
float __fastcall vNorm(D3DVECTOR * v);
float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);
float __fastcall Sin(int x);
float FRandom();
int   rint(float x);

float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vVecProd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);

// Constants for the vertex shader context, in .data: (1024, 1, 0, 0.5); the
// call passes a count of 2 and so also reads the first face of g_boxTriangleCorners
extern float g_gridShaderConstants[4];

#endif
