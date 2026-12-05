/* JSRF Decompilation: JSRF/Graffiti/GraffitiTagEdit.hpp
Declarations for the object at 0x00122240 (see GraffitiTagEdit.cpp): members of the graffiti
menu CGraffitiMenu (the action eACTID_GRAFFITIMENU) that edit a custom tag, made of 15 parts
per layer and five layers, and the action of the graffiti editor (vtable 0x001DA2C0) whose
constructor, destructor and members follow. CGraffitiMenu and CGraffitiEditor are declared in
GraffitiMenu.hpp (shared with the object of CGraffitiMenu's constructor).
*/

#ifndef GRAFFITITAGEDIT_HPP
#define GRAFFITITAGEDIT_HPP

#include "GraffitiMenu.hpp"   // CGraffitiMenu, CGraffitiEditor, GraffitiPart, Progress, drawTextEx

// Per variant and part: the two dwords of a fresh part
extern float g_partPositions[][15][2];
// Per variant: the scale of a fresh part
extern float g_partScales[];

// A saved layer (SaveLayer, RestoreLayer): its 15 parts and its pen
extern GraffitiPart g_savedParts[15];
extern GraffitiPen  g_savedPen;
// Per glyph: the texture offsets of its cell
extern float g_glyphCells[][2];
// The texture matrix of stage 0 for the glyph (the offsets go to [2] and [5])
extern float g_glyphTextureMatrix[];

// Per pen size (GraffitiPen::size): the first value of the graphics slot 0x7C and the
// height of the parts
extern DWORD g_sizeProjectionAngles[];
extern float g_sizeDepths[];

// The length of the vector (a, b)
float Hypot(float a, float b);
float __fastcall Sin(int x);
float __fastcall Cos(int x);

// The key of the keyboard under the cursor, by (keyboardPage, keyboardRow, keyboardColumn); the keys
// (16 bytes each, the model index first)
extern int g_keyboardLayout[][4][18];
extern int g_keyCodes[][4];

// The glyphs that take a style (+0x04): 1 for 0x29-0x37, 1 or 2 for 0x3D-0x41
inline BOOL GraffitiPartTakesStyle(int id, int style) {
	return (style == 1 && ((id >= 0x29 && id <= 0x2D) || (id >= 0x2E && id <= 0x32) || (id >= 0x33 && id <= 0x37))) ||
		(id >= 0x3D && id <= 0x41);
}

// The blink of the cursor: its level (0x60 to 0xFF), the direction, a frame counter (0 to 0x3F)
extern UINT g_cursorBlinkLevel;
extern int  g_cursorBlinkFalling;
extern BYTE g_cursorBlinkFrame;
// Per variant: the model shown when all parts of the second kind are selected
extern int  g_allPartsModels[];

// The buffers of the graffiti editor (0x001244E0)
extern WORD * g_tagBufferSS;
extern WORD * g_tagBufferS;
extern WORD * g_tagBufferM;
extern WORD * g_tagBufferL;
extern WORD * g_tagBufferXL;

// The kind of a glyph id: 0 for 0x00-0x23, 1 for 0x24-0x5D, 2 for 0x5E-0x83, -1 otherwise.
// The two first kinds take a colour (+0x06).
inline int GraffitiPartKind(int id) {
	if (id < 0x84 && id >= 0) {
		if (id >= 0x5E) {
			return 2;
		}
		return id >= 0x24;
	}
	return -1;
}

#include "../Mission/CProgress.hpp"
extern CProgress * g_lpProgress;

// Tag names by language (char *[140])
extern char * tagNames_ja[140];
extern char * tagNames_en[140];
// Texts of the editor by language: [7] and [8] are the messages of the saving states
extern char ** g_pageCaptionRows[6];
// The default tag of each size by player (the first player's are 0, 0x1C, 0x38, 0x54, 0x70)
extern int g_defaultTags[4][5];
// The sizes of the five tag files and of the buffers g_tagBufferSS to g_tagBufferXL
extern DWORD g_tagBufferSizes[5];
// The five tag files (0x30 bytes each; only the path is used here)
struct GraffitiTagFile {
	char * path;
	DWORD  pad_0x04[11];
};
extern GraffitiTagFile g_tagFiles[5];
// The first lines of the help text by language (graffitiMenuStrings + 0x90)
extern char ** g_backHintTexts[];

// The texture matrix of stage 0 for the tag pages (the offsets go to [2] and [5]) and the
// offsets of each tag size
extern float g_tagTextureMatrix[6];
extern float g_tagTextureOffsets[5][2];
// The positions of the cursor on the cells of a custom tag page and of a tag size page
extern float g_cursorCellOffsets_MAYBE[28][2];
extern float g_gridCellOffsets_MAYBE[28][2];

#endif
