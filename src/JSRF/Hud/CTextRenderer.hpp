#ifndef CTEXTRENDERER_HPP
#define CTEXTRENDERER_HPP

#include "../Event/Action.hpp"
#include <xtl.h>

// The two font sheets, at 0x001F8B20. Glyph n is on page n / perPage, row (n % perPage) / cols, column (n % perPage)
// % cols.
struct FontSheet {
	int   pages;        // 0x00, one file each (eFILETYPE_FONT)
	int   firstFile;    // 0x04
	float textureWidth; // 0x08, in pixels
	int   perPage;      // 0x0C
	float cellWidth;    // 0x10
	float cellHeight;   // 0x14
	int   cols;         // 0x18
	int   rows;         // 0x1C
	float du;           // 0x20, width of a cell in the texture
	float dv;           // 0x24
};
extern FontSheet g_fontSheets[2];

// Lower bounds of five Shift-JIS ranges, then the offsets of ASCII [5] and half-width [6] (0x001F8B70).
// g_glyphRangeStart has the first glyph of each range (0x001F8B80).
extern WORD g_codeRangeBounds[8];
extern int  g_glyphRangeStart[7];

// Shift-JIS code of each glyph (0x001F7088) and the Latin glyph widths (0x001F8640)
struct FontCode {
	WORD code;
	WORD glyph;
};
extern FontCode g_fontCodes[1390];
struct FontWidth {
	WORD  code;
	WORD  glyph;     // 1-based cell in the sheet
	short offset;    // -1 when the glyph fills the cell
	short width;
};
enum { LATIN_WIDTHS = 0xA5 };   // 0x9C, five from the European game, four PlayStation buttons
extern FontWidth g_latinWidths[LATIN_WIDTHS];

// A glyph waiting to be drawn
struct TextGlyph {
	int      sheet;        // 0 Japanese, 1 Latin
	int      page;
	float    x;
	float    y;
	float    width;
	float    height;
	float    u0;
	float    v0;
	float    u1;
	float    v1;
	float    z;
	D3DCOLOR colour;
};

// Glyphs per page. The original's 320 are too few for the pause screen's settings (Menu/PauseSettings.cpp).
enum { TEXT_PAGE_GLYPHS = 1024 };
struct TextBuffer {
	int           count[5];
	int           texture[5];     // texture index of each page
	TextGlyph glyphs[5][TEXT_PAGE_GLYPHS];
};

// Quad vertex, same layout as MenuVertex (CharacterGridMenu.hpp)
struct TextVertex {
	float    x;
	float    y;
	D3DCOLOR colour;
	DWORD    specular;
	float    u;
	float    v;
};

#include "../../MUSASHI/CQuadBatch.hpp"

struct CTextRenderer : CActBase {
	// The colours that a code in a text sets (SetTextColour)
	enum {
		COLOUR_BLACK,
		COLOUR_WHITE,
		COLOUR_RED,
		COLOUR_GREEN,
		COLOUR_BLUE,
		COLOUR_YELLOW,
		COLOUR_MAGENTA,
		COLOUR_CYAN
	};

	CQuadBatch *  quad;           // 0x44
	TextBuffer  buffers[2][2];  // 0x48, by strIndex and sheet
	int             unused_0x4B0E8[2];
	float           z[2];           // 0x4B0F0
	D3DCOLOR        colours[2];     // 0x4B0F8
	float           scales[2][2];   // 0x4B100
	float           positions[2][2];// 0x4B110
	float           xStart[2];      // 0x4B120, where '$n' returns to
	int             alphas[2];      // 0x4B128
	int             strIndex;       // 0x4B130, 0 for drawText, 1 for drawTextNow

	CTextRenderer(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x0003C150
	virtual ~CTextRenderer();                                      // 0x0003C2B0
	virtual void DrawListDefault(unsigned drawPass);                // 0x0003C310

	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent          (unsigned drawPass) { DrawListDefault(drawPass); }
	void DrawListCoveredPause   (unsigned drawPass) { DrawListDefault(drawPass); }
	void DrawListFreezeCam      (unsigned drawPass) { DrawListDefault(drawPass); }
	void DrawListUncoveredPause (unsigned drawPass) { DrawListDefault(drawPass); }

	int   CodeRange(WORD code);
	int   FindGlyphInRange(int kind, WORD code);
	int   FindKanjiGlyph(WORD code);
	int   FindLatinGlyph(int hint, WORD code);
	void  SetTextColour(int colour);
	void  AddJapaneseGlyph(WORD code);
	float AddLatinGlyph(WORD c);
	int   DrawMissingSouls(char * str);
	void  LayOut(char * str);
	void  DrawText(float x, float y, float depth, D3DCOLOR colour, float scaleX, float scaleY, char * str);
	void  DrawTextNow(float x, float y, float depth, D3DCOLOR colour, float scaleX, float scaleY, char * str);
	float LatinWidth(WORD c);
	void  FillGlyph(char * str, TextGlyph * out);
	float StringWidth(float scaleFactor, char * text);
};

// Positions are in 640x480 pixels
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);
void drawTextNow(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);
void FillTextGlyph(char * str, struct TextGlyph * out);
float TextStringWidth(float scaleFactor, char * text);

#endif
