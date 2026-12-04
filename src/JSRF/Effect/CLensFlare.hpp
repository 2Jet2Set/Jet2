/* JSRF Decompilation: JSRF/Effect/CLensFlare.hpp
Classes of the object at 0x00044940: CLensFlare, a sun lens-flare action created by CSunFlareSpawner;
CSunFlareSpawner; LightStack, the stack of light settings; and
CXboxSaveManager, the memory-unit save file code; then Progress and a group of
drawing helpers.

LightStack and LightSettings are declared in LightStack.hpp, SXboxSaveInfoHeader
and CXboxSaveManager in CXboxSaveManager.hpp.
*/

#ifndef CLENSFLARE_HPP
#define CLENSFLARE_HPP

#include "../Event/Action.hpp"
#include <xtl.h>
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CSysColiManager.hpp"

// The buffer of quad vertices that g_drawFactory's slot 0x14 makes
#include "../../MUSASHI/CQuadBuffer.hpp"
// g_drawFactory (CDrawFactory.hpp): slot 0x14 makes a
// CQuadBatch.

// An element of the lens flare: copied from g_flareElements, three per flare
struct FlareElement {
	BOOL     enabled_MAYBE;
	float    scale;        // 0x04, position along the line from the sun through the screen centre
	D3DCOLOR colourCentre; // 0x08, drawn with the sun at the centre of the view (t = 0)
	D3DCOLOR colourEdge;   // 0x0C, drawn with the sun at the edge of the visible cone (t = 1)
	float    sizeCentre;   // 0x10, size with the sun at the centre of the view
	float    sizeEdge;     // 0x14, size with the sun at the edge of the visible cone
	int      fadeStep;     // 0x18, drawn size step, 0..6
};

// Settings of a flare, copied from g_flareSettings by the constructor's table
// index argument
struct FlareSettings {
	DWORD    unused_0x00;
	DWORD    unused_0x04;
	DWORD    unused_0x08;
	DWORD    unused_0x0C;
	float    size;     // 0x10
	D3DCOLOR colour;   // 0x14
	BOOL     drawElements; // 0x18
};

// Point vertex written by DrawPoint (0x20 bytes)
struct FlareVertex {
	D3DVECTOR position;
	DWORD     angle;    // 0x0C, zero: no rotation (QuadDesc::angle)
	D3DCOLOR  colour;
	DWORD     block;    // 0x14
	float     scaleX;   // 0x18
	float     scaleY;   // 0x1C
};

// Vertex of the quads written by WriteQuad (0x18 bytes)
struct FlareQuadVertex {
	D3DVECTOR position;
	D3DCOLOR  colour;
	float     u;
	float     v;
};

// One quad as two triangles
struct FlareQuad {
	FlareQuadVertex vertices[6];
};

#include "../../MUSASHI/CVertexBuffer.hpp"

// Action class with vtable 0x001CA788 (size 0x948), created by
// CSunFlareSpawner for some stages: the sun and its lens flare. Each frame it
// tests the line from the camera to the sun against the stage (up to 30
// collision boxes) and fades the flare in and out.
struct Progress;
struct CLensFlare : CActBase {
	DWORD              flags_MAYBE;
	int                state;        // 0x48: 0 off, 1 visible, 2 hidden, 3 fading in, 4 fading out
	BOOL               fixedView;     // fixed: never updated from the camera
	D3DVECTOR          cameraPosition;     // camera position (the parent's 0x44)
	FlareSettings  settings;     // 0x5C
	DWORD              stageId;      // 0x78, also the effect file id
	CQuadBuffer *     quadBuffer;
	BOOL               sunGiven;     // sun position given by the constructor
	D3DVECTOR          sunPosition;  // 0x84
	D3DVECTOR          modelPosition;
	D3DVECTOR          sunInView;     // sun position in view space
	float              projected[2];  // projected sun position
	float              screenOffsetX;     // projected position relative to the screen centre
	float              screenOffsetY;
	DWORD              pad_0xB8[3];
	float              viewCos;     // cosine of the angle between the view and the sun
	float              cosFadeStart;     // Cos(0x271C)
	float              cosFadeEnd;     // Cos(0x38E3), the edge of the visible cone
	char               drawStyle;     // drawing style 0, 1 or 2
	DWORD              layers;
	DWORD              unused_0xD8;
	FlareElement * elements;     // 0xDC, three
	int                timer;        // 0xE0
	void *             layer1Texture;     // FileGet(eFILETYPE_EFFECT, stageId, 1, 0)
	void *             layer2Texture;     // FileGet(eFILETYPE_EFFECT, stageId, 1, 1)
	DWORD              pad_0xEC[3];
	float              viewMatrix[16]; // view matrix
	FlareVertex *  vertices;     // 0x138, three
	CollisionQuery     queries[30];  // 0x13C
	int                queryCount;   // 0x934
	CVertexBuffer * billboardVertices; // never created here
	struct FlareQuadVertex * billboardQuads; // quads written by WriteQuad
	BOOL               filesPending; // 0x940
	Progress *   sunModel;    // drawn by DrawSunModel; never created here

