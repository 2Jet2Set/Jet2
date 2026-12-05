/* JSRF Decompilation: JSRF/Menu/CVersusTagCamera.hpp
Declarations for the objects at 0x00135130-0x001362FF (CVersusTagCamera.cpp) and 0x00136300-0x0013738F
(VersusTagDraw.cpp): the data that the reading of the custom tags from the memory units and the hard
disk and the drawing of the tag pages use. The classes CVersusTagSelect and CVersusTagCamera are in
VersusTagSelectStart.hpp.
*/

#ifndef CVERSUSTAGCAMERA_HPP
#define CVERSUSTAGCAMERA_HPP

#include "VersusTagSelectStart.hpp"   // CVersusTagSelect
#include "../Files/SaveData.hpp"
#include "../Core/CBatchBuffer.hpp"   // g_textureOps
#include "../Mission/RacePathManager.hpp"   // g_texIndexPerStage, rint
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>
#include "../Graffiti/Graffiti.hpp"   // the surfaces, quads and tags of the graffiti code

// The header of the save that was read last: the size of the tag, then 'JSRF' (0x10 bytes)
extern DWORD g_vsTagHeader[4];
// The pixels of the tag that was read last
extern BYTE g_tagPixels[];
// The file name of the save inside the save game, and the sizes of the pixel data by tag size
extern char * g_versusSaveFileName;
extern UINT g_tagPixelBytes[];
// The save file of the tags: its name, and a handle while it is open
struct TagSaveFile_MAYBE {
	char * name;
	DWORD  spare_MAYBE;
	HANDLE handle;
};

// The dimensions of the picture of a tag by size (the width in pixels, then the height) and the width of the
// surface it is copied into
struct TagDimensions { UINT cols; UINT rows; };
extern TagDimensions g_tagDimensions[];
extern UINT g_tagSurfaceWidths[];

// The surfaces of the tags by slot (5), then by size (5)
extern CSurfaceBase * g_tagSurfaces[];

// A vertex buffer of quads that the graphics device makes (CDrawFactory slot 0x24)

// The quads of the pages, one per player and size (4 x 5) in two layers, one per player and one each of the
// background and the title; g_tagTextureKeys are the texture keys of the surfaces g_tagSurfaces
extern CQuadBatch * g_tagQuads[20];
extern CQuadBatch * g_barQuads[20];
extern CQuadBatch * g_playerBarQuads[4];
extern CQuadBatch * g_backgroundQuad;
extern CQuadBatch * g_titleFrameQuad;
extern UINT g_tagTextureKeys[20];
extern UINT g_tagTextureSizes[5];

// A rectangle of the page by size: the corners (0x10 bytes)
struct VsRect { float x0; float y0; float x1; float y1; };
extern VsRect g_vsTagRects[5];
struct VsPoint { float x; float y; };
struct VsSize4 { float w; float h; float uw; float uh; };
extern VsPoint g_tagPagePositions[5];      // the position of the tag of each size on the page
extern VsSize4 g_tagQuadSizes[5];      // its size and the size of its picture
extern VsPoint g_tagPictureStarts[5];      // where the tags of a size start in the picture of the tags
extern VsPoint g_tagPictureSteps[5];      // and the step to the next tag
extern GraffitiVertex g_tagVertices[4][5][4];   // the quads of the tags, drawn through g_tagQuads
extern VsRect g_playerBarRects[3];            // the rectangles of the bar of a player by state
extern GraffitiVertex g_playerBarVertices[2];   // the bar of a player, drawn through g_playerBarQuads
extern GraffitiVertex g_backgroundVertices[2];   // the background of the page, drawn through g_backgroundQuad
extern GraffitiVertex g_titleFrameVertices[4];   // the frame of the title, drawn through g_titleFrameQuad
extern GraffitiVertex g_barVertices[2];   // the vertices of a bar of the page, drawn through g_barQuads

// The table of the memory unit ports and slots by number (0-7)
struct MemoryUnitPort { DWORD port; DWORD slot; };
extern MemoryUnitPort g_memoryUnitPorts[8];

// The buffer that SavePicks allocates and frees again
extern void * g_pickBuffer_MAYBE;


#endif
