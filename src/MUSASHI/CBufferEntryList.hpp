/* JSRF Decompilation: MUSASHI/CBufferEntryList.hpp
The drawing lists CDrawFactory::CreateEntryList makes (CDrawBuffer): the game's models draw their meshes through one. */

#ifndef CBUFFERENTRYLIST_HPP
#define CBUFFERENTRYLIST_HPP

#include <xtl.h>
#include <stddef.h>
#include "CVertexBuffer.hpp"
#include "MeshDescription.hpp"

// One entry of the list of CBufferEntryList (0x20 bytes, the leading fields as the MeshEntry
// of the list objects): a vertex buffer with a system memory block.
struct BufferEntry {
	CVertexBuffer * buffer;                 // 0x00
	BYTE * data;                                     // 0x04, the VirtualAlloc block
	UINT format;                                     // 0x08, the vertex layout flags of the memory block
	UINT vertexSize;                                 // 0x0C, the bytes of one vertex in the memory block
	DWORD flags;                                     // 0x10, bit 0: indexed
	DWORD bufferFlags;                               // 0x14, passed on when the vertex buffer is made
	BYTE pad_0x18[0x08];                             // 0x18
};

// The objects CDrawFactory::CreateEntryList makes (vtable 0x001E1640, 0x18 bytes): a list of
// buffer entries, with the texture stage state the draw functions set. The slots up to
// 0x0015E8CF are defined; the draw functions of the next range (MakeEntryFromMesh ...) are
// declared only, with the signatures `ret N` gave.
struct CBufferEntryList {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00159B70
	virtual ULONG __stdcall AddRef();                                                 // 0x0014E1F0 (shared body)
	virtual ULONG __stdcall Release();                                                // 0x00159D40
	virtual BufferEntry * __stdcall MakeEntryFromMesh(DWORD layout, const MeshDescription * mesh, DWORD flags);   // 0x0015E8D0
	virtual BufferEntry * __stdcall MakeColouredEntry(DWORD color, float weight, const MeshDescription * mesh, DWORD flags);   // 0x0015D9E0
	virtual void __stdcall FreeEntry(BufferEntry * entry);                          // 0x001583F0 (shared body)
	virtual HRESULT __stdcall LockVertices(BufferEntry * entry, BYTE * * outData, UINT * outStride3, UINT * outStride1);   // 0x00159510
	virtual void __stdcall UnlockVertices(BufferEntry * entry);                     // 0x00159570
	virtual HRESULT __stdcall LockIndices(BufferEntry * entry, WORD * * outIndices, UINT * outStride4);   // 0x00159580
	virtual void __stdcall UnlockIndices(BufferEntry * entry);                     // 0x001595D0
	virtual HRESULT __stdcall MakeEntryWritable(BufferEntry * entry, BYTE * * outData, UINT * outStride3, UINT * outCount);   // 0x00159C90
	virtual void __stdcall MakeEntryReadOnly(BufferEntry * entry);                  // 0x00159D00
	virtual HRESULT __stdcall SetTextureTransformKind(UINT stage, UINT kind);                    // 0x00159700
	virtual HRESULT __stdcall ResetTextureTransform(UINT stage);                               // 0x00159860
	virtual void __stdcall SetTextureTransform(UINT stage, const float * matrix);            // 0x00159890
	virtual CVertexBuffer * __stdcall GetEntryBuffer(BufferEntry * entry, DWORD * out);   // 0x001595E0
	virtual void __stdcall DrawBufferEntry(BufferEntry * entry);                     // 0x00159600
	virtual void __stdcall InterpolateEntries(BufferEntry * from, BufferEntry * to, float t);   // 0x0015D1C0
	virtual void __stdcall CopyEntryToBuffer(BufferEntry * entry);                            // 0x0015D2E0
	virtual void __stdcall SetWorldMatrix_MAYBE(DWORD matrix);                               // 0x001596E0
	virtual void __stdcall SkinEntry(BufferEntry * entry, const float * matrices, DWORD unused);   // 0x0015CE20
	virtual void __stdcall SkinEntryByBone(BufferEntry * entry, const float * matrices, DWORD unused);   // 0x0015D000
	virtual void __stdcall DrawEntryRange(BufferEntry * entry, DWORD triangles, DWORD firstIndex);   // 0x00159650
	virtual void __stdcall DrawEntryStrip(BufferEntry * entry);                     // 0x001596B0
	virtual BufferEntry * __stdcall JoinEntries(BufferEntry * * parts, UINT partCount, DWORD unused);   // 0x0015C730
	virtual HRESULT __stdcall SetMemory(DWORD vertexData, DWORD indexData);                 // 0x00165400 (shared body)

	// thiscall (ecx = the list; reads the two texture stage words)
	HRESULT MakeMeshBuffer(const MeshDescription * mesh, DWORD format, DWORD bufferFlags, int flags, CVertexBuffer * * out);   // 0x0015D950

	inline CBufferEntryList();
	inline ~CBufferEntryList();
	inline void Delete_MAYBE();

	BufferEntry * entries;                       // 0x04, registered with AddToRegistry (as a node)
	UINT count;                                      // 0x08
	DWORD vertexMemory;                              // 0x0C, the vertex data wrapped by a mesh buffer when the high bit of the flags is set (see MakeMeshBuffer)
	DWORD indexMemory;                               // 0x10, the index data of the same
	ULONG refCnt;                                    // 0x14
};

#endif
