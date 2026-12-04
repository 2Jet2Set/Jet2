/* JSRF Decompilation: JSRF/Graffiti/GraffitiMenuPictures.hpp
Declarations for the object at 0x00120420 (see GraffitiMenuPictures.cpp): members of CGraffitiMenu (the
object with the id eACTID_GRAFFITIMENU) and the small action
CGraffitiTagBoard (vtable 0x001D9118, its constructor and destructor) that prepares them.
*/

#ifndef GRAFFITIMENUPICTURES_HPP
#define GRAFFITIMENUPICTURES_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Mission/RacePathManager.hpp" // g_lighting, g_alphaBlendEnabled, g_texIndexPerStage, rint (Progress)
#include "../Core/CBatchBuffer.hpp" // g_textureOps
#include "../../MUSASHI/MMatrix.hpp"
#include "../Menu/CharacterGridMenu.hpp" // CCharacterGrid::PlayMenuSound (plays a sound)
#include "Graffiti.hpp"   // the surfaces, quads and tags of the graffiti code

// The vertex buffers of the quads (Graffiti.hpp)
extern CQuadBatch * g_rowQuads[5];
extern CQuadBatch * g_extraQuad_MAYBE;
extern CQuadBatch * g_textQuad;
extern DWORD * g_savedPixels;   // a copy of the pixels of surfaceC, 0x100000 bytes
extern WORD * g_savedPalette;    // 0x2000 bytes
extern WORD * g_savedPicture;    // 0x80000 bytes
extern UINT g_picturePixelCounts[];    // the pixels (dwords) of the picture by size index

struct GraffitiSize { int w; int h; };
struct GraffitiPlace { float x; float y; float scale; };
struct GraffitiPixels { UINT pitch; UINT cols; UINT rows; UINT step; };
extern GraffitiVertex g_rowVertices[4];   // the quad of the row, drawn through g_rowQuads
extern GraffitiVertex g_textVertices[4];   // the quad of the text, drawn through g_textQuad
extern GraffitiSize  g_tagPictureSizes[];     // by size index: size of the picture
extern GraffitiPos   g_picturePositions[];     // position
extern GraffitiPlace g_rowPlaces[];
extern float g_textQuadWidths[];
extern float g_textQuadHeights[];
extern float g_textQuadTexWidths[];
extern float g_textQuadTexHeights[];
extern GraffitiSize  g_renderSizes[];
extern GraffitiPixels g_pictureSampling[];
extern GraffitiSize  g_filePictureSizes[];

#include "CGraffitiMenu.hpp"

// The graffiti editor action (vtable 0x001DA2C0, GraffitiTagEdit.hpp), the object eACTID 0x1DE3
#include "CGraffitiEditor.hpp"

// The shared empty body 0x00011C90, called with the menu in ecx
// Layout: stand-in (a made-up function standing for a folded empty body)
namespace LTCG {
	void __fastcall Nop0Arg(void * unused);
}

void SetFadeEndColour(DWORD packed, float fSpeed);
int  getSomeUnknownAllocated_0x6Field();
void drawTextEx(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);
// Per language: two strings of the small action CGraffitiTagBoard
extern char ** g_tagBoardHints[];
// Per language: the strings of the tag board
extern char ** g_backHintTexts[];

#include "CGraffitiTagBoard.hpp"

#endif
