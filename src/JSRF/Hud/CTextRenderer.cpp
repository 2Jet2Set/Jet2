/* Draws the game's text from two glyph sheets: Japanese (Shift-JIS, 19x19 cells, four pages) and Latin (variable
width, two pages). Draw calls queue glyphs by string index, sheet and page, and the draw pass sends them page by
page. Codes in a string:

    $c<digit>    colour (SetTextColour)
    $g<2 digits> number of souls still missing to reach that number
    $n           new line
    $x<3 digits> x position
    $$           a dollar sign

Each string is its own draw call because widescreen places every draw by its position (PlaceOf in host/device.cpp). */

#include <stdlib.h>
#include "CTextRenderer.hpp"
#include "../Files/SaveData.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../../MUSASHI/CDrawFactory.hpp"
#include "../../MUSASHI/CMGameGL.hpp"

extern int g_texIndexPerStage[4];
extern BOOL g_alphaBlendEnabled;
void WriteDigits(UINT value, UINT digits, int * out, int fill);

// Glyphs that begin a string, by string index, sheet, page and glyph. The draw pass starts a new draw at each.
static bool s_stringStart[2][2][5][TEXT_PAGE_GLYPHS];

// Marks the first glyph each page got from the last string. counts holds the page counts before it.
static void MarkStringStart(CTextRenderer * renderer, int counts[2][5]) {
	for (int sheet = 0; sheet < 2; sheet++)
		for (int page = 0; page < 5; page++) {
			int before = counts[sheet][page];
			if (renderer->buffers[renderer->strIndex][sheet].count[page] > before && before < TEXT_PAGE_GLYPHS)
				s_stringStart[renderer->strIndex][sheet][page][before] = true;
		}
}

static void CountGlyphs(CTextRenderer * renderer, int counts[2][5]) {
	for (int sheet = 0; sheet < 2; sheet++)
		for (int page = 0; page < 5; page++)
			counts[sheet][page] = renderer->buffers[renderer->strIndex][sheet].count[page];
}

// Address: 0x0003C150
CTextRenderer::CTextRenderer(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	for (int i = 0; i < 2; i++) {
		this->z[i] = 1.5f;
		this->colours[i] = 0xFFFFFFFF;
		this->scales[i][0] = 1.0f;
		this->scales[i][1] = 1.0f;
		this->positions[i][0] = 0.0f;
		this->xStart[i] = 0.0f;
		this->positions[i][1] = 0.0f;
		this->alphas[i] = 0xFF;
	}
	this->strIndex = 0;
	if (g_drawFactory->CreateQuadBatch(0x140, 0, &this->quad) < 0) {
		this->quad = NULL;
	}
	for (int sheet = 0; sheet < 2; sheet++) {
		const FontSheet * font = &g_fontSheets[sheet];
		for (int page = 0; page < font->pages; page++) {
			this->buffers[0][sheet].count[page] = 0;
			this->buffers[0][sheet].texture[page] = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_FONT, font->firstFile + page, 0, 0));
			this->buffers[1][sheet].count[page] = 0;
			this->buffers[1][sheet].texture[page] = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_FONT, font->firstFile + page, 0, 0));
		}
	}
	this->unused_0x4B0E8[0] = 0;
	this->unused_0x4B0E8[1] = 0;
}

