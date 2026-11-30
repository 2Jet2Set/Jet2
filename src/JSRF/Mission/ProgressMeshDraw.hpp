/* JSRF Decompilation: JSRF/Mission/ProgressMeshDraw.hpp
Mesh drawing functions of Progress (CLensFlare.hpp), the table
g_meshDrawFuncs that Progress::DrawMeshes and DrawMeshesAt call through, and
the visibility test they share (see ProgressMeshDraw.cpp).
*/

#ifndef PROGRESSMESHDRAW_HPP
#define PROGRESSMESHDRAW_HPP

#include "../Effect/CLensFlare.hpp"

// Frustum test of the bounding sphere of a mesh (Progress::flags flags
// 0x08: test, 0x80: scale the radius)
BOOL IsMeshVisible(DWORD flags, ProgressMesh * mesh);

// Mesh functions of g_meshDrawFuncs, called with the Progress and one mesh
void DrawMesh1(Progress * progress, ProgressMesh * mesh);
void DrawMesh0(Progress * progress, ProgressMesh * mesh);
void DrawMesh3(Progress * progress, ProgressMesh * mesh);
void DrawMesh4(Progress * progress, ProgressMesh * mesh);
void DrawMesh5(Progress * progress, ProgressMesh * mesh);
void DrawMesh6(Progress * progress, ProgressMesh * mesh);

// By drawing kind; entry 2 does nothing
extern void (* g_meshDrawFuncs[7])(Progress * progress, ProgressMesh * mesh);

#endif
