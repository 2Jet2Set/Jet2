/* JSRF Decompilation: MUSASHI/CQuadBatch.hpp
A batch of textured quads (CDrawBuffer) that CDrawFactory::createChild makes; the game draws its preview
models with the one in g_quadBatch. */

#ifndef CQUADBATCH_HPP
#define CQUADBATCH_HPP

#include <xtl.h>
#include <stddef.h>

struct CVertexBuffer;

// The objects createChild makes (vtable 0x001E144C): a list of textured quads in one vertex
// buffer with an index buffer.
struct CQuadBatch {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00157D70
	virtual ULONG __stdcall AddRef();                                                 // 0x00157CA0
	virtual ULONG __stdcall Release();                                                // 0x00157DB0
	virtual HRESULT __stdcall BeginBatch();                                         // 0x0015A910
	virtual UINT __stdcall EndBatch();                                           // 0x0015A940
	virtual HRESULT __stdcall WriteQuad(const void * source, UINT mode);          // 0x0015A880
	virtual HRESULT __stdcall AppendQuads(const void * source, UINT count, UINT mode);   // 0x0015A560
	virtual void __stdcall ClearVertices();                                            // 0x00157C50
	virtual void __stdcall SetScale(float scale, float depthStep);                  // 0x00157BF0
	virtual void __stdcall DrawQuad(const void * source, UINT mode);          // 0x0015A960
	virtual void __stdcall DrawQuads(int quads);                                  // 0x0015A660

	CQuadBatch() : buffer(NULL), quads(0), depth(0), rhw(0), depthStep(0), firstDepth(0), cursor(NULL), written(0), refCnt(0) {}
	~CQuadBatch() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor
	// Listed as CQuadBatch::CQuadBatch, but it is not the constructor (the
	// constructor is inline in CDrawFactory::createChild).
	HRESULT __stdcall Init(UINT quads, DWORD unused);                                // 0x001579D0

	CVertexBuffer * buffer;                 // 0x04, vertices (four per quad) and indices (six per quad)
	UINT quads;                                      // 0x08
	float depth;                                     // 0x0C, the z of the next quad
	float rhw;                                       // 0x10, the 1/w of the next quad
	float depthStep;                                 // 0x14, what each quad moves depth up and rhw down by
	float firstDepth;                                // 0x18, the depth a batch starts at
	BYTE * cursor;                                   // 0x1C, the locked vertices, the next quad's place
	DWORD written;                                   // 0x20, the quads of the batch so far
	ULONG refCnt;                                    // 0x24

	static const IID iid;                            // 0x001E16B8
};

#endif
