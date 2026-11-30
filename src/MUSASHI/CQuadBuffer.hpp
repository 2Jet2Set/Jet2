/* JSRF Decompilation: MUSASHI/CQuadBuffer.hpp
A buffer of quad vertices kept in memory (CDrawBuffer) that CDrawFactory's slot 0x14 makes; the game's
flares and effects fill and draw it. */

#ifndef CQUADBUFFER_HPP
#define CQUADBUFFER_HPP

#include <xtl.h>
#include <stddef.h>

struct QuadDesc;
struct CVertexBuffer;

// The objects CDrawFactory::CreateQuadBuffer makes (vtable 0x001E1610, 0x20 bytes): a vertex buffer of
// `count` quads (four vertices of 0x18 bytes) with a system memory copy of `memCount` blocks of
// 0x60 bytes, read-only between updates. AddQuad-DrawQuads are in the next range.
struct CQuadBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00159180
	virtual ULONG __stdcall AddRef();                                                 // 0x00159170
	virtual ULONG __stdcall Release();                                                // 0x00159420
	virtual void __stdcall BeginQuads();                                            // 0x00159080, starts appending (locks the vertices)
	virtual UINT __stdcall EndQuads();                                            // 0x001590B0, unlocks them, returns how many were appended
	virtual HRESULT __stdcall AddQuad(const QuadDesc * desc);             // 0x0015C5D0
	virtual HRESULT __stdcall FillQuads(const QuadDesc * desc, UINT count, UINT stride);   // 0x0015C600
	virtual void __stdcall ClearQuads();                                            // 0x001590D0, clears the vertices
	virtual HRESULT __stdcall RefillCopy(const DWORD * source, UINT count);         // 0x00159330, refills the memory copy
	virtual HRESULT __stdcall DrawOneQuad(const QuadDesc * desc);             // 0x0015C670
	virtual HRESULT __stdcall DrawQuads(UINT count);                              // 0x0015C6E0

	inline CQuadBuffer();
	inline ~CQuadBuffer();
	inline void Delete_MAYBE();

	CVertexBuffer * buffer;                 // 0x04, registered with AddToRegistry (as a node)
	UINT count;                                      // 0x08
	BYTE * mem;                                      // 0x0C
	UINT memCount;                                   // 0x10
	DWORD * cursor;                                  // 0x14, the locked vertices
	UINT used;                                       // 0x18
	ULONG refCnt;                                    // 0x1C
};

#endif
