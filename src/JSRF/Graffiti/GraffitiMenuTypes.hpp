/* JSRF Decompilation: JSRF/Graffiti/GraffitiMenuTypes.hpp
Declarations for the objects of the graffiti menu between 0x00127E60 and 0x001346EF (see the unit
headers of GraffitiMenuTypes.cpp, ColourPicker.cpp, GraffitiTagSave.cpp, GraffitiMenuEditor.cpp and
GraffitiMenuPages.cpp): the page
CGraffitiTagSelect (vtable 0x001DA350, 0x130 bytes, eACTID 0x1DE4) that takes over the tag selection,
and the members of the graffiti menu CGraffitiMenu (the action eACTID_GRAFFITIMENU) around it: the
scene of the menu, the colour picker, the tag saves on the hard disk, the tag editor and the message
boxes.

CGraffitiMenu is spelled out here by offset, as far as these objects use it. The view of the object
0x00126AC0 (GraffitiMenu.hpp) has the members that only the menu itself uses; the two views agree
on the offsets, and this one has the names and types these objects need (some fields that
GraffitiMenu.hpp keeps as DWORD are floats or counters here).
*/

#ifndef GRAFFITIMENUTYPES_HPP
#define GRAFFITIMENUTYPES_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"
#include "../Menu/CharacterGridMenu.hpp"   // CCharacterGrid::PlayMenuSound (plays a sound), CTrtSoundXbox, drawTextEx
#include "../Effect/CLensFlare.hpp"   // Progress, LightStack
#include "../Mission/RacePathManager.hpp"   // g_lighting, g_alphaBlendEnabled, g_texIndexPerStage, rint
#include "../Core/CBatchBuffer.hpp"   // g_textureOps
#include "GraffitiCamera.hpp"   // CGraffitiCamera (the camera of the menu scene)
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>
#include "../Event/CFadeManager.hpp"
#include "Graffiti.hpp"   // the surfaces, quads and tags of the graffiti code
#include "../Hud/Timer.hpp"

// ---------------------------------------------------------------------------------------------
// Runtime and XAPI

void SetFadeEndColour(DWORD packed, float fSpeed);
float TextStringWidth(float scale, char * text);

// The menu plays its sounds through CCharacterGrid::PlayMenuSound
// Layout: stand-in (the menu cast to CCharacterGrid, a class it is not, for its sound)
#define SOUND(menu) ((CCharacterGrid *)(menu))
UINT Random();

// Layout: stand-in (a made-up function standing for a folded empty body)
namespace LTCG {
	void __fastcall Nop0Arg(void * unused);
}

// ---------------------------------------------------------------------------------------------
// Graphics

// What the lock of a surface (Graffiti.hpp) hands back
// Layout: stand-in (a second layout of TextureDesc, cast to it where it is passed)
struct SurfaceLock {
	void * pixels;
	UINT   pitch;
	UINT   format;
	UINT   flags_MAYBE;
};

// The vertex buffers of quads that g_drawFactory makes with its slot at 0x24 (Graffiti.hpp)

// The quads of the frame of a page with the buffer that draws them (the vertex buffer of the colour
// picker's cursor), and the surface the colour picker is drawn into (0x00258FA8-0x002590D3)
// Layout: stand-in (the colour picker's globals gathered in one struct with an unused word, for their order in .bss)
struct ColourPickerQuads {
	GraffitiVertex a[4];            // 0x00
	CSurfaceBase * surface;      // 0x60
	GraffitiVertex b[4];            // 0x64
	DWORD unused_0xC4;
	GraffitiVertex c[4];            // 0xC8
	CQuadBatch * quads;          // 0x128
};
extern ColourPickerQuads g_colourPicker;

// The quad buffers of the editor: one per size index, the frame of the picture, the picture, the cursor,
// the grain (0x25C300-0x25C320)
extern CQuadBatch * g_sizeQuads[5];
extern CQuadBatch * g_editorPictureQuads;
extern CQuadBatch * g_spareQuads_MAYBE;
extern CQuadBatch * g_brushCursorQuads;
extern CQuadBatch * g_menuQuads;

// ---------------------------------------------------------------------------------------------
// Tables

