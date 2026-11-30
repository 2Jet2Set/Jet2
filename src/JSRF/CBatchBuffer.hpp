/* JSRF Decompilation: JSRF/CBatchBuffer.hpp
Types of the object at 0x00042CC0 (provisional name until evidence names the
object): a vertex/index batch buffer, one global instance at 0x001F90C0, and
the function that draws a batched quad strip. The functions are listed as
Global::FUN_ rows; they are thiscall on the batch (or on a draw record), so
they are declared __fastcall with a dummy second parameter.
*/

#ifndef CBATCHBUFFER_HPP
#define CBATCHBUFFER_HPP

#include "Action.hpp"
#include <xtl.h>
#include "../MUSASHI/CDrawFactory.hpp"
#include "../MUSASHI/CMGameGL.hpp"

// COM objects used by the batch, called with the object as the first stack
// argument. Only the slots used here are named, by offset.
// The drawing list of MUSASHI that holds the batch, and its mesh description
#include "../MUSASHI/CBufferEntryList.hpp"

// g_drawFactory (CDrawFactory) is declared in CDrawFactory.hpp

// Objects at CMusashi + 0x544 and + 0x56C (begin/end style calls)
// The shaders of CMusashi
#include "../MUSASHI/CVertexShader.hpp"
#include "../MUSASHI/CPixelShader.hpp"

extern BOOL g_lighting;
extern DWORD g_textureOps[4];   // 0x00251D44, one per stage; stage 0 is not written here
extern int g_texIndexPerStage[4];
extern UINT g_objectCount;


// Texture reference: valid while count is nonzero; key goes to getTexIndex
struct BatchTexture {
	UINT count;
	UINT key;
};

// Draw record: the first two fields are filled by AppendMesh, the rest is
// set by the owner. Two tables of eleven (x, y) pairs follow the texture.
struct BatchDrawRecord {
	UINT               primCount;
	UINT               startIndex;
	BatchTexture * texture;
	float              pos[11][2];  // 0x0C
	float              pos2[11][2]; // 0x64

	BatchDrawRecord();   // 0x00042E80; operator new is followed by this call
	~BatchDrawRecord();  // empty, folded into 0x00011C90 (the shared empty body Nop0Arg)
	void DrawBatch();
};

// The batch buffer at 0x001F90C0; vtable 0x001CA670 has only the scalar
// deleting destructor.
struct CBatchBuffer {
	CBufferEntryList *    com;      // 0x04, the drawing list
	BufferEntry * handle;   // 0x08, its entry for the batch
	MeshDescription          mesh;     // 0x0C, 0x10000 vertices of 32 bytes (layout 0x1206) and 0x40000 indices

	virtual ~CBatchBuffer();

	HRESULT AllocBuffers();
	void CreateMeshHandle();
	HRESULT AppendMesh(BatchDrawRecord * out, MeshDescription * in);
	void ReleaseMesh();
};
extern CBatchBuffer g_batchBuffer;

// ecx is passed through to AppendMesh as its first argument
void __fastcall AppendBatchMesh(BatchDrawRecord * out, int unused, CMGameGL * gl, CDrawFactory * source, MeshDescription ** meshSlot);

#endif