// Address: 0x0003CA20
// Queues the glyph of a Shift-JIS code. Glyphs past the page's limit are dropped.
void CTextRenderer::AddJapaneseGlyph(WORD code) {
	int glyph;
	int range = CodeRange(code);
	if (range == 4) {
		glyph = FindKanjiGlyph(code);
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
	int count = this->buffers[this->strIndex][0].count[page];
	if (count < TEXT_PAGE_GLYPHS - 1) {
		TextGlyph * entry = &this->buffers[this->strIndex][0].glyphs[page][count];
		entry->colour = this->colours[this->strIndex];
		entry->x = this->positions[this->strIndex][0];
		entry->y = this->positions[this->strIndex][1];
		entry->z = this->z[this->strIndex];
		entry->width = g_fontSheets[0].cellWidth * this->scales[this->strIndex][0];
		entry->height = g_fontSheets[0].cellHeight * this->scales[this->strIndex][1];
		entry->page = page;
		entry->sheet = 0;
		if (glyph != -1) {
			entry->u0 = col * g_fontSheets[0].du;
			entry->v0 = row * g_fontSheets[0].dv;
			entry->u1 = g_fontSheets[0].du + entry->u0;
			entry->v1 = g_fontSheets[0].dv + entry->v0;
		} else {
			entry->u0 = 0;
			entry->v0 = 0;
			entry->u1 = 1.0f;
			entry->v1 = 1.0f;
		}
		this->buffers[this->strIndex][0].count[page]++;
	}
}

// Address: 0x0003CBC0
// Queues the glyph of a Latin character and returns its width
float CTextRenderer::AddLatinGlyph(WORD c) {
	float result = 0.0f;
	int cell;
	if (c < 0x80) {
		cell = (WORD)c - g_codeRangeBounds[5];
	} else {
		cell = ((WORD)c - g_codeRangeBounds[6]) + g_glyphRangeStart[6];
	}
	int entry = this->FindLatinGlyph(cell, (WORD)c);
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
	// Characters missing from the font, such as a backslash, are a blank cell. The original read the entry before the
	// table.
	if (page >= g_fontSheets[1].pages || entry == -1) {
		cell = -1;
		page = 0;
	}
	int count = this->buffers[this->strIndex][1].count[page];
	if (count < TEXT_PAGE_GLYPHS - 1) {
		TextGlyph * glyph = &this->buffers[this->strIndex][1].glyphs[page][count];
		glyph->colour = this->colours[this->strIndex];
		glyph->x = this->positions[this->strIndex][0];
		glyph->y = this->positions[this->strIndex][1];
		glyph->z = this->z[this->strIndex];
		glyph->page = page;
		glyph->sheet = 1;
		if (cell != -1) {
			short offset = g_latinWidths[entry].offset;
			if (offset == -1) {
				glyph->width = g_fontSheets[1].cellWidth * this->scales[this->strIndex][0] * 0.76f;
				glyph->u0 = col * g_fontSheets[1].du;
				glyph->u1 = glyph->u0 + g_fontSheets[1].du;
			} else {
				float scale = 1.0f / g_fontSheets[1].textureWidth;
				float u0 = offset * scale;
				float u1 = g_latinWidths[entry].width * scale;
				glyph->width = g_latinWidths[entry].width * this->scales[this->strIndex][0] * 0.76f;
				glyph->u0 = u0;
				glyph->u1 = u1 + u0;
			}
			glyph->height = g_fontSheets[1].cellHeight * this->scales[this->strIndex][1] * 0.76f;
			// Stay half a texel inside the cell, or filtering picks up the row of the cell above
			glyph->v0 = row * g_fontSheets[1].dv + 0.5f / g_fontSheets[1].textureWidth;
			glyph->v1 = row * g_fontSheets[1].dv + g_fontSheets[1].dv - 0.5f / g_fontSheets[1].textureWidth;
		} else {
			glyph->width = g_fontSheets[1].cellWidth * this->scales[this->strIndex][0] * 0.76f;
			glyph->height = g_fontSheets[1].cellHeight * this->scales[this->strIndex][1] * 0.76f;
			glyph->u0 = 0;
			glyph->u1 = 0;
			glyph->v0 = 1.0f;
			glyph->v1 = 1.0f;
		}
		this->buffers[this->strIndex][1].count[page]++;
		result = glyph->width;
	}
	return result;
}

// Address: 0x0003CE10
// '$g': draws in two digits how many souls are missing to reach the number in str
int CTextRenderer::DrawMissingSouls(char * str) {
	char digits[3];
	digits[0] = str[0];
	digits[1] = str[1];
	digits[2] = 0;
	int missing = atol(digits);
	missing -= g_SaveData.GetHeldSoulCount();
	if (missing < 0) {
		missing = 0;
	}
	int glyphs[2];
	WriteDigits(missing, 2, glyphs, -1);
	for (int i = 0; i < 2; i++) {
		if (glyphs[i] >= 0) {
			if (g_Language.Get() == eLANGUAGE_JA) {
				this->AddJapaneseGlyph(glyphs[i] + 0x824F);
				this->positions[this->strIndex][0] = g_fontSheets[0].cellWidth * this->scales[this->strIndex][0] + this->positions[this->strIndex][0];
				this->positions[this->strIndex][0] = this->positions[this->strIndex][0] - (this->scales[this->strIndex][0] + this->scales[this->strIndex][0]);
			} else {
				char digit = glyphs[i] + '0';
				float width = this->AddLatinGlyph(digit);
				this->positions[this->strIndex][0] = width + this->positions[this->strIndex][0];
				this->positions[this->strIndex][0] = this->positions[this->strIndex][0] - this->scales[this->strIndex][0] * 4.0f;
			}
		}
	}
	return missing;
}

// Address: 0x0003CF20
// Lays out a string and its '$' codes (see the top of the file). '$x' leaves digits[3] uninitialized (original bug).
void CTextRenderer::LayOut(char * str) {
	while (*str != 0) {
		WORD c = *str++;
		c &= 0xFF;
		if (c >= 0x80 && c < 0xA0) {
			WORD second = *str++;
			WORD code = c << 8 | (second & 0xFF);
			if (code != 0x8140) {
				this->AddJapaneseGlyph(code);
			}
			this->positions[this->strIndex][0] = g_fontSheets[0].cellWidth * this->scales[this->strIndex][0] + this->positions[this->strIndex][0];
			this->positions[this->strIndex][0] = this->positions[this->strIndex][0] - (this->scales[this->strIndex][0] + this->scales[this->strIndex][0]);
		} else if (c == '$') {
			char code = *str++;
			switch (code) {
			case 'c':
				this->SetTextColour(*str - '0');
				str++;
				break;
			case 'n':
				this->positions[this->strIndex][0] = this->xStart[this->strIndex];
				this->positions[this->strIndex][1] = g_fontSheets[0].cellHeight * this->scales[this->strIndex][1] + this->positions[this->strIndex][1];
				break;
			case 'x': {
				char digits[5];
				digits[0] = *str++;
				digits[1] = *str++;
				digits[2] = *str++;
				digits[4] = 0;
				this->positions[this->strIndex][0] = (float)atoi(digits);
				break;
			}
			case 'g':
				this->DrawMissingSouls(str);
				str += 2;
				break;
			case '$': {
				float width = this->AddLatinGlyph(code & 0xFF);
				this->positions[this->strIndex][0] += width;
				this->positions[this->strIndex][0] = this->positions[this->strIndex][0] - this->scales[this->strIndex][0] * 4.0f;
				break;
			}
			}
		} else if (c != ' ') {
			float width = this->AddLatinGlyph(c);
			this->positions[this->strIndex][0] += width;
			this->positions[this->strIndex][0] = this->positions[this->strIndex][0] - this->scales[this->strIndex][0] * 4.0f;
		} else {
			this->positions[this->strIndex][0] = g_fontSheets[1].cellWidth * this->scales[this->strIndex][0] * 0.532f + this->positions[this->strIndex][0];
		}
	}
}

// Address: 0x0003D170
void CTextRenderer::DrawText(float x, float y, float depth, D3DCOLOR colour, float scaleX, float scaleY, char * str) {
	this->positions[this->strIndex][0] = x;
	this->xStart[this->strIndex] = x;
	this->positions[this->strIndex][1] = y;
	this->z[this->strIndex] = depth;
	this->colours[this->strIndex] = colour;
	this->alphas[this->strIndex] = colour >> 24;
	this->scales[this->strIndex][0] = scaleX;
	this->scales[this->strIndex][1] = scaleY;
	int counts[2][5];
	CountGlyphs(this, counts);
	this->LayOut(str);
	MarkStringStart(this, counts);
}

// Address: 0x0003D210
// Draws at once on string index 1
void CTextRenderer::DrawTextNow(float x, float y, float depth, D3DCOLOR colour, float scaleX, float scaleY, char * str) {
	this->strIndex = 1;
	this->positions[this->strIndex][0] = x;
	this->xStart[this->strIndex] = x;
	this->positions[this->strIndex][1] = y;
	this->z[this->strIndex] = depth;
	this->colours[this->strIndex] = colour;
	this->alphas[this->strIndex] = colour >> 24;
	this->scales[this->strIndex][0] = scaleX;
	this->scales[this->strIndex][1] = scaleY;
	int counts[2][5];
	CountGlyphs(this, counts);
	this->LayOut(str);
	MarkStringStart(this, counts);
	this->DrawListDefault(7);
	this->DrawListDefault(8);
	this->strIndex = 0;
}

// Address: 0x0003D2D0
// Width of a Latin character at the current scale. Characters missing from the font are a cell wide.
float CTextRenderer::LatinWidth(WORD c) {
	int cell = (WORD)c - g_codeRangeBounds[5];
	int entry = this->FindLatinGlyph(cell, (WORD)c);
	int page = c;   // past the last page if the glyph is missing
	if (entry != -1) {
		page = (g_latinWidths[entry].glyph - 1) / g_fontSheets[1].perPage;
		cell = (g_latinWidths[entry].glyph - 1) % g_fontSheets[1].perPage;
	}
	if (entry != -1 && page < g_fontSheets[1].pages && cell != -1) {
		if (g_latinWidths[entry].offset == -1) {
			return g_fontSheets[1].cellWidth * this->scales[this->strIndex][0] * 0.76f;
		}
		return g_latinWidths[entry].width * this->scales[this->strIndex][0] * 0.76f;
	}
	return g_fontSheets[1].cellWidth * this->scales[this->strIndex][0] * 0.76f;
}

// Address: 0x0003C2B0
CTextRenderer::~CTextRenderer() {
	if (this->quad != NULL) {
		this->quad->Release();
	}
}

// Address: 0x0003C310
// Draws the queued glyphs with one texture per page. A new z or string starts a new batch. Passes 2 and 7 only set
// the sort depth.
void CTextRenderer::DrawListDefault(unsigned drawPass) {
	BOOL alphaBlend = g_alphaBlendEnabled;
	switch (drawPass) {
	case 0:
	case 3:
	case 8: {
		if (g_alphaBlendEnabled != 1) {
			g_alphaBlendEnabled = 1;
			g_pMGameGLInterface->setAlphaBlendEnabled(1);
		}
		g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		for (int sheet = 0; sheet < 2; sheet++) {
			const FontSheet * font = &g_fontSheets[sheet];
			for (int page = 0; page < font->pages; page++) {
				if (this->buffers[this->strIndex][sheet].count[page] > 0) {
					if (g_texIndexPerStage[0] != this->buffers[this->strIndex][sheet].texture[page]) {
						g_texIndexPerStage[0] = this->buffers[this->strIndex][sheet].texture[page];
						g_pMGameGLInterface->setTextureByIndex(0, this->buffers[this->strIndex][sheet].texture[page]);
					}
					if (g_texIndexPerStage[1] != -1) {
						g_texIndexPerStage[1] = -1;
						g_pMGameGLInterface->setTextureByIndex(1, -1);
					}
					if (this->quad != NULL && this->quad->BeginBatch() >= 0) {
						float z = this->buffers[this->strIndex][sheet].glyphs[page][0].z;
						this->quad->SetDepth(z, 0);
						for (int i = 0; i < this->buffers[this->strIndex][sheet].count[page]; i++) {
							bool start = s_stringStart[this->strIndex][sheet][page][i];
							s_stringStart[this->strIndex][sheet][page][i] = false;
							if (z != this->buffers[this->strIndex][sheet].glyphs[page][i].z || (start && i > 0)) {
								UINT queued = this->quad->EndBatch();
								this->quad->DrawQuads(queued);
								if (this->quad->BeginBatch() < 0) {
									break;
								}
								z = this->buffers[this->strIndex][sheet].glyphs[page][i].z;
								this->quad->SetDepth(z, 0);
							}
							TextVertex vertices[4];
							vertices[0].x = this->buffers[this->strIndex][sheet].glyphs[page][i].x;
							vertices[0].y = this->buffers[this->strIndex][sheet].glyphs[page][i].y;
							vertices[0].colour = this->buffers[this->strIndex][sheet].glyphs[page][i].colour;
							vertices[0].specular = 0xFFFFFF;
							vertices[0].u = this->buffers[this->strIndex][sheet].glyphs[page][i].u0;
							vertices[0].v = this->buffers[this->strIndex][sheet].glyphs[page][i].v0;
							vertices[1].x = vertices[0].x + this->buffers[this->strIndex][sheet].glyphs[page][i].width;
							vertices[1].y = vertices[0].y;
							vertices[1].colour = this->buffers[this->strIndex][sheet].glyphs[page][i].colour;
							vertices[1].specular = 0xFFFFFF;
							vertices[1].u = this->buffers[this->strIndex][sheet].glyphs[page][i].u1;
							vertices[1].v = this->buffers[this->strIndex][sheet].glyphs[page][i].v0;
							vertices[2].x = vertices[0].x;
							vertices[2].y = vertices[0].y + this->buffers[this->strIndex][sheet].glyphs[page][i].height;
							vertices[2].colour = this->buffers[this->strIndex][sheet].glyphs[page][i].colour;
							vertices[2].specular = 0xFFFFFF;
							vertices[2].u = this->buffers[this->strIndex][sheet].glyphs[page][i].u0;
							vertices[2].v = this->buffers[this->strIndex][sheet].glyphs[page][i].v1;
							vertices[3].x = vertices[1].x;
							vertices[3].y = vertices[2].y;
							vertices[3].colour = this->buffers[this->strIndex][sheet].glyphs[page][i].colour;
							vertices[3].specular = 0xFFFFFF;
							vertices[3].u = this->buffers[this->strIndex][sheet].glyphs[page][i].u1;
							vertices[3].v = this->buffers[this->strIndex][sheet].glyphs[page][i].v1;
							this->quad->WriteQuad(vertices, 0);
						}
						UINT pending = this->quad->EndBatch();
						if (pending > 0) {
							this->quad->DrawQuads(pending);
						}
						this->buffers[this->strIndex][sheet].count[page] = 0;
					}
				}
			}
		}
		this->unused_0x4B0E8[this->strIndex] = 0;
		if (g_alphaBlendEnabled != alphaBlend) {
			g_alphaBlendEnabled = alphaBlend;
			g_pMGameGLInterface->setAlphaBlendEnabled(alphaBlend);
		}
		break;
	}
	case 2:
	case 7:
		this->m_fZ = 0.0f;
	}
}

// Address: 0x0003C730
// Range of a Shift-JIS code: -1 below the first, then 0 to 4
int CTextRenderer::CodeRange(WORD code) {
	if (code < g_codeRangeBounds[0]) {
		return -1;
	}
	if (code < g_codeRangeBounds[1]) {
		return 0;
	}
	if (code < g_codeRangeBounds[2]) {
		return 1;
	}
	if (code < g_codeRangeBounds[3]) {
		return 2;
	}
	return code < g_codeRangeBounds[4] ? 3 : 4;
}

// Address: 0x0003C790
// Glyph of a code in range kind (0 to 3), or -1. Any other kind leaves count uninitialized (original bug).
int CTextRenderer::FindGlyphInRange(int kind, WORD code) {
	int result = -1;
	int count;
	switch (kind) {
	case 0:
		count = 0x56E - g_glyphRangeStart[0];
		break;
	case 1:
		count = g_glyphRangeStart[0] - g_glyphRangeStart[1];
		break;
	case 2:
		count = g_glyphRangeStart[3] - g_glyphRangeStart[2];
		break;
	case 3:
		count = g_glyphRangeStart[1] - g_glyphRangeStart[3];
		break;
	}
	for (int i = 0; i < count; i++) {
		if (code == g_fontCodes[g_glyphRangeStart[kind] + i].code) {
			result = g_glyphRangeStart[kind] + i;
			break;
		}
	}
	return result;
}

// Address: 0x0003C830
// Glyph of a code above the ranges, or -1
inline int CTextRenderer::FindKanjiGlyph(WORD code) {
	int result = -1;
	for (int i = 0; i < g_glyphRangeStart[2]; i++) {
		if (code == g_fontCodes[i].code) {
			result = i;
			break;
		}
	}
	return result;
}

// Address: 0x0003C860
// Entry of a Latin character in g_latinWidths, or -1. Searches outward from hint.
int CTextRenderer::FindLatinGlyph(int hint, WORD code) {
	int result = -1;
	if (hint < 0) hint = 0;   // codes below the font's first
	for (int i = 0; i < LATIN_WIDTHS; i++) {
		if (hint + i < LATIN_WIDTHS && code == g_latinWidths[hint + i].code) {
			result = i + hint;
			break;
		}
		if (hint - i > 0 && hint - i < LATIN_WIDTHS && code == g_latinWidths[hint - i].code) {   // hint may be past the table
			result = hint - i;
			break;
		}
	}
	return result;
}

// Address: 0x0003C8D0
// Sets the string's colour, keeping its alpha: 0 black, 1 white (default), 2 red, 3 green, 4 blue, 5 yellow, 6
// magenta, 7 cyan
void CTextRenderer::SetTextColour(int colour) {
	switch (colour) {
	case 0:
		this->colours[this->strIndex] = this->alphas[this->strIndex] << 24;
		break;
	case 2:
		this->colours[this->strIndex] = (this->alphas[this->strIndex] << 24) | 0xFF0000;
		break;
	case 3:
		this->colours[this->strIndex] = (this->alphas[this->strIndex] << 24) | 0xFF00;
		break;
	case 4:
		this->colours[this->strIndex] = (this->alphas[this->strIndex] << 24) | 0xFF;
		break;
	case 5:
		this->colours[this->strIndex] = (this->alphas[this->strIndex] << 24) | 0xFFFF00;
		break;
	case 6:
		this->colours[this->strIndex] = (this->alphas[this->strIndex] << 24) | 0xFF00FF;
		break;
	case 7:
		this->colours[this->strIndex] = (this->alphas[this->strIndex] << 24) | 0xFFFF;
		break;
	case 1:
	default:
		this->colours[this->strIndex] = (this->alphas[this->strIndex] << 24) | 0xFFFFFF;
		break;
	}
}

// Address: 0x001F7088
FontCode g_fontCodes[1390] = {
	{ 0x88a4, 1 }, { 0x88ab, 2 }, { 0x88b3, 3 }, { 0x88c0, 4 },
	{ 0x88c3, 5 }, { 0x88c4, 6 }, { 0x88c8, 7 }, { 0x88ca, 8 },
	{ 0x88cd, 9 }, { 0x88cf, 10 }, { 0x88d3, 11 }, { 0x88d5, 12 },
	{ 0x88d9, 13 }, { 0x88da, 14 }, { 0x88dd, 15 }, { 0x88df, 16 },
	{ 0x88e2, 17 }, { 0x88e3, 18 }, { 0x88e6, 19 }, { 0x88e7, 20 },
	{ 0x88ea, 21 }, { 0x88f3, 22 }, { 0x88f5, 23 }, { 0x88f6, 24 },
	{ 0x88f8, 25 }, { 0x88f9, 26 }, { 0x8940, 27 }, { 0x8945, 28 },
	{ 0x8946, 29 }, { 0x8948, 30 }, { 0x894a, 31 }, { 0x895e, 32 },
	{ 0x895f, 33 }, { 0x8963, 34 }, { 0x8966, 35 }, { 0x8968, 36 },
	{ 0x8969, 37 }, { 0x896a, 38 }, { 0x8970, 39 }, { 0x8971, 40 },
	{ 0x8974, 41 }, { 0x8976, 42 }, { 0x8977, 43 }, { 0x897e, 44 },
	{ 0x8980, 45 }, { 0x8984, 46 }, { 0x8988, 47 }, { 0x8989, 48 },
	{ 0x8993, 49 }, { 0x8996, 50 }, { 0x899b, 51 }, { 0x899d, 52 },
	{ 0x899e, 53 }, { 0x89a1, 54 }, { 0x89a4, 55 }, { 0x89a9, 56 },
	{ 0x89ad, 57 }, { 0x89ae, 58 }, { 0x89b6, 59 }, { 0x89b7, 60 },
	{ 0x89b9, 61 }, { 0x89ba, 62 }, { 0x89bb, 63 }, { 0x89bc, 64 },
	{ 0x89bd, 65 }, { 0x89bf, 66 }, { 0x89c1, 67 }, { 0x89c2, 68 },
	{ 0x89c4, 69 }, { 0x89c6, 70 }, { 0x89c8, 71 }, { 0x89ca, 72 },
	{ 0x89cc, 73 }, { 0x89cd, 74 }, { 0x89ce, 75 }, { 0x89d4, 76 },
	{ 0x89d7, 77 }, { 0x89db, 78 }, { 0x89dd, 79 }, { 0x89df, 80 },
	{ 0x89e4, 81 }, { 0x89e6, 82 }, { 0x89e8, 83 }, { 0x89ea, 84 },
	{ 0x89ef, 85 }, { 0x89f0, 86 }, { 0x89f1, 87 }, { 0x89f5, 88 },
	{ 0x89fc, 89 }, { 0x8a42, 90 }, { 0x8a43, 91 }, { 0x8a44, 92 },
	{ 0x8a45, 93 }, { 0x8a47, 94 }, { 0x8a4a, 95 }, { 0x8a4b, 96 },
	{ 0x8a4c, 97 }, { 0x8a4f, 98 }, { 0x8a51, 99 }, { 0x8a58, 100 },
	{ 0x8a65, 101 }, { 0x8a67, 102 }, { 0x8a69, 103 }, { 0x8a6d, 104 },
	{ 0x8a6f, 105 }, { 0x8a70, 106 }, { 0x8a74, 107 }, { 0x8a76, 108 },
	{ 0x8a77, 109 }, { 0x8a79, 110 }, { 0x8a7a, 111 }, { 0x8a84, 112 },
	{ 0x8a88, 113 }, { 0x8a94, 114 }, { 0x8aa6, 115 }, { 0x8aa7, 116 },
	{ 0x8aaa, 117 }, { 0x8aae, 118 }, { 0x8aaf, 119 }, { 0x8ab1, 120 },
	{ 0x8ab2, 121 }, { 0x8ab4, 122 }, { 0x8ab5, 123 }, { 0x8abf, 124 },
	{ 0x8ac5, 125 }, { 0x8ac7, 126 }, { 0x8ac8, 127 }, { 0x8acf, 128 },
	{ 0x8ad4, 129 }, { 0x8ad6, 130 }, { 0x8ad9, 131 }, { 0x8adb, 132 },
	{ 0x8add, 133 }, { 0x8ae1, 134 }, { 0x8ae2, 135 }, { 0x8ae7, 136 },
	{ 0x8ae8, 137 }, { 0x8aeb, 138 }, { 0x8aec, 139 }, { 0x8aed, 140 },
	{ 0x8aee, 141 }, { 0x8af1, 142 }, { 0x8af3, 143 }, { 0x8af6, 144 },
	{ 0x8af7, 145 }, { 0x8af8, 146 }, { 0x8afa, 147 }, { 0x8b40, 148 },
	{ 0x8b41, 149 }, { 0x8b43, 150 }, { 0x8b44, 151 }, { 0x8b47, 152 },
	{ 0x8b49, 153 }, { 0x8b4b, 154 }, { 0x8b4c, 155 }, { 0x8b4d, 156 },
	{ 0x8b4e, 157 }, { 0x8b5a, 158 }, { 0x8b5e, 159 }, { 0x8b60, 160 },
	{ 0x8b63, 161 }, { 0x8b71, 162 }, { 0x8b74, 163 }, { 0x8b76, 164 },
	{ 0x8b78, 165 }, { 0x8b7a, 166 }, { 0x8b7b, 167 }, { 0x8b7c, 168 },
	{ 0x8b7d, 169 }, { 0x8b7e, 170 }, { 0x8b81, 171 }, { 0x8b83, 172 },
	{ 0x8b85, 173 }, { 0x8b86, 174 }, { 0x8b89, 175 }, { 0x8b8b, 176 },
	{ 0x8b8c, 177 }, { 0x8b8d, 178 }, { 0x8b8e, 179 }, { 0x8b8f, 180 },
	{ 0x8b93, 181 }, { 0x8b96, 182 }, { 0x8b99, 183 }, { 0x8b9b, 184 },
	{ 0x8b9e, 185 }, { 0x8b9f, 186 }, { 0x8ba3, 187 }, { 0x8ba4, 188 },
	{ 0x8ba6, 189 }, { 0x8bab, 190 }, { 0x8bad, 191 }, { 0x8bb3, 192 },
	{ 0x8bb4, 193 }, { 0x8bb9, 194 }, { 0x8bbb, 195 }, { 0x8bbd, 196 },
	{ 0x8bbe, 197 }, { 0x8bc6, 198 }, { 0x8bc7, 199 }, { 0x8bc8, 200 },
	{ 0x8bc9, 201 }, { 0x8bca, 202 }, { 0x8bce, 203 }, { 0x8bcf, 204 },
	{ 0x8bd6, 205 }, { 0x8bd8, 206 }, { 0x8bdf, 207 }, { 0x8be0, 208 },
	{ 0x8be2, 209 }, { 0x8be3, 210 }, { 0x8be5, 211 }, { 0x8be6, 212 },
	{ 0x8bea, 213 }, { 0x8bef, 214 }, { 0x8bf3, 215 }, { 0x8c4e, 216 },
	{ 0x8c50, 217 }, { 0x8c51, 218 }, { 0x8c52, 219 }, { 0x8c53, 220 },
	{ 0x8c57, 221 }, { 0x8c5a, 222 }, { 0x8c5e, 223 }, { 0x8c60, 224 },
	{ 0x8c61, 225 }, { 0x8c68, 226 }, { 0x8c69, 227 }, { 0x8c6e, 228 },
	{ 0x8c6f, 229 }, { 0x8c76, 230 }, { 0x8c78, 231 }, { 0x8c79, 232 },
	{ 0x8c7c, 233 }, { 0x8c80, 234 }, { 0x8c83, 235 }, { 0x8c87, 236 },
	{ 0x8c88, 237 }, { 0x8c89, 238 }, { 0x8c8a, 239 }, { 0x8c8b, 240 },
	{ 0x8c8c, 241 }, { 0x8c8e, 242 }, { 0x8c8f, 243 }, { 0x8c92, 244 },
	{ 0x8c94, 245 }, { 0x8c9a, 246 }, { 0x8c9b, 247 }, { 0x8c9f, 248 },
	{ 0x8ca0, 249 }, { 0x8ca2, 250 }, { 0x8ca4, 251 }, { 0x8ca6, 252 },
	{ 0x8ca7, 253 }, { 0x8ca9, 254 }, { 0x8caf, 255 }, { 0x8cb1, 256 },
	{ 0x8cb3, 257 }, { 0x8cb4, 258 }, { 0x8cb5, 259 }, { 0x8cb8, 260 },
	{ 0x8cb9, 261 }, { 0x8cbb, 262 }, { 0x8cbe, 263 }, { 0x8cc0, 264 },
	{ 0x8cc2, 265 }, { 0x8cc3, 266 }, { 0x8cc4, 267 }, { 0x8cc5, 268 },
	{ 0x8cc8, 269 }, { 0x8cc9, 270 }, { 0x8ccb, 271 }, { 0x8ccc, 272 },
	{ 0x8cce, 273 }, { 0x8cdc, 274 }, { 0x8cdf, 275 }, { 0x8ce3, 276 },
	{ 0x8cea, 277 }, { 0x8ceb, 278 }, { 0x8cec, 279 }, { 0x8cf0, 280 },
	{ 0x8cf3, 281 }, { 0x8cf5, 282 }, { 0x8cf6, 283 }, { 0x8cf7, 284 },
	{ 0x8cf8, 285 }, { 0x8cfa, 286 }, { 0x8cfb, 287 }, { 0x8cfc, 288 },
	{ 0x8d40, 289 }, { 0x8d44, 290 }, { 0x8d46, 291 }, { 0x8d48, 292 },
	{ 0x8d4b, 293 }, { 0x8d4c, 294 }, { 0x8d4e, 295 }, { 0x8d5a, 296 },
	{ 0x8d5c, 297 }, { 0x8d60, 298 }, { 0x8d63, 299 }, { 0x8d67, 300 },
	{ 0x8d6b, 301 }, { 0x8d6c, 302 }, { 0x8d71, 303 }, { 0x8d73, 304 },
	{ 0x8d75, 305 }, { 0x8d7a, 306 }, { 0x8d7c, 307 }, { 0x8d7e, 308 },
	{ 0x8d82, 309 }, { 0x8d86, 310 }, { 0x8d87, 311 }, { 0x8d8f, 312 },
	{ 0x8d90, 313 }, { 0x8d91, 314 }, { 0x8d92, 315 }, { 0x8d95, 316 },
	{ 0x8d9c, 317 }, { 0x8da1, 318 }, { 0x8da2, 319 }, { 0x8daa, 320 },
	{ 0x8dac, 321 }, { 0x8db6, 322 }, { 0x8db7, 323 }, { 0x8db8, 324 },
	{ 0x8dbb, 325 }, { 0x8dc0, 326 }, { 0x8dc4, 327 }, { 0x8dc5, 328 },
	{ 0x8dc8, 329 }, { 0x8dcb, 330 }, { 0x8dcc, 331 }, { 0x8dcf, 332 },
	{ 0x8dd0, 333 }, { 0x8dd5, 334 }, { 0x8dd7, 335 }, { 0x8dd8, 336 },
	{ 0x8dd9, 337 }, { 0x8ddb, 338 }, { 0x8ddd, 339 }, { 0x8dde, 340 },
	{ 0x8ddf, 341 }, { 0x8de0, 342 }, { 0x8de2, 343 }, { 0x8dec, 344 },
	{ 0x8df0, 345 }, { 0x8df4, 346 }, { 0x8df7, 347 }, { 0x8dfb, 348 },
	{ 0x8dfc, 349 }, { 0x8e40, 350 }, { 0x8e44, 351 }, { 0x8e45, 352 },
	{ 0x8e47, 353 }, { 0x8e4d, 354 }, { 0x8e4f, 355 }, { 0x8e51, 356 },
	{ 0x8e52, 357 }, { 0x8e55, 358 }, { 0x8e59, 359 }, { 0x8e5a, 360 },
	{ 0x8e5c, 361 }, { 0x8e5e, 362 }, { 0x8e5f, 363 }, { 0x8e63, 364 },
	{ 0x8e64, 365 }, { 0x8e67, 366 }, { 0x8e69, 367 }, { 0x8e6a, 368 },
	{ 0x8e6c, 369 }, { 0x8e6d, 370 }, { 0x8e6e, 371 }, { 0x8e6f, 372 },
	{ 0x8e70, 373 }, { 0x8e71, 374 }, { 0x8e73, 375 }, { 0x8e74, 376 },
	{ 0x8e75, 377 }, { 0x8e76, 378 }, { 0x8e77, 379 }, { 0x8e78, 380 },
	{ 0x8e7d, 381 }, { 0x8e7e, 382 }, { 0x8e80, 383 }, { 0x8e81, 384 },
	{ 0x8e84, 385 }, { 0x8e85, 386 }, { 0x8e86, 387 }, { 0x8e8a, 388 },
	{ 0x8e8b, 389 }, { 0x8e8c, 390 }, { 0x8e8d, 391 }, { 0x8e8e, 392 },
	{ 0x8e8f, 393 }, { 0x8e91, 394 }, { 0x8e94, 395 }, { 0x8e95, 396 },
	{ 0x8e96, 397 }, { 0x8e97, 398 }, { 0x8e99, 399 }, { 0x8e9a, 400 },
	{ 0x8e9b, 401 }, { 0x8e9d, 402 }, { 0x8e9e, 403 }, { 0x8e9f, 404 },
	{ 0x8ea1, 405 }, { 0x8ea5, 406 }, { 0x8ea6, 407 }, { 0x8ea8, 408 },
	{ 0x8ea9, 409 }, { 0x8eab, 410 }, { 0x8eae, 411 }, { 0x8eaf, 412 },
	{ 0x8eb5, 413 }, { 0x8eb8, 414 }, { 0x8eba, 415 }, { 0x8ebf, 416 },
	{ 0x8ec0, 417 }, { 0x8ec9, 418 }, { 0x8eca, 419 }, { 0x8ecb, 420 },
	{ 0x8ecc, 421 }, { 0x8ed0, 422 }, { 0x8ed2, 423 }, { 0x8ed3, 424 },
	{ 0x8ed4, 425 }, { 0x8ed8, 426 }, { 0x8eda, 427 }, { 0x8ee1, 428 },
	{ 0x8ee3, 429 }, { 0x8ee5, 430 }, { 0x8ee6, 431 }, { 0x8ee7, 432 },
	{ 0x8ee8, 433 }, { 0x8eed, 434 }, { 0x8ef0, 435 }, { 0x8ef1, 436 },
	{ 0x8ef3, 437 }, { 0x8ef6, 438 }, { 0x8ef7, 439 }, { 0x8efb, 440 },
	{ 0x8efc, 441 }, { 0x8f40, 442 }, { 0x8f41, 443 }, { 0x8f42, 444 },
	{ 0x8f43, 445 }, { 0x8f45, 446 }, { 0x8f48, 447 }, { 0x8f49, 448 },
	{ 0x8f4b, 449 }, { 0x8f4f, 450 }, { 0x8f54, 451 }, { 0x8f57, 452 },
	{ 0x8f5a, 453 }, { 0x8f5c, 454 }, { 0x8f5d, 455 }, { 0x8f63, 456 },
	{ 0x8f64, 457 }, { 0x8f68, 458 }, { 0x8f6a, 459 }, { 0x8f6b, 460 },
	{ 0x8f6e, 461 }, { 0x8f6f, 462 }, { 0x8f70, 463 }, { 0x8f71, 464 },
	{ 0x8f74, 465 }, { 0x8f80, 466 }, { 0x8f83, 467 }, { 0x8f87, 468 },
	{ 0x8f88, 469 }, { 0x8f89, 470 }, { 0x8f8a, 471 }, { 0x8f8b, 472 },
	{ 0x8f90, 473 }, { 0x8f91, 474 }, { 0x8f94, 475 }, { 0x8f95, 476 },
	{ 0x8f97, 477 }, { 0x8f98, 478 }, { 0x8f9c, 479 }, { 0x8f9d, 480 },
	{ 0x8f9f, 481 }, { 0x8fa4, 482 }, { 0x8fa5, 483 }, { 0x8fab, 484 },
	{ 0x8fac, 485 }, { 0x8fad, 486 }, { 0x8fb3, 487 }, { 0x8fb5, 488 },
	{ 0x8fba, 489 }, { 0x8fbc, 490 }, { 0x8fc1, 491 }, { 0x8fc4, 492 },
	{ 0x8fc6, 493 }, { 0x8fc8, 494 }, { 0x8fcd, 495 }, { 0x8fce, 496 },
	{ 0x8fd8, 497 }, { 0x8fdb, 498 }, { 0x8fdc, 499 }, { 0x8fe1, 500 },
	{ 0x8fe3, 501 }, { 0x8fe6, 502 }, { 0x8fe9, 503 }, { 0x8fea, 504 },
	{ 0x8fed, 505 }, { 0x8fee, 506 }, { 0x8ff0, 507 }, { 0x8ff3, 508 },
	{ 0x8ff6, 509 }, { 0x9041, 510 }, { 0x9044, 511 }, { 0x9045, 512 },
	{ 0x9046, 513 }, { 0x9048, 514 }, { 0x904d, 515 }, { 0x9053, 516 },
	{ 0x9056, 517 }, { 0x9058, 518 }, { 0x905b, 519 }, { 0x905c, 520 },
	{ 0x905e, 521 }, { 0x905f, 522 }, { 0x9062, 523 }, { 0x9065, 524 },
	{ 0x9067, 525 }, { 0x9069, 526 }, { 0x906a, 527 }, { 0x906c, 528 },
	{ 0x906d, 529 }, { 0x907d, 530 }, { 0x9082, 531 }, { 0x9084, 532 },
	{ 0x9085, 533 }, { 0x9094, 534 }, { 0x90a1, 535 }, { 0x90a2, 536 },
	{ 0x90a7, 537 }, { 0x90a8, 538 }, { 0x90ab, 539 }, { 0x90ac, 540 },
	{ 0x90ad, 541 }, { 0x90ae, 542 }, { 0x90af, 543 }, { 0x90b0, 544 },
	{ 0x90b3, 545 }, { 0x90b4, 546 }, { 0x90b6, 547 }, { 0x90b7, 548 },
	{ 0x90b8, 549 }, { 0x90b9, 550 }, { 0x90ba, 551 }, { 0x90bb, 552 },
	{ 0x90bc, 553 }, { 0x90bd, 554 }, { 0x90c2, 555 }, { 0x90c3, 556 },
	{ 0x90c5, 557 }, { 0x90c8, 558 }, { 0x90cc, 559 }, { 0x90ce, 560 },
	{ 0x90cf, 561 }, { 0x90d1, 562 }, { 0x90d3, 563 }, { 0x90d4, 564 },
	{ 0x90d8, 565 }, { 0x90da, 566 }, { 0x90dc, 567 }, { 0x90dd, 568 },
	{ 0x90df, 569 }, { 0x90e0, 570 }, { 0x90e1, 571 }, { 0x90e2, 572 },
	{ 0x90e3, 573 }, { 0x90e6, 574 }, { 0x90e7, 575 }, { 0x90e9, 576 },
	{ 0x90ea, 577 }, { 0x90ec, 578 }, { 0x90ed, 579 }, { 0x90f2, 580 },
	{ 0x90f3, 581 }, { 0x90f4, 582 }, { 0x90f5, 583 }, { 0x90fc, 584 },
	{ 0x9144, 585 }, { 0x9149, 586 }, { 0x914b, 587 }, { 0x914f, 588 },
	{ 0x9150, 589 }, { 0x9152, 590 }, { 0x9153, 591 }, { 0x9163, 592 },
	{ 0x9166, 593 }, { 0x9167, 594 }, { 0x916e, 595 }, { 0x9171, 596 },
	{ 0x9174, 597 }, { 0x9177, 598 }, { 0x917a, 599 }, { 0x9180, 600 },
	{ 0x9181, 601 }, { 0x9183, 602 }, { 0x9188, 603 }, { 0x918a, 604 },
	{ 0x918b, 605 }, { 0x918d, 606 }, { 0x9190, 607 }, { 0x9195, 608 },
	{ 0x9196, 609 }, { 0x9197, 610 }, { 0x919c, 611 }, { 0x919d, 612 },
	{ 0x919f, 613 }, { 0x91a0, 614 }, { 0x91a2, 615 }, { 0x91a4, 616 },
	{ 0x91a5, 617 }, { 0x91a7, 618 }, { 0x91a9, 619 }, { 0x91aa, 620 },
	{ 0x91ab, 621 }, { 0x91ac, 622 }, { 0x91ae, 623 }, { 0x91b0, 624 },
	{ 0x91b1, 625 }, { 0x91b2, 626 }, { 0x91b6, 627 }, { 0x91b7, 628 },
	{ 0x91b8, 629 }, { 0x91b9, 630 }, { 0x91ba, 631 }, { 0x91bc, 632 },
	{ 0x91bd, 633 }, { 0x91be, 634 }, { 0x91c5, 635 }, { 0x91cc, 636 },
	{ 0x91ce, 637 }, { 0x91d1, 638 }, { 0x91d2, 639 }, { 0x91d4, 640 },
	{ 0x91dd, 641 }, { 0x91de, 642 }, { 0x91e0, 643 }, { 0x91e3, 644 },
	{ 0x91e4, 645 }, { 0x91e5, 646 }, { 0x91e6, 647 }, { 0x91e8, 648 },
	{ 0x91ee, 649 }, { 0x9242, 650 }, { 0x924a, 651 }, { 0x9250, 652 },
	{ 0x9253, 653 }, { 0x9254, 654 }, { 0x9259, 655 }, { 0x925a, 656 },
	{ 0x9261, 657 }, { 0x9263, 658 }, { 0x9266, 659 }, { 0x9267, 660 },
	{ 0x9269, 661 }, { 0x926a, 662 }, { 0x926b, 663 }, { 0x926c, 664 },
	{ 0x926d, 665 }, { 0x926e, 666 }, { 0x9272, 667 }, { 0x9275, 668 },
	{ 0x927a, 669 }, { 0x927c, 670 }, { 0x9283, 671 }, { 0x9285, 672 },
	{ 0x9286, 673 }, { 0x9287, 674 }, { 0x9288, 675 }, { 0x9289, 676 },
	{ 0x928b, 677 }, { 0x928c, 678 }, { 0x928d, 679 }, { 0x928e, 680 },
	{ 0x9298, 681 }, { 0x9299, 682 }, { 0x929a, 683 }, { 0x929b, 684 },
	{ 0x92a0, 685 }, { 0x92a1, 686 }, { 0x92a3, 687 }, { 0x92a9, 688 },
	{ 0x92aa, 689 }, { 0x92ac, 690 }, { 0x92b0, 691 }, { 0x92b2, 692 },
	{ 0x92b7, 693 }, { 0x92b8, 694 }, { 0x92b9, 695 }, { 0x92bc, 696 },
	{ 0x92c0, 697 }, { 0x92c7, 698 }, { 0x92c9, 699 }, { 0x92ca, 700 },
	{ 0x92e1, 701 }, { 0x92e2, 702 }, { 0x92e8, 703 }, { 0x92ea, 704 },
	{ 0x92eb, 705 }, { 0x92ed, 706 }, { 0x92f1, 707 }, { 0x92f6, 708 },
	{ 0x9347, 709 }, { 0x9349, 710 }, { 0x934a, 711 }, { 0x934b, 712 },
	{ 0x9353, 713 }, { 0x9354, 714 }, { 0x9356, 715 }, { 0x9357, 716 },
	{ 0x9358, 717 }, { 0x935d, 718 }, { 0x935f, 719 }, { 0x9360, 720 },
	{ 0x9363, 721 }, { 0x9364, 722 }, { 0x936b, 723 }, { 0x936f, 724 },
	{ 0x9373, 725 }, { 0x9377, 726 }, { 0x9378, 727 }, { 0x9379, 728 },
	{ 0x937d, 729 }, { 0x937e, 730 }, { 0x9381, 731 }, { 0x9387, 732 },
	{ 0x938a, 733 }, { 0x938c, 734 }, { 0x9392, 735 }, { 0x9394, 736 },
	{ 0x9396, 737 }, { 0x9399, 738 }, { 0x939a, 739 }, { 0x939c, 740 },
	{ 0x939d, 741 }, { 0x93a2, 742 }, { 0x93a4, 743 }, { 0x93aa, 744 },
	{ 0x93ad, 745 }, { 0x93ae, 746 }, { 0x93af, 747 }, { 0x93b0, 748 },
	{ 0x93b1, 749 }, { 0x93b6, 750 }, { 0x93b9, 751 }, { 0x93ba, 752 },
	{ 0x93be, 753 }, { 0x93bf, 754 }, { 0x93c1, 755 }, { 0x93c5, 756 },
	{ 0x93c6, 757 }, { 0x93c7, 758 }, { 0x93cd, 759 }, { 0x93e0, 760 },
	{ 0x93ec, 761 }, { 0x93ef, 762 }, { 0x93f1, 763 }, { 0x93f7, 764 },
	{ 0x93fa, 765 }, { 0x93fb, 766 }, { 0x93fc, 767 }, { 0x9443, 768 },
	{ 0x9446, 769 }, { 0x944d, 770 }, { 0x944e, 771 }, { 0x944f, 772 },
	{ 0x9452, 773 }, { 0x945b, 774 }, { 0x945c, 775 }, { 0x945d, 776 },
	{ 0x945f, 777 }, { 0x9467, 778 }, { 0x9468, 779 }, { 0x946a, 780 },
	{ 0x946e, 781 }, { 0x946f, 782 }, { 0x9471, 783 }, { 0x9473, 784 },
	{ 0x9477, 785 }, { 0x9478, 786 }, { 0x947a, 787 }, { 0x947b, 788 },
	{ 0x947e, 789 }, { 0x9483, 790 }, { 0x9484, 791 }, { 0x948e, 792 },
	{ 0x9492, 793 }, { 0x949e, 794 }, { 0x94a0, 795 }, { 0x94a8, 796 },
	{ 0x94aa, 797 }, { 0x94ad, 798 }, { 0x94bb, 799 }, { 0x94bc, 800 },
	{ 0x94bd, 801 }, { 0x94c2, 802 }, { 0x94c5, 803 }, { 0x94c6, 804 },
	{ 0x94c7, 805 }, { 0x94d1, 806 }, { 0x94d3, 807 }, { 0x94d4, 808 },
	{ 0x94db, 809 }, { 0x94df, 810 }, { 0x94e1, 811 }, { 0x94e4, 812 },
	{ 0x94e7, 813 }, { 0x94e9, 814 }, { 0x94ec, 815 }, { 0x94ef, 816 },
	{ 0x94f1, 817 }, { 0x94f2, 818 }, { 0x94f5, 819 }, { 0x94fc, 820 },
	{ 0x9540, 821 }, { 0x954b, 822 }, { 0x954d, 823 }, { 0x9553, 824 },
	{ 0x9555, 825 }, { 0x9557, 826 }, { 0x9558, 827 }, { 0x955b, 828 },
	{ 0x955c, 829 }, { 0x955d, 830 }, { 0x9561, 831 }, { 0x9562, 832 },
	{ 0x9569, 833 }, { 0x956e, 834 }, { 0x9573, 835 }, { 0x9574, 836 },
	{ 0x9576, 837 }, { 0x9577, 838 }, { 0x9578, 839 }, { 0x957a, 840 },
	{ 0x957b, 841 }, { 0x9583, 842 }, { 0x9589, 843 }, { 0x9590, 844 },
	{ 0x9594, 845 }, { 0x9597, 846 }, { 0x959b, 847 }, { 0x959c, 848 },
	{ 0x959e, 849 }, { 0x959f, 850 }, { 0x95a0, 851 }, { 0x95a1, 852 },
	{ 0x95a7, 853 }, { 0x95a8, 854 }, { 0x95aa, 855 }, { 0x95b1, 856 },
	{ 0x95b2, 857 }, { 0x95b6, 858 }, { 0x95b7, 859 }, { 0x95ba, 860 },
	{ 0x95bd, 861 }, { 0x95c0, 862 }, { 0x95c2, 863 }, { 0x95c3, 864 },
	{ 0x95c4, 865 }, { 0x95ca, 866 }, { 0x95cf, 867 }, { 0x95d0, 868 },
	{ 0x95d2, 869 }, { 0x95d3, 870 }, { 0x95d4, 871 }, { 0x95d6, 872 },
	{ 0x95d7, 873 }, { 0x95d9, 874 }, { 0x95db, 875 }, { 0x95e0, 876 },
	{ 0x95e2, 877 }, { 0x95e6, 878 }, { 0x95e9, 879 }, { 0x95ea, 880 },
	{ 0x95ef, 881 }, { 0x95f1, 882 }, { 0x95f3, 883 }, { 0x95fa, 884 },
	{ 0x95fb, 885 }, { 0x9640, 886 }, { 0x964b, 887 }, { 0x964c, 888 },
	{ 0x9653, 889 }, { 0x9659, 890 }, { 0x965c, 891 }, { 0x965d, 892 },
	{ 0x965f, 893 }, { 0x9666, 894 }, { 0x9668, 895 }, { 0x966b, 896 },
	{ 0x9671, 897 }, { 0x967b, 898 }, { 0x9685, 899 }, { 0x9687, 900 },
	{ 0x9688, 901 }, { 0x968b, 902 }, { 0x9696, 903 }, { 0x969c, 904 },
	{ 0x969e, 905 }, { 0x96a1, 906 }, { 0x96a2, 907 }, { 0x96a7, 908 },
	{ 0x96ac, 909 }, { 0x96af, 910 }, { 0x96b1, 911 }, { 0x96b2, 912 },
	{ 0x96b3, 913 }, { 0x96bc, 914 }, { 0x96bd, 915 }, { 0x96be, 916 },
	{ 0x96bf, 917 }, { 0x96c0, 918 }, { 0x96c2, 919 }, { 0x96c8, 920 },
	{ 0x96ca, 921 }, { 0x96cd, 922 }, { 0x96d1, 923 }, { 0x96d8, 924 },
	{ 0x96da, 925 }, { 0x96e2, 926 }, { 0x96e5, 927 }, { 0x96e9, 928 },
	{ 0x96ec, 929 }, { 0x96ee, 930 }, { 0x96f0, 931 }, { 0x96f1, 932 },
	{ 0x96f2, 933 }, { 0x96f3, 934 }, { 0x96fb, 935 }, { 0x9741, 936 },
	{ 0x9744, 937 }, { 0x9745, 938 }, { 0x9746, 939 }, { 0x974c, 940 },
	{ 0x9752, 941 }, { 0x9756, 942 }, { 0x9758, 943 }, { 0x975b, 944 },
	{ 0x975c, 945 }, { 0x975d, 946 }, { 0x9761, 947 }, { 0x9763, 948 },
	{ 0x9765, 949 }, { 0x976a, 950 }, { 0x976c, 951 }, { 0x976d, 952 },
	{ 0x9770, 953 }, { 0x9772, 954 }, { 0x9774, 955 }, { 0x9776, 956 },
	{ 0x977a, 957 }, { 0x977b, 958 }, { 0x977e, 959 }, { 0x9781, 960 },
	{ 0x9782, 961 }, { 0x9788, 962 }, { 0x978e, 963 }, { 0x9790, 964 },
	{ 0x9791, 965 }, { 0x9797, 966 }, { 0x9798, 967 }, { 0x979d, 968 },
	{ 0x97a0, 969 }, { 0x97a2, 970 }, { 0x97a4, 971 }, { 0x97a5, 972 },
	{ 0x97a6, 973 }, { 0x97a7, 974 }, { 0x97aa, 975 }, { 0x97ac, 976 },
	{ 0x97af, 977 }, { 0x97b7, 978 }, { 0x97bc, 979 }, { 0x97bf, 980 },
	{ 0x97c7, 981 }, { 0x97ca, 982 }, { 0x97cc, 983 }, { 0x97cd, 984 },
	{ 0x97ce, 985 }, { 0x97d1, 986 }, { 0x97d5, 987 }, { 0x97d6, 988 },
	{ 0x97de, 989 }, { 0x97df, 990 }, { 0x97e1, 991 }, { 0x97e2, 992 },
	{ 0x97e7, 993 }, { 0x97f0, 994 }, { 0x97f1, 995 }, { 0x97fb, 996 },
	{ 0x9841, 997 }, { 0x9848, 998 }, { 0x984a, 999 }, { 0x984e, 1000 },
	{ 0x9856, 1001 }, { 0x985a, 1002 }, { 0x985e, 1003 }, { 0x985f, 1004 },
	{ 0x9861, 1005 }, { 0x9862, 1006 }, { 0x91af, 1007 }, { 0x8b90, 1008 },
	{ 0x8ae9, 1009 }, { 0x8965, 1010 }, { 0x8bbf, 1011 }, { 0x9471, 1012 },
	{ 0x8bb5, 1013 }, { 0x8fcc, 1014 }, { 0x8f50, 1015 }, { 0x8c82, 1016 },
	{ 0x93e4, 1017 }, { 0x8dc3, 1018 }, { 0x92f7, 1019 }, { 0x97f6, 1020 },
	{ 0x927b, 1021 }, { 0x89f6, 1022 }, { 0x898e, 1023 }, { 0x8b53, 1024 },
	{ 0x8bb0, 1025 }, { 0x937b, 1026 }, { 0x88e1, 1027 }, { 0x8e7b, 1028 },
	{ 0x8aef, 1029 }, { 0x90aa, 1030 }, { 0x904e, 1031 }, { 0x937c, 1032 },
	{ 0x8bd9, 1033 }, { 0x93cb, 1034 }, { 0x8bba, 1035 }, { 0x9497, 1036 },
	{ 0x88d0, 1037 }, { 0x8e50, 1038 }, { 0x8b56, 1039 }, { 0x925f, 1040 },
	{ 0x9664, 1041 }, { 0x89ee, 1042 }, { 0x8ad7, 1043 }, { 0x8d55, 1044 },
	{ 0x966f, 1045 }, { 0x96c5, 1046 }, { 0x8abb, 1047 }, { 0x89b1, 1048 },
	{ 0x96ad, 1049 }, { 0x8bb6, 1050 }, { 0x924e, 1051 }, { 0x9383, 1052 },
	{ 0x91f0, 1053 }, { 0x8d58, 1054 }, { 0x899f, 1055 }, { 0x8aca, 1056 },
	{ 0x8a59, 1057 }, { 0x89f3, 1058 }, { 0x8b75, 1059 }, { 0x94b2, 1060 },
	{ 0x949a, 1061 }, { 0x9265, 1062 }, { 0x9560, 1063 }, { 0x8cc2, 1064 },
	{ 0x9244, 1065 }, { 0x8396, 1066 }, { 0x8dc7, 1067 }, { 0x93a6, 1068 },
	{ 0x937a, 1069 }, { 0x8c70, 1070 }, { 0x96ec, 1071 }, { 0x8d72, 1072 },
	{ 0x8abe, 1073 }, { 0x9676, 1074 }, { 0x92be, 1075 }, { 0x8bfc, 1076 },
	{ 0x904a, 1077 }, { 0x89b8, 1078 }, { 0x93d7, 1079 }, { 0x8c6b, 1080 },
	{ 0x92a7, 1081 }, { 0x8eea, 1082 }, { 0x92c1, 1083 }, { 0x97ea, 1084 },
	{ 0x94e6, 1085 }, { 0x8d96, 1086 }, { 0x95b4, 1087 }, { 0x8aa8, 1088 },
	{ 0x88e1, 1089 }, { 0x90d5, 1090 }, { 0x95df, 1091 }, { 0x91a8, 1092 },
	{ 0x919b, 1093 }, { 0x91f3, 1094 }, { 0x9682, 1095 }, { 0x9474, 1096 },
	{ 0x8cdb, 1097 }, { 0x8b77, 1098 }, { 0x8b92, 1099 }, { 0x94c9, 1100 },
	{ 0x89d8, 1101 }, { 0x8d52, 1102 }, { 0x9684, 1103 }, { 0x9c70, 1104 },
	{ 0x9c6a, 1105 }, { 0x8d62, 1106 }, { 0x9866, 1107 }, { 0x94e2, 1108 },
	{ 0x9849, 1109 }, { 0x9755, 1110 }, { 0x89fb, 1111 }, { 0x94de, 1112 },
	{ 0x90c4, 1113 }, { 0x8ce5, 1114 }, { 0x815b, 1115 }, { 0x95c7, 1116 },
	{ 0x967d, 1117 }, { 0x0, 1118 }, { 0x0, 1119 }, { 0x0, 1120 },
	{ 0x0, 1121 }, { 0x0, 1122 }, { 0x0, 1123 }, { 0x0, 1124 },
	{ 0x0, 1125 }, { 0x0, 1126 }, { 0x0, 1127 }, { 0x0, 1128 },
	{ 0x0, 1129 }, { 0x0, 1130 }, { 0x0, 1131 }, { 0x0, 1132 },
	{ 0x0, 1133 }, { 0x0, 1134 }, { 0x0, 1135 }, { 0x0, 1136 },
	{ 0x0, 1137 }, { 0x0, 1138 }, { 0x0, 1139 }, { 0x0, 1140 },
	{ 0x0, 1141 }, { 0x0, 1142 }, { 0x0, 1143 }, { 0x0, 1144 },
	{ 0x0, 1145 }, { 0x0, 1146 }, { 0x0, 1147 }, { 0x0, 1148 },
	{ 0x0, 1149 }, { 0x0, 1150 }, { 0x0, 1151 }, { 0x0, 1152 },
	{ 0x0, 1153 }, { 0x0, 1154 }, { 0x0, 1155 }, { 0x0, 1156 },
	{ 0x0, 1157 }, { 0x0, 1158 }, { 0x829f, 1159 }, { 0x82a0, 1160 },
	{ 0x82a1, 1161 }, { 0x82a2, 1162 }, { 0x82a3, 1163 }, { 0x82a4, 1164 },
	{ 0x82a5, 1165 }, { 0x82a6, 1166 }, { 0x82a7, 1167 }, { 0x82a8, 1168 },
	{ 0x82a9, 1169 }, { 0x82aa, 1170 }, { 0x82ab, 1171 }, { 0x82ac, 1172 },
	{ 0x82ad, 1173 }, { 0x82ae, 1174 }, { 0x82af, 1175 }, { 0x82b0, 1176 },
	{ 0x82b1, 1177 }, { 0x82b2, 1178 }, { 0x82b3, 1179 }, { 0x82b4, 1180 },
	{ 0x82b5, 1181 }, { 0x82b6, 1182 }, { 0x82b7, 1183 }, { 0x82b8, 1184 },
	{ 0x82b9, 1185 }, { 0x82ba, 1186 }, { 0x82bb, 1187 }, { 0x82bc, 1188 },
	{ 0x82bd, 1189 }, { 0x82be, 1190 }, { 0x82bf, 1191 }, { 0x82c0, 1192 },
	{ 0x82c1, 1193 }, { 0x82c2, 1194 }, { 0x82c3, 1195 }, { 0x82c4, 1196 },
	{ 0x82c5, 1197 }, { 0x82c6, 1198 }, { 0x82c7, 1199 }, { 0x82c8, 1200 },
	{ 0x82c9, 1201 }, { 0x82ca, 1202 }, { 0x82cb, 1203 }, { 0x82cc, 1204 },
	{ 0x82cd, 1205 }, { 0x82ce, 1206 }, { 0x82cf, 1207 }, { 0x82d0, 1208 },
	{ 0x82d1, 1209 }, { 0x82d2, 1210 }, { 0x82d3, 1211 }, { 0x82d4, 1212 },
	{ 0x82d5, 1213 }, { 0x82d6, 1214 }, { 0x82d7, 1215 }, { 0x82d8, 1216 },
	{ 0x82d9, 1217 }, { 0x82da, 1218 }, { 0x82db, 1219 }, { 0x82dc, 1220 },
	{ 0x82dd, 1221 }, { 0x82de, 1222 }, { 0x82df, 1223 }, { 0x82e0, 1224 },
	{ 0x82e1, 1225 }, { 0x82e2, 1226 }, { 0x82e3, 1227 }, { 0x82e4, 1228 },
	{ 0x82e5, 1229 }, { 0x82e6, 1230 }, { 0x82e7, 1231 }, { 0x82e8, 1232 },
	{ 0x82e9, 1233 }, { 0x82ea, 1234 }, { 0x82eb, 1235 }, { 0x82ec, 1236 },
	{ 0x82ed, 1237 }, { 0x82ee, 1238 }, { 0x82ef, 1239 }, { 0x82f0, 1240 },
	{ 0x82f1, 1241 }, { 0x8340, 1242 }, { 0x8341, 1243 }, { 0x8342, 1244 },
	{ 0x8343, 1245 }, { 0x8344, 1246 }, { 0x8345, 1247 }, { 0x8346, 1248 },
	{ 0x8347, 1249 }, { 0x8348, 1250 }, { 0x8349, 1251 }, { 0x834a, 1252 },
	{ 0x834b, 1253 }, { 0x834c, 1254 }, { 0x834d, 1255 }, { 0x834e, 1256 },
	{ 0x834f, 1257 }, { 0x8350, 1258 }, { 0x8351, 1259 }, { 0x8352, 1260 },
	{ 0x8353, 1261 }, { 0x8354, 1262 }, { 0x8355, 1263 }, { 0x8356, 1264 },
	{ 0x8357, 1265 }, { 0x8358, 1266 }, { 0x8359, 1267 }, { 0x835a, 1268 },
	{ 0x835b, 1269 }, { 0x835c, 1270 }, { 0x835d, 1271 }, { 0x835e, 1272 },
	{ 0x835f, 1273 }, { 0x8360, 1274 }, { 0x8361, 1275 }, { 0x8362, 1276 },
	{ 0x8363, 1277 }, { 0x8364, 1278 }, { 0x8365, 1279 }, { 0x8366, 1280 },
	{ 0x8367, 1281 }, { 0x8368, 1282 }, { 0x8369, 1283 }, { 0x836a, 1284 },
	{ 0x836b, 1285 }, { 0x836c, 1286 }, { 0x836d, 1287 }, { 0x836e, 1288 },
	{ 0x836f, 1289 }, { 0x8370, 1290 }, { 0x8371, 1291 }, { 0x8372, 1292 },
	{ 0x8373, 1293 }, { 0x8374, 1294 }, { 0x8375, 1295 }, { 0x8376, 1296 },
	{ 0x8377, 1297 }, { 0x8378, 1298 }, { 0x8379, 1299 }, { 0x837a, 1300 },
	{ 0x837b, 1301 }, { 0x837c, 1302 }, { 0x837d, 1303 }, { 0x837e, 1304 },
	{ 0x8380, 1305 }, { 0x8381, 1306 }, { 0x8382, 1307 }, { 0x8383, 1308 },
	{ 0x8384, 1309 }, { 0x8385, 1310 }, { 0x8386, 1311 }, { 0x8387, 1312 },
	{ 0x8388, 1313 }, { 0x8389, 1314 }, { 0x838a, 1315 }, { 0x838b, 1316 },
	{ 0x838c, 1317 }, { 0x838d, 1318 }, { 0x838e, 1319 }, { 0x838f, 1320 },
	{ 0x8390, 1321 }, { 0x8391, 1322 }, { 0x8392, 1323 }, { 0x8393, 1324 },
	{ 0x8394, 1325 }, { 0x8395, 1326 }, { 0x8396, 1327 }, { 0x824f, 1328 },
	{ 0x8250, 1329 }, { 0x8251, 1330 }, { 0x8252, 1331 }, { 0x8253, 1332 },
	{ 0x8254, 1333 }, { 0x8255, 1334 }, { 0x8256, 1335 }, { 0x8257, 1336 },
	{ 0x8258, 1337 }, { 0x8260, 1338 }, { 0x8261, 1339 }, { 0x8262, 1340 },
	{ 0x8263, 1341 }, { 0x8264, 1342 }, { 0x8265, 1343 }, { 0x8266, 1344 },
	{ 0x8267, 1345 }, { 0x8268, 1346 }, { 0x8269, 1347 }, { 0x826a, 1348 },
	{ 0x826b, 1349 }, { 0x826c, 1350 }, { 0x826d, 1351 }, { 0x826e, 1352 },
	{ 0x826f, 1353 }, { 0x8270, 1354 }, { 0x8271, 1355 }, { 0x8272, 1356 },
	{ 0x8273, 1357 }, { 0x8274, 1358 }, { 0x8275, 1359 }, { 0x8276, 1360 },
	{ 0x8277, 1361 }, { 0x8278, 1362 }, { 0x8279, 1363 }, { 0x8141, 1364 },
	{ 0x8142, 1365 }, { 0x8143, 1366 }, { 0x8144, 1367 }, { 0x8145, 1368 },
	{ 0x8146, 1369 }, { 0x8148, 1370 }, { 0x8149, 1371 }, { 0x8158, 1372 },
	{ 0x815b, 1373 }, { 0x815e, 1374 }, { 0x815f, 1375 }, { 0x8160, 1376 },
	{ 0x8163, 1377 }, { 0x8167, 1378 }, { 0x8168, 1379 }, { 0x8169, 1380 },
	{ 0x816a, 1381 }, { 0x8175, 1382 }, { 0x8176, 1383 }, { 0x8177, 1384 },
	{ 0x8178, 1385 }, { 0x818f, 1386 }, { 0x8193, 1387 }, { 0x8195, 1388 },
	{ 0x81a6, 1389 }, { 0x81f4, 1390 }
};

// Address: 0x001F8640
FontWidth g_latinWidths[LATIN_WIDTHS] = {
	{ 0x21, 1, 4, 0xd },
	{ 0x22, 2, -1, -1 },
	{ 0x23, 3, -1, -1 },
	{ 0x24, 4, -1, -1 },
	{ 0x25, 5, -1, -1 },
	{ 0x26, 6, -1, -1 },
	{ 0x27, 7, 0x81, 0xb },
	{ 0x28, 8, -1, -1 },
	{ 0x29, 9, -1, -1 },
	{ 0x2a, 0xa, -1, -1 },
	{ 0x2b, 0xb, -1, -1 },
	{ 0x2c, 0xc, -1, -1 },
	{ 0x2d, 0xd, -1, -1 },
	{ 0x2e, 0xe, -1, -1 },
	{ 0x2f, 0xf, -1, -1 },
	{ 0x30, 0x10, -1, -1 },
	{ 0x31, 0x11, 0x59, 0xe },
	{ 0x32, 0x12, -1, -1 },
	{ 0x33, 0x13, -1, -1 },
	{ 0x34, 0x14, -1, -1 },
	{ 0x35, 0x15, -1, -1 },
	{ 0x36, 0x16, -1, -1 },
	{ 0x37, 0x17, -1, -1 },
	{ 0x38, 0x18, -1, -1 },
	{ 0x39, 0x19, -1, -1 },
	{ 0x3a, 0x1a, 0x19, 0xd },
	{ 0x3b, 0x1b, 0x2e, 0xd },
	{ 0x3c, 0x1c, -1, -1 },
	{ 0x3d, 0x1d, -1, -1 },
	{ 0x3e, 0x1e, -1, -1 },
	{ 0x3f, 0x1f, -1, -1 },
	{ 0x40, 0x20, -1, -1 },
	{ 0x41, 0x21, -1, -1 },
	{ 0x42, 0x22, -1, -1 },
	{ 0x43, 0x23, -1, -1 },
	{ 0x44, 0x24, -1, -1 },
	{ 0x45, 0x25, -1, -1 },
	{ 0x46, 0x26, -1, -1 },
	{ 0x47, 0x27, -1, -1 },
	{ 0x48, 0x28, -1, -1 },
	{ 0x49, 0x29, 0x58, 0xd },
	{ 0x4a, 0x2a, -1, -1 },
	{ 0x4b, 0x2b, -1, -1 },
	{ 0x4c, 0x2c, -1, -1 },
	{ 0x4d, 0x2d, -1, -1 },
	{ 0x4e, 0x2e, -1, -1 },
	{ 0x4f, 0x2f, -1, -1 },
	{ 0x50, 0x30, -1, -1 },
	{ 0x51, 0x31, -1, -1 },
	{ 0x52, 0x32, -1, -1 },
	{ 0x53, 0x33, -1, -1 },
	{ 0x54, 0x34, -1, -1 },
	{ 0x55, 0x35, -1, -1 },
	{ 0x56, 0x36, -1, -1 },
	{ 0x57, 0x37, -1, -1 },
	{ 0x58, 0x38, -1, -1 },
	{ 0x59, 0x39, -1, -1 },
	{ 0x5a, 0x3a, -1, -1 },
	{ 0x5b, 0x3b, -1, -1 },
	{ 0x5d, 0x3c, -1, -1 },
	{ 0x5e, 0x3d, -1, -1 },
	{ 0x5f, 0x3e, -1, -1 },
	{ 0x60, 0x3f, -1, -1 },
	{ 0x61, 0x40, -1, -1 },
	{ 0x62, 0x41, -1, -1 },
	{ 0x63, 0x42, -1, -1 },
	{ 0x64, 0x43, -1, -1 },
	{ 0x65, 0x44, -1, -1 },
	{ 0x66, 0x45, 0xaa, 0x13 },
	{ 0x67, 0x46, -1, -1 },
	{ 0x68, 0x47, -1, -1 },
	{ 0x69, 0x48, 0xeb, 0xd },
	{ 0x6a, 0x49, 1, 0x11 },
	{ 0x6b, 0x4a, -1, -1 },
	{ 0x6c, 0x4b, 0x2e, 0xd },
	{ 0x6d, 0x4c, -1, -1 },
	{ 0x6e, 0x4d, -1, -1 },
	{ 0x6f, 0x4e, -1, -1 },
	{ 0x70, 0x4f, -1, -1 },
	{ 0x71, 0x50, -1, -1 },
	{ 0x72, 0x51, -1, -1 },
	{ 0x73, 0x52, -1, -1 },
	{ 0x74, 0x53, -1, -1 },
	{ 0x75, 0x54, -1, -1 },
	{ 0x76, 0x55, -1, -1 },
	{ 0x77, 0x56, -1, -1 },
	{ 0x78, 0x57, -1, -1 },
	{ 0x79, 0x58, -1, -1 },
	{ 0x7a, 0x59, -1, -1 },
	{ 0xa1, 0x5a, -1, -1 },
	{ 0xa7, 0x5b, -1, -1 },
	{ 0xa8, 0x5c, -1, -1 },
	{ 0xa9, 0x5d, -1, -1 },
	{ 0xaa, 0x5e, -1, -1 },
	{ 0xac, 0x5f, -1, -1 },
	{ 0xad, 0x60, -1, -1 },
	{ 0xae, 0x61, -1, -1 },
	{ 0xaf, 0x62, -1, -1 },
	{ 0xb0, 0x63, -1, -1 },
	{ 0xb1, 0x64, -1, -1 },
	{ 0xb2, 0x65, -1, -1 },
	{ 0xb3, 0x66, -1, -1 },
	{ 0xb4, 0x67, -1, -1 },
	{ 0xb7, 0x68, -1, -1 },
	{ 0xb8, 0x69, -1, -1 },
	{ 0xb9, 0x6a, -1, -1 },
	{ 0xba, 0x6b, -1, -1 },
	{ 0xbc, 0x6c, -1, -1 },
	{ 0xbd, 0x6d, -1, -1 },
	{ 0xbe, 0x6e, -1, -1 },
	{ 0xbf, 0x6f, -1, -1 },
	{ 0xc0, 0x70, -1, -1 },
	{ 0xc2, 0x71, -1, -1 },
	{ 0xc4, 0x72, -1, -1 },
	{ 0xc6, 0x73, -1, -1 },
	{ 0xc7, 0x74, -1, -1 },
	{ 0xc8, 0x75, -1, -1 },
	{ 0xc9, 0x76, -1, -1 },
	{ 0xcb, 0x77, -1, -1 },
	{ 0xcc, 0x78, -1, -1 },
	{ 0xcd, 0x79, -1, -1 },
	{ 0xce, 0x7a, -1, -1 },
	{ 0xcf, 0x7b, -1, -1 },
	{ 0xd1, 0x7c, -1, -1 },
	{ 0xd2, 0x7d, -1, -1 },
	{ 0xd3, 0x7e, -1, -1 },
	{ 0xd4, 0x7f, -1, -1 },
	{ 0xd6, 0x80, -1, -1 },
	{ 0xd7, 0x81, -1, -1 },
	{ 0xd8, 0x82, -1, -1 },
	{ 0xd9, 0x83, -1, -1 },
	{ 0xda, 0x84, -1, -1 },
	{ 0xdb, 0x85, -1, -1 },
	{ 0xdc, 0x86, -1, -1 },
	{ 0xdf, 0x87, -1, -1 },
	{ 0xe0, 0x88, -1, -1 },
	{ 0xe2, 0x89, -1, -1 },
	{ 0xe4, 0x8a, -1, -1 },
	{ 0xe6, 0x8b, -1, -1 },
	{ 0xe7, 0x8c, -1, -1 },
	{ 0xe8, 0x8d, -1, -1 },
	{ 0xe9, 0x8e, -1, -1 },
	{ 0xea, 0x8f, -1, -1 },
	{ 0xeb, 0x90, -1, -1 },
	{ 0xee, 0x91, -1, -1 },
	{ 0xef, 0x92, -1, -1 },
	{ 0xf1, 0x93, -1, -1 },
	{ 0xf2, 0x94, -1, -1 },
	{ 0xf3, 0x95, -1, -1 },
	{ 0xf4, 0x96, -1, -1 },
	{ 0xf6, 0x97, -1, -1 },
	{ 0xf8, 0x98, -1, -1 },
	{ 0xf9, 0x99, -1, -1 },
	{ 0xfa, 0x9a, -1, -1 },
	{ 0xfb, 0x9b, -1, -1 },
	{ 0xfc, 0x9c, -1, -1 },
	// The European game's five extra characters, blank in the other discs' font
	{ 0xc1, 0x9d, -1, -1 },
	{ 0xe1, 0x9e, -1, -1 },
	{ 0xec, 0x9f, -1, -1 },
	{ 0xed, 0xa0, -1, -1 },
	{ 0xa2, 0xa1, -1, -1 },   // oe
	// A PlayStation pad's cross, circle, square and triangle, from the HD font
	{ 1, 0x9d, 105, 24 },
	{ 2, 0x9d, 131, 24 },
	{ 3, 0x9d, 157, 24 },
	{ 4, 0x9d, 183, 24 }
};

// Address: 0x001F8B20
FontSheet g_fontSheets[2] = {
	{ 4, 0, 512.0f, 0x169, 26.0f, 26.0f, 0x13, 0x13, 0.05078125f, 0.05078125f },
	{ 2, 4, 256.0f, 0x54, 21.0f, 34.0f, 0xc, 7, 0.08203125f, 0.1328125f }
};

// Address: 0x001F8B70
WORD g_codeRangeBounds[8] = { 0, 0x8240, 0x829f, 0x8340, 0x8890, 0x21, 0xa1, 0 };

// Address: 0x001F8B80
int g_glyphRangeStart[7] = { 0x553, 0x52f, 0x486, 0x4d9, 0, 0, 0x59 };