// Names of the texts by language: sets of six pointers (graffitiMenuStrings,
// 0x00227B18, is the first)
extern char ** graffitiMenuStrings[6];
extern char ** g_okHintTexts[6];
extern char ** g_backHintTexts[6];   // the lines of the text on the first page; the hints
extern char ** g_saveHintTexts[];    // the hints at the bottom
extern char ** g_entryHintTexts[6];
extern char ** g_eraseWarningTexts[6];
extern char ** g_screenDescriptions[];    // the lines of the pages
// The request to reconnect the controller, by language and port (0x0022C6CC, VersusTagSelectStart's data)
extern char ** reconnectController[6];
extern UINT g_activeController_MAYBE;

// The digits ("0" to "9") and the names of the kinds of tag, as drawTextEx takes them
extern char * g_digitStrings[10];
extern char * g_tagSizeNames[];
extern char * g_bigDigitStrings[10];   // the digits again, for the big numbers

// The tables of the menu pages, by index of an entry
extern int g_mainEntryScreens[];
// The scene of the picture of a size: where the models look (x, y) and how far they are (size)
struct SceneRange {
	float x;
	float y;
	float size;
};
extern SceneRange g_sceneRanges[];   // by tag size (sizeIndex) * 5 + variant
extern float g_partsRangeSizes[];      // by variant
extern int g_wallByVariant[];        // by variant: the flag of wallShown (menu+0x31E2) to set
extern float g_keyboardPage0Transform[];      // three colours: the tints of the items (all, then the first 60 for the states 1 and others)
extern float g_keyboardPage1Transform[];
extern float g_keyboardPage2Transform[];
extern BYTE g_screenHasText[];       // per entry, whether the page shows a line of text for it

extern UINT  g_pulseAlpha;   // the alpha of the pulse, 0x60 to 0xFF

// The pulse of the highlighted wall: 0.5 when the menu opens, then down by 1/60 a frame
// (Exec0Default); g_wallTintRate is its rate
extern float g_wallTintRate;
extern float g_wallPopTime;
// The tint of the highlighted wall, 0 to 1
extern float g_wallTint;

extern BYTE g_pickerCursorMask[];   // 10 by 10: the shape of the picker cursor
extern BYTE g_pickerFrameMask[];   // 20 by 20: the frame of the picker
extern BYTE g_pickerColours[];   // the colours of the picker, three bytes each (red, green, blue)
// The bitmaps of the tools (24 by 24 bytes each, nonzero is set): the first set, and the second, used by
// the brush (also the five glyphs of the picker, 24 by 120)
extern BYTE g_brushOutlines[][24];
extern BYTE g_brushShapes[][24];

// Tables of the scene, by the variant of the menu (the tag size) and by the page
extern BYTE g_cameraFollowsBrush[][5];   // whether the page of the menu has a selection box to centre on
struct PictureScale { float x; float y; };
extern PictureScale g_pictureScales[5];
extern float g_stampTexTransform[7];    // the transform of the spray can model; two of its terms are set per stamp
#define g_stampU g_stampTexTransform[2]
#define g_stampV g_stampTexTransform[5]
struct StampOffset { float u; float v; };
extern StampOffset g_stampOffsets[];

// The frame of the picture of a tag by size index * 5 + variant (0x2C bytes); g_pictureSizes is the same
// table from its width
struct PictureFrame {
	float left;        // 0x00
	float top;         // 0x04
	UINT  pitch;       // 0x08, the pixels in a row of the texture
	float u0;          // 0x0C
	float v0;          // 0x10
	float u1;          // 0x14, the part of the texture the picture covers
	float v1;          // 0x18
	float unused_0x1C;
	float unused_0x20;
	float width;       // 0x24, also the right edge
	float height;      // 0x28, also the bottom edge
};
extern PictureFrame g_pictureFrames[15];
// The size of the picture of each variant of the menu (0x2C bytes each)
struct PictureSize {
	float width;     // 0x00
	float height;    // 0x04
	BYTE  pad_0x08[0x2C - 0x08];
};
// Layout: stand-in (a padded view cast over g_pictureFrames from its width member)
#define g_pictureSizes ((PictureSize *)&g_pictureFrames[0].width)

