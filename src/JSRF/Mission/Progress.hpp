/* The model drawing object (0x74 bytes, vtable 0x001CAA8C, CLensFlare). */
#ifndef PROGRESS_HPP
#define PROGRESS_HPP

#include <xtl.h>
#include "../../MUSASHI/MMatrix.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
#include "../../MUSASHI/CDrawFactory.hpp"

struct Motion;
struct CBufferEntryList;
struct CMeshList;
struct BufferEntry;
struct CDrawFactory;
struct ProgressMesh;
struct ProgressMatrix;
struct ProgressNode;
struct CVertexShader;

// Model drawing object (0x74 bytes, vtable 0x001CAA8C)
struct Progress {
	union {
		CBufferEntryList * entryList;      // 0x04, the device's entries of the meshes
		CMeshList *        meshList;       // the same for a model that casts shadow volumes
	};
	ProgressMesh *   meshes;           // 0x08, one per node
	ProgressMesh *   secondMesh;       // 0x0C, the last node's mesh of drawing kinds 1 and 2
	int                  drawMode;         // 0x10, index into the draw tables g_progressDrawFuncs and g_progressDrawAtFuncs
	DWORD                drawKind;         // 0x14, drawing kind 0-3 from the last node (ReadDrawKind)
	DWORD                shaderIndex;      // 0x18, row of the shader contexts and vertex formats
	UINT                 matrixCount;      // 0x1C, one per mesh
	ProgressMatrix * matrices;         // 0x20, one per mesh; freed with FreeAligned16
	DWORD                flags;            // 0x24
	float                secondRed;        // 0x28, colour of the second buffer: red,
	float                secondGreen;      // 0x2C, green,
	float                secondBlue;       // 0x30, blue
	float                secondAlpha;      // 0x34, and alpha
	float                scale;            // 0x38, from ProjectedScale
	float                height;           // 0x3C, added to the translation when drawing
	DWORD                stage1Operation;  // 0x40, texture stage 1 operation
	DWORD                stage1Key;        // 0x44, texture stage 1 key
	D3DVECTOR4           stage1Colour;     // 0x48, constant colour of stage 1
	float                alphaOverride;    // 0x58, alpha override when not negative
	float                stage1AlphaOffset; // 0x5C, added to the alpha of stage1Colour
	UINT *               partTextures;     // 0x60, count, then texture keys
	void (Progress::*    drawEntry)(BufferEntry * entry);                         // 0x64
	void (Progress::*    drawEntryRange)(BufferEntry * entry, DWORD count, DWORD firstIndex); // 0x68
	DWORD *              textureKeys;      // 0x6C
	UINT                 textureKeyCount;  // 0x70

	Progress();
	virtual ~Progress();

	virtual void Create(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes);
	virtual void CreateWithSecondBuffer(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes);
	virtual void CreateShared(CMGameGL * gl, CBufferEntryList * device, ProgressNode * nodes);
	virtual void CreateSharedWithSecondBuffer(CMGameGL * gl, CBufferEntryList * device, ProgressNode * nodes);
	virtual void Draw(Motion * anim, float frame);
	virtual void DrawAt(Progress * other);
	virtual int  Free();
	virtual void FreeMesh(ProgressMesh * mesh);

	void CollectTextures(ProgressNode * nodes, UINT count);
	void CopyParts(ProgressNode * node, ProgressMesh * mesh);
	void CreateMeshBuffer(CMGameGL * gl, ProgressNode * node, ProgressMesh * mesh, DWORD flags);
	void CreateMeshBuffers(CMGameGL * gl, ProgressNode * node, ProgressMesh * mesh, DWORD flags);
	int  GetPartTexture(UINT index);
	void DrawEntry(BufferEntry * entry);
	void DrawEntryPrimitives(BufferEntry * entry, DWORD triangles, DWORD firstIndex);
	void DrawEntryQuads(BufferEntry * entry);
	void DrawEntryQuadList(BufferEntry * entry, DWORD count, DWORD firstIndex);
	void ProjectedScale(Progress * other);
	void Animate(Motion * anim, float frame);
	void DrawFlat(ProgressMesh * meshes, ProgressMesh * secondMesh_MAYBE);
	void DrawSecondBufferScaled(Progress * other, CVertexShader * context);
	void DrawSecondBuffer();
	void DrawMeshes(ProgressMesh * mesh, int function);
	void DrawMeshesAt(ProgressMatrix * matrices, int function);
	void DrawFlatAt(ProgressMatrix * matrices);
	void BuildTree(ProgressNode * node, ProgressMesh * * cursor, int * index);
	void ReadDrawKind(ProgressNode * nodes, UINT count);
	void UnlinkLastSibling(ProgressNode * node);
	void CountNodes(ProgressNode * node, UINT * nodeCount, UINT * modelCount);
	BOOL IsVisible();
	void SetPartColour(D3DCOLOR colour);
	void SetShaderConstants();
	void LoadMeshMatrix(UINT index);
	void DrawMode0(Motion * anim, float frame);
	void DrawMode1(Motion * anim, float frame);
	void DrawMode2(Motion * anim, float frame);
	void DrawMode3(Motion * anim, float frame);
	void DrawMode5(Motion * anim, float frame);
	void DrawMode6(Motion * anim, float frame);
	void DrawAtMode0(Progress * other);
	void DrawAtMode1(Progress * other);
	void DrawAtMode2(Progress * other);
	void DrawAtMode3(Progress * other);
	void DrawAtMode5(Progress * other);
};

#endif
