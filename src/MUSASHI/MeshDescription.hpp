/* JSRF Decompilation: MUSASHI/MeshDescription.hpp
A mesh description: the vertices in a user layout and the indices. MUSASHI's drawing lists make their buffers from
it (CDrawBuffer); the game's models carry one per node (Progress), with the node's materials. */

#ifndef MESHDESCRIPTION_HPP
#define MESHDESCRIPTION_HPP

#include <xtl.h>

// What the list objects (CMeshList and its derived classes) are handed: a mesh of vertices in
// a user vertex layout (flags select the layout: bits 1-3 the position and normal arrangement,
// 0x10 a further vector, 0x40 a diffuse colour) and triangles as triples of vertex indices.
struct MeshDescription {
	BYTE * vertices;                                 // 0x00
	UINT vertexCount;                                // 0x04
	DWORD flags;                                     // 0x08
	UINT stride;                                     // 0x0C, bytes between vertices
	WORD * indices;                                  // 0x10
	UINT indexCount;                                 // 0x14
	DWORD primitiveKind;                             // 0x18, 0: triangle list, 1: triangle strip (2 also occurs in the game); the vertex buffer maker wants 0
	DWORD unused_0x1C;                                  // 0x1C (the game's descriptions are 0x20 bytes)
};

// A material as packed colours, as CMGameGL::StoreMaterial and SetMaterialPart take it.
struct PackedMaterial {
	DWORD diffuse;
	DWORD specular;
	DWORD ambient;
	DWORD emissive;
	float power;
};

#endif
