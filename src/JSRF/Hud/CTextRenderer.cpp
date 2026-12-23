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
	if (g_drawFactory->createChild(0x140, 0, &this->quad) < 0) {
		this->quad = NULL;
	}
	for (int sheet = 0; sheet < 2; sheet++) {
		const FontSheet * font = &g_fontSheets[sheet];
		for (int page = 0; page < font->pages; page++) {
			this->buffers[0][sheet].count[page] = 0;
			this->buffers[0][sheet].texture[page] = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_MARKFONTORDEFAULT, font->firstFile + page, 0, 0));
			this->buffers[1][sheet].count[page] = 0;
			this->buffers[1][sheet].texture[page] = g_textureSlots.getTexIndex((UINT)(size_t)FileGet(eFILETYPE_MARKFONTORDEFAULT, font->firstFile + page, 0, 0));
		}
	}
	this->queuedCount_MAYBE[0] = 0;
	this->queuedCount_MAYBE[1] = 0;
}

// Address: 0x0003CA20
// Queues the glyph of a Shift-JIS code. Glyphs past the page's limit are dropped.
void CTextRenderer::AddJapaneseGlyph(WORD code) {
	int glyph;
	int range = CodeRange(code);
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
	missing -= g_SaveData.GetSoulCount();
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
void CTextRenderer::DrawTextEx(float x, float y, float depth, D3DCOLOR colour, float scaleX, float scaleY, char * str) {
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
						this->quad->SetScale(z, 0);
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
								this->quad->SetScale(z, 0);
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
		this->queuedCount_MAYBE[this->strIndex] = 0;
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
inline int CTextRenderer::FindGlyphAbove(WORD code) {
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

// Address: 0x001F8B20
FontSheet g_fontSheets[2] = {
	{ 4, 0, 512.0f, 0x169, 26.0f, 26.0f, 0x13, 0x13, 0.05078125f, 0.05078125f },
	{ 2, 4, 256.0f, 0x54, 21.0f, 34.0f, 0xc, 7, 0.08203125f, 0.1328125f }
};

// Address: 0x001F8B70
WORD g_codeRangeBounds[8] = { 0, 0x8240, 0x829f, 0x8340, 0x8890, 0x21, 0xa1, 0 };

// Address: 0x001F8B80
int g_glyphRangeStart[7] = { 0x553, 0x52f, 0x486, 0x4d9, 0, 0, 0x59 };