	CLensFlare(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD stageId,
	             int settingsIndex, D3DVECTOR * sunPosition, DWORD layers, BOOL fixedView);
	virtual ~CLensFlare();

	void UpdateFade();
	void Normalize(D3DVECTOR * v);
	void QueueSunQueries();
	BOOL IsOccluded();
	void ComputeFlareColours(D3DCOLOR * out1, D3DCOLOR * out2);
	void DrawPoint(int index, D3DVECTOR * position, D3DCOLOR colour, float size, DWORD angle);
	void WriteQuad(int index, D3DVECTOR * position, D3DCOLOR colour, float size, float * axes);
	void DrawPointSprites();
	void DrawBillboardQuads();
	void DrawSunModel();
	void DrawElements();
	void UpdateSunPosition();
	int  UpdateVisibility();

	virtual void Exec0Default();          // 0x000465B0
	virtual void Exec1Default();          // 0x00046630
	virtual void DrawListDefault(unsigned); // 0x00045DC0
	virtual void Exec0Event();            // inline, folded into 0x000AECC0
	virtual void Exec1Event();            // 0x00045DB0
	virtual void DrawListEvent(unsigned); // 0x00045FB0
	virtual void Exec1FreezeCam();        // inline, folded into 0x000AEE80
	virtual void DrawListFreezeCam(unsigned);      // inline, 0x000461A0
	virtual void Exec1UncoveredPause();   // inline, folded into 0x000AEE80
	virtual void DrawListUncoveredPause(unsigned); // inline, folded into 0x000461A0
};

#include "../Event/EventChild1Child.hpp"


#include "../../MUSASHI/CBufferEntryList.hpp"

// Element of a Progress mesh (0x20 bytes)
struct ProgressMeshPart {
	DWORD  triangles;   // 0x00, primitives drawn from the part
	DWORD  firstIndex;   // 0x04, first index of the part
	DWORD  vertexStart_MAYBE;
	DWORD  partTextureIndex;   // 0x0C, entry of the partTextures list (GetPartTexture)
	int    texture;  // 0x10, -1 for none
	DWORD  unused_0x14;
	DWORD  unused_0x18;
	void * partSphere;   // 0x1C, four floats (a sphere) or NULL
};

// One matrix of Progress::matrices
struct ProgressMatrix {
	float m[16];
};

// A Progress mesh (0x6C bytes), built from a ProgressNode
struct ProgressMesh {
	BufferEntry *      entry; // the device's entry; non-NULL: the mesh is drawn (DrawMeshTreeAtKeys); a skin's list keeps its MeshEntry here
	BufferEntry *      colouredEntry; // the second buffer (MakeColouredEntry)
	DWORD                  matrix;   // 0x08, index in the node tree: the mesh's slot in Progress::matrices
	ProgressMeshPart * parts;    // 0x0C
	UINT                   partCount; // 0x10
	ProgressMatrix     nodeMatrix; // the node's 0x20
	D3DVECTOR4             sphere; // the node's 0x10, a bounding sphere
	ProgressMesh *     child;    // 0x64, first child
	ProgressMesh *     sibling;  // 0x68, next sibling
};

#include "../../MUSASHI/MeshDescription.hpp"

// A node of the model file a Progress is created from (0x80 bytes); nodes
// form a tree through 0x60 and 0x64 and are stored in an array
struct ProgressNode {
	MeshDescription *    model;        // 0x00
	BYTE *                 textures;     // 0x04, 0x14 bytes each
	DWORD                  unused_0x08;
	DWORD                  partTextureIndex;
	D3DVECTOR4             sphere;
	ProgressMatrix     matrix;
	ProgressNode *     child;     // first child
	ProgressNode *     sibling;     // next sibling
	DWORD                  unused_0x68;
	UINT                   textureCount; // 0x6C
	ProgressMeshPart * parts;        // 0x70
	UINT                   partCount;    // 0x74
	DWORD                  pad_0x78[2];
};

// Pairs staged in g_scratchPad while a Progress is created: a texture of
// the model and its key from CreateGLHandle
struct ProgressTextureKey {
	BYTE * texture;
	DWORD  key;
};


// The shaders of CMusashi
#include "../../MUSASHI/CVertexShader.hpp"
#include "../../MUSASHI/CPixelShader.hpp"
#include "../Mission/Progress.hpp"

// Only what this object reads of CMission. The partial CMission of
// CMission.hpp declares other fields; both must move to a shared header.
// Layout: stand-in (a view of CMission padded up to the one member read)
struct CMissionStage : CActBase {
	BYTE  pad_0x44[0x104C - 0x44];
	DWORD stageId; // 0x104C: major stage number in the high word, minor in the low word
};

#endif
