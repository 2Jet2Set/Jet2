/* JSRF Decompilation: MUSASHI/CDrawFactory.hpp
The maker of MUSASHI's drawing objects (CDrawBuffer, its interface id at 0x001E1758): the game holds the one
instance in g_drawFactory and makes its quad batches, vertex buffers and model devices with it. */

#ifndef CDRAWFACTORY_HPP
#define CDRAWFACTORY_HPP

#include <xtl.h>
#include <stddef.h>

struct CMGameGL;
struct CQuadBatch;
struct CQuad;
struct CMeshList;
struct CDrawBuffer;
struct CVectorBuffer;
struct CQuadBuffer;
struct CBufferEntryList;

struct CDrawFactory {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00156D60
	virtual ULONG __stdcall AddRef() { return ++refCnt; }                            // 0x001532F0 (shared body)
	virtual ULONG __stdcall Release();                                               // 0x00156DC0
	virtual HRESULT __stdcall Setup(CMGameGL * graphics);                     // 0x0015A020
	virtual HRESULT __stdcall CreateEntryList(UINT count, DWORD unused, CBufferEntryList * * out);   // 0x00159D70
	virtual HRESULT __stdcall CreateQuadBuffer(UINT count, UINT blocks, DWORD flags, CQuadBuffer * * out);   // 0x00159450
	virtual HRESULT __stdcall CreateVectorBuffer(UINT count, DWORD flags, CVectorBuffer * * out);   // 0x00158F00
	virtual HRESULT __stdcall CreateDrawBuffer(UINT count, DWORD flags, CDrawBuffer * * out);   // 0x00158A80
	virtual HRESULT __stdcall CreateList(UINT count, UINT type, CMeshList * * out);   // 0x00158490
	virtual HRESULT __stdcall createChild(UINT quads, UINT unused, CQuadBatch * * out);   // 0x00157CB0
	virtual HRESULT __stdcall CreateQuad(int textureIndex, UINT size, DWORD unused, CQuad * * out);   // 0x00157710

	CDrawFactory() : refCnt(0) {}
	~CDrawFactory() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor
	// The destructor body: called as Shutdown(this) with the object on the stack, and not as
	// a destructor.
	void __stdcall Shutdown();                                                   // 0x0015A110

	ULONG refCnt;                                    // 0x04

	static const IID iid;                            // 0x001E1758
};

// The maker of MUSASHI's drawing objects
extern CDrawFactory * g_drawFactory;

#endif
