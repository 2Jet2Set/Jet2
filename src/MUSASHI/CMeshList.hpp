/* JSRF Decompilation: MUSASHI/CMeshList.hpp
The base of the list objects of the drawing code (CDrawBuffer.hpp, which includes this where it defines them):
the skin and shadow lists the game's skinned models draw through. */

#ifndef CMESHLIST_HPP
#define CMESHLIST_HPP

#include <xtl.h>
#include "MeshDescription.hpp"

struct CVertexBuffer;

// One triangle of the shadow table: the doubled indices, the neighbour across each edge, the normal.
struct ShadowTriangle {
	WORD index[4];                                   // 0x00
	WORD neighbour[3];                               // 0x08
	WORD padding;                                    // 0x0E, written 0
	D3DVECTOR normal;                                // 0x10
	DWORD facing;                                    // 0x1C, 0 when the triangle faces the light, -1 when not (MarkFacingTriangles)
};
// An entry of the list objects (0x14 bytes, free while the vertex buffer is NULL).
struct MeshEntry {
	CVertexBuffer * buffer;                 // 0x00
	ShadowTriangle * block;                      // 0x04, the VirtualAlloc block (triangle records, then the vertices)
	UINT triangleCount;                              // 0x08
	DWORD * vertices;                                // 0x0C, inside the block, after the triangle records
	DWORD drawnTriangleCount;                         // 0x10, the triangles of the last shadow volume drawn (CShadowList)
};

// The base of the list objects (vtable 0x001E1478): QueryInterface refuses (E_UNEXPECTED),
// AddRef (0x001532F0), Release (0x0014D080) and the stubs are bodies shared with other classes.
// The classes of vtables 0x001E1498 and 0x001E14B8 derive from it.
struct CMeshList {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00157F00
	virtual ULONG __stdcall AddRef();                                                 // 0x001532F0 (shared body)
	virtual ULONG __stdcall Release();                                                // 0x0014D080 (shared body)
	virtual MeshEntry * __stdcall MakeEntry(const MeshDescription * mesh); // 0x00157F10
	virtual void __stdcall FreeEntry(MeshEntry * entry);                       // 0x00157F20, called for every entry before they are freed
	virtual void __stdcall DrawShadowVolume(MeshEntry * entry, float scale);         // 0x00157F30
	virtual void __stdcall SetCaps(DWORD caps);                                  // 0x00157F20
	virtual void __stdcall RedrawShadowVolume(MeshEntry * entry);                          // 0x00157F20

	CMeshList() : refCnt(0) {}
	inline ~CMeshList();                          // 0x00157F40, sets the vtable (the derived classes' destructors call it)
	HRESULT __stdcall AllocEntries(UINT count, DWORD unused);                        // 0x00157F50
	void __stdcall FreeEntries();                                                    // 0x00157FC0

	ULONG refCnt;                                    // 0x04
	// Layout: stand-in (the base serves both lists, MeshEntry records of 0x14 bytes in CShadowList and ShapeEntry records of 0x10 in CShapeList, so the entries are bytes here and cast at each use)
	BYTE * entries;                                  // 0x08, count entries of 0x14 bytes
	UINT count;                                      // 0x0C
};

#endif
