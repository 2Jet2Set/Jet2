/* JSRF Decompilation: JSRF/TextGlyphs.cpp
The rest of the CTextRenderer code, 0x0003D370-0x0003D78F. It is another object than CTextRenderer.cpp, although the class is the
same: FillGlyph treats CodeRange and FindGlyphAbove as unknown functions that clobber ecx and edx, where AddJapaneseGlyph in
the first object relies on what they preserve. VC7 only knows a callee's register use within one object. The cut is somewhere in
0x0003CE10-0x0003D370: every position there matches, and it is put at the latest, so the functions from 0x0003CE10 up may belong here.
0x0003D790 stores the vtable 0x001CA490 (the next class, CGizaProgress_MAYBE), so the last function here is TextStringWidth
(0x0003D750-0x0003D785).
*/

#include <stdlib.h>
#include "CTextRenderer.hpp"
#include "SaveData.hpp"

extern int g_texIndexPerStage[4];
extern BOOL g_alphaBlendEnabled;
void WriteDigits(UINT value, UINT digits, int * out, int fill);

// Address: 0x0003D370
// Status: matching
// Fills a glyph record (no position) for the first character of a string.
// `WORD c = *str++; c &= 0xFF;` gives the original's movsx/and; no width local in the proportional branch. The second byte is
// `*str & 0xFF`: that gives movzx cx and mov ch, al, where (BYTE)*str gives xor, mov dh, mov dl.
void CTextRenderer::FillGlyph(char * str, TextGlyph * out) {
	if (*str == 0) {
		return;
	}
	WORD c = *str++;
	c &= 0xFF;
	if (c < 0x80) {
		int cell = c - g_codeRangeBounds[5];
		int entry = this->FindLatinGlyph(cell, c);
		int page = 0;
		int row;
		int col;
		if (entry != -1) {
			int glyph = g_latinWidths[entry].glyph - 1;
			page = glyph / g_fontSheets[1].perPage;
			cell = glyph % g_fontSheets[1].perPage;
			row = cell / g_fontSheets[1].cols;
			col = cell % g_fontSheets[1].cols;
		}
		if (page >= g_fontSheets[1].pages) {
			cell = -1;
			page = 0;
		}
		out->page = page;
		out->sheet = 1;
		if (cell != -1) {
			short offset = g_latinWidths[entry].offset;
			if (offset == -1) {
				out->width = g_fontSheets[1].cellWidth * 0.76f;
				out->u0 = col * g_fontSheets[1].du;
				out->u1 = out->u0 + g_fontSheets[1].du;
			} else {
				float scale = 1.0f / g_fontSheets[1].textureWidth;
				float u0 = offset * scale;
				float u1 = g_latinWidths[entry].width * scale;
				out->width = g_latinWidths[entry].width * this->scales[this->strIndex][0] * 0.76f;
				out->u0 = u0;
				out->u1 = u1 + u0;
			}
			out->height = g_fontSheets[1].cellHeight * 0.76f;
			out->v0 = row * g_fontSheets[1].dv;
			out->v1 = out->v0 + g_fontSheets[1].dv;
		} else {
			out->width = g_fontSheets[1].cellWidth * 0.76f;
			out->height = g_fontSheets[1].cellHeight * 0.76f;
			out->u0 = 0;
			out->u1 = 0;
			out->v0 = 1.0f;
			out->v1 = 1.0f;
		}
	} else {
		WORD code = *str & 0xFF | c << 8;
		int range = CodeRange(code);
		int glyph;
		if (range == 4) {
			glyph = FindGlyphAbove(code);
		} else if (range == -1) {
			glyph = -1;
		} else {
			glyph = this->FindGlyphInRange(range, code);
		}
		int page = 0;
		int row;
		int col;
		if (glyph != -1) {
			page = glyph / g_fontSheets[0].perPage;
			glyph = glyph % g_fontSheets[0].perPage;
			row = glyph / g_fontSheets[0].cols;
			col = glyph % g_fontSheets[0].cols;
		}
		if (page >= g_fontSheets[0].pages) {
			glyph = -1;
			page = 0;
		}
		out->width = g_fontSheets[0].cellWidth;
		out->height = g_fontSheets[0].cellHeight;
		out->page = page;
		out->sheet = 0;
		if (glyph != -1) {
			out->u0 = col * g_fontSheets[0].du;
			out->v0 = row * g_fontSheets[0].dv;
			out->u1 = g_fontSheets[0].du + out->u0;
			out->v1 = g_fontSheets[0].dv + out->v0;
		} else {
			out->v0 = 0;
			out->u1 = 1.0f;
			out->u0 = 0;
			out->v1 = 1.0f;
		}
	}
}

// Address: 0x0003D5D0
// Status: matching
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {
	CTextRenderer * text = (CTextRenderer *)g_lpActMan->GetAction(eACTID_TEXTRENDERER);
	if (text != NULL) {
		text->DrawText(x, y, z, colour, scaleX, scaleY, str);
	}
}

// Address: 0x0003D610
// Status: matching
void drawTextEx(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str) {
	CTextRenderer * text = (CTextRenderer *)g_lpActMan->GetAction(eACTID_TEXTRENDERER);
	if (text != NULL) {
		text->DrawTextEx(x, y, z, colour, scaleX, scaleY, str);
	}
}

// Address: 0x0003D650
// Status: matching
void FillTextGlyph(char * str, TextGlyph * out) {
	CTextRenderer * text = (CTextRenderer *)g_lpActMan->GetAction(eACTID_TEXTRENDERER);
	if (text != NULL) {
		text->FillGlyph(str, out);
	}
}

// Address: 0x0003D680
// Status: matching
// Width of a string at a scale: the Latin characters add their width less the overlap,
// the Shift-JIS pairs one cell less two, '$c' codes are skipped.
// LatinWidth takes a WORD (the original pushes the code without a movzx). Spelling: width declared first (its zero store comes first), the
// result computed before the scales are restored, `c &= 0xFF` as in LayOut and a
// char local for the code after '$' (al, not dl).
float CTextRenderer::StringWidth(float scaleFactor, char * text) {
	float width = 0.0f;
	float scaleX = this->scales[0][0];
	float scaleY = this->scales[0][1];
	this->scales[0][0] = 1.0f;
	this->scales[0][1] = 1.0f;
	while (*text != 0) {
		WORD c = *text++;
		c &= 0xFF;
		if (c >= 0x80 && c < 0xA0) {
			text++;
			width = (g_fontSheets[0].cellWidth + width) - 2.0f;
		} else if (c == '$') {
			char code = *text++;
			if (code == 'c') {
				text++;
			}
		} else if (c != ' ') {
			width = (this->LatinWidth(c) + width) - 4.0f;
		} else {
			width = (g_fontSheets[1].cellWidth * 0.76f + width) - 4.0f;
		}
	}
	float result = width * scaleFactor;
	this->scales[0][0] = scaleX;
	this->scales[0][1] = scaleY;
	return result;
}

// Address: 0x0003D750
// Status: matching
float TextStringWidth(float scaleFactor, char * text) {
	float width = 0.0f;
	CTextRenderer * renderer = (CTextRenderer *)g_lpActMan->GetAction(eACTID_TEXTRENDERER);
	if (renderer != NULL) {
		width = renderer->StringWidth(scaleFactor, text);
	}
	return width;
}