// The texture rectangle of a size, by variant (0x10 bytes)
struct MenuQuadUV {
	float u0;
	float v0;
	float u1;
	float v1;
};
extern MenuQuadUV g_menuQuadUVs[];
// The texture coordinates of the four corners of a size index's quad (0x20 bytes)
struct SizeQuadUV {
	float c[8];
};
extern SizeQuadUV g_sizeQuadUVs[];
extern GraffitiPos g_picturePositions[5];
extern GraffitiVertex g_sizeQuadVertices[5][4]; // the quads, drawn through g_sizeQuads

// By tool and by size index: the brush radius, its reach and its scale
extern float g_brushReach[5];
extern float g_sizeScales[3];
extern float g_brushMinOffset[5];
// By tool: the mask of the spread of the grains, the pause between two grains and their speed; and the spread
extern UINT  g_grainScatterMasks[5];
extern UINT  g_grainDelays[5];
extern float g_grainSpeeds[5];
extern float g_grainScatterEven[16];
extern float g_grainScatterOdd[16];
// The bitmap of the stamp cursor (32 by 32 bytes), and the sizes of the cursor by tool and by size index
extern BYTE g_stampCursorShape[32][32];
extern float g_cursorReach[5];
extern float g_cursorSizeScales[3];
extern float g_cursorMinOffset[5];
extern float g_stampCursorReach;
extern float g_stampCursorMinOffset;
// The bits of a stamp (32 by 32), by stamp: one dword a row, the high bit is the left pixel
extern UINT g_stampBitmaps[64][32];
// The stamp shown, one dword a pixel (0 or 1)
extern UINT g_stampPixels[32 * 32];

// The per size tables of a tag (five sizes)
extern UINT g_pictureCounts[5];   // the number of pixels of the picture
extern UINT g_paletteCounts[5];   // the number of pixels of the smaller palette
extern UINT g_compressedDwords[5];   // the number of dwords of the compressed picture
struct TagExtent {
	UINT columns;   // the tiles of the picture in the texture of the menu
	UINT rows;
	UINT pitch;     // the width of the picture in pixels
};
extern TagExtent g_pictureExtents[5];
extern UINT g_picturePixels[5];   // the number of pixels of the picture (the 32 bit copy)
extern UINT g_pictureBytes[5];   // the size of the buffer of the 32 bit pixels
struct TagTiles {
	UINT columns;   // the picture in tiles of 128 by 128 pixels
	UINT rows;
};
extern TagTiles g_tileGrids[5];
extern UINT g_pictureWidths[5];   // the width of the picture in pixels
extern UINT g_bufferSizes[5][4]; // the sizes of the four buffers of a tag save, by size
extern char * tagSaveImagePaths[5];   // the image of each tag size
extern char * g_saveImageName;   // the name of the file of the image copied beside the save
extern char * g_graffitiSaveFileName;   // the name of the file of the save

// The buffers of a tag: the pixels, the palette and the picture in 16 bits (565, 0xC618 is clear), and the
// buffers of a save of it
extern DWORD * g_savedPixels;   // a copy of the pixels of the picture
extern WORD * g_savedPalette;    // the palette
extern WORD * g_savedPicture;    // the picture in 16 bits
extern WORD   g_palette[];
extern BYTE   g_tagHeader[16];   // the header of the save: the size, then 'JSRF'
extern WCHAR  g_saveGameName[];     // the name of the save game, GRAFFITInnn
extern WORD * g_picture16;
extern DWORD * g_picture32;
extern WORD * g_tagBufferSS;   // the buffers of the graffiti editor that the picture of the tag goes to, by size
extern WORD * g_tagBufferS;
extern WORD * g_tagBufferM;
extern WORD * g_tagBufferL;
extern WORD * g_tagBufferXL;

// ---------------------------------------------------------------------------------------------
// The graffiti menu

#include "CGraffitiMenu.hpp"

// The graffiti editor (eACTID 0x1DE3, vtable 0x001DA2C0, 0xFC bytes; GraffitiTagEdit), as far as these
// objects use it
#include "CGraffitiEditor.hpp"

#include "CGraffitiTagSelect.hpp"

void PictureThread();
DWORD __stdcall ScanThread(void * unused);

#endif
