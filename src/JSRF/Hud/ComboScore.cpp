/* A window with three numbers of the owner (GetPlayerWord 0xD, 0xE and 0xF), two of four digits and one of eight. It
slides in from the left by slide and fades by alpha (the first two numbers) and alpha2 (the third). */

#include "ComboScore.hpp"
#include "HudEdge.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x0021FEF0
// Glyph x positions of the first, second and third number
static GlyphPosition g_firstNumberGlyphs[4] = {
	{ 51.0f, 79.0f }, { 67.0f, 79.0f }, { 83.0f, 79.0f }, { 99.0f, 79.0f },
};
// Address: 0x0021FF10
static GlyphPosition g_secondNumberGlyphs[4] = {
	{ 131.0f, 79.0f }, { 147.0f, 79.0f }, { 163.0f, 79.0f }, { 179.0f, 79.0f },
};
// Address: 0x0021FF30
static GlyphPosition g_thirdNumberGlyphs[8] = {
	{ 91.0f, 79.0f }, { 107.0f, 79.0f }, { 123.0f, 79.0f }, { 139.0f, 79.0f },
	{ 155.0f, 79.0f }, { 171.0f, 79.0f }, { 187.0f, 79.0f }, { 203.0f, 79.0f },
};

// Address: 0x000FFB90
CComboScore::CComboScore(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int row, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->kind = row;
	this->quad = NULL;
	this->trickScore = 0;
	this->multiplier = 0;
	this->comboScore = 0;
	this->slide = 0.0f;
	this->alpha2 = 0.0f;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->shownTrickScore = this->trickScore = owner->GetPlayerWord(ePLAYERWORD_TRICKSCORE);
	this->shownMultiplier = this->multiplier = owner->GetPlayerWord(ePLAYERWORD_MULTIPLIER);
	this->shownComboScore = this->comboScore = owner->GetPlayerWord(ePLAYERWORD_COMBOSCORE);
	WriteDigits(this->trickScore, 4, this->trickDigits, -1);
	WriteDigits(this->multiplier, 4, this->multiplierDigits, -1);
	WriteDigits(this->comboScore, 8, this->comboDigits, -1);
	this->state = STATE_NEW;
	this->counter = 0;
	this->alpha = 1.0f;
	if (g_drawFactory->CreateQuadBatch(16, 0, &this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));
	}
}

// Address: 0x000FFD10
CComboScore::~CComboScore() {
	SAFE_RELEASE(this->quad);
}

// Address: 0x000FFD70
// A new number slides the window in again. States: 0 start, 2 slide in, 1 fade in the third number, 3 wait 120
// frames, 4 slide in again, 5 fade out, 6 delete.
void CComboScore::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		this->trickScore = owner->GetPlayerWord(ePLAYERWORD_TRICKSCORE);
		this->multiplier = owner->GetPlayerWord(ePLAYERWORD_MULTIPLIER);
		this->comboScore = owner->GetPlayerWord(ePLAYERWORD_COMBOSCORE);
		if (this->trickScore != this->shownTrickScore || this->multiplier != this->shownMultiplier || this->comboScore != this->shownComboScore) {
			this->shownTrickScore = this->trickScore;
			this->shownMultiplier = this->multiplier;
			this->shownComboScore = this->comboScore;
			WriteDigits(this->trickScore, 4, this->trickDigits, -1);
			WriteDigits(this->multiplier, 4, this->multiplierDigits, -1);
			WriteDigits(this->comboScore, 8, this->comboDigits, -1);
			this->counter = 0;
			this->alpha = 1.0f;
			this->slide = 0.0f;
			if (this->state >= STATE_WAITS) {
				this->state = STATE_SLIDES_AGAIN;
			}
		}
		switch (this->state) {
		case STATE_NEW:
			this->counter = 0;
			this->alpha = 1.0f;
			this->slide = 0.0f;
			this->alpha2 = 0.0f;
			this->state = STATE_SLIDES_IN;
		case STATE_SLIDES_IN:
			this->slide += 0.1f;
			if (this->slide >= 1.0f) {
				this->slide = 1.0f;
				this->state = STATE_SUM_FADES_IN;
			}
			break;
		case STATE_SUM_FADES_IN:
			this->alpha2 += 0.1f;
			if (this->alpha2 >= 1.0f) {
				this->alpha2 = 1.0f;
				this->state = STATE_WAITS;
			}
			break;
		case STATE_WAITS:
			this->counter++;
			if (this->counter > 0x78) {
				this->state = STATE_FADES_OUT;
			}
			break;
		case STATE_SLIDES_AGAIN:
			this->slide += 0.1f;
			if (this->slide >= 1.0f) {
				this->slide = 1.0f;
				this->state = STATE_WAITS;
			}
			break;
		case STATE_FADES_OUT:
			this->alpha -= (1.0f / 30.0f);
			if (this->alpha < 0.0f) {
				this->alpha = 0.0f;
				this->state = STATE_ENDS;
			}
			break;
		case STATE_ENDS:
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			break;
		}
	}
}

// Address: 0x000FFFD0
// Draws the numbers and the label while the owner's partFlags has bit 8
void CComboScore::DrawListDefault(unsigned phase) {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		switch (phase) {
		case eDRAWPHASE_OPAQUE1:
		case eDRAWPHASE_SORTED1:
		case eDRAWPHASE_OPAQUE2:
		case eDRAWPHASE_SORTED2:
			if (this->alpha > 0.0f) {
				DWORD colour = rint(this->alpha * 255.0f) << 24 | 0xE6C800;
				DWORD colour2;
				if (this->alpha2 < 1.0f) {
					colour2 = rint(this->alpha2 * 255.0f) << 24 | 0xE6C800;
				} else {
					colour2 = colour;
				}
				if (owner->partFlags & eWINDOWPART_COMBOSCORE) {
					BOOL blend = g_alphaBlendEnabled;
					SET_ALPHA_BLEND(TRUE);
					SET_TEXTURE(0, this->texIndex);
					SET_TEXTURE(1, -1);
					if (this->quad->BeginBatch() >= 0) {
						for (int i = 0; i < 4; i++) {
							if (this->trickDigits[i] != -1) {
								this->vertices[0].colour = colour;
								this->vertices[1].colour = colour;
								this->vertices[2].colour = colour;
								this->vertices[3].colour = colour;
								this->vertices[0].x = g_firstNumberGlyphs[i].x - (g_firstNumberGlyphs[0].x + g_thirdNumberGlyphs[5].x + 16.0f) * (1.0f - this->slide);
								this->vertices[0].y = g_textRowPositions[this->kind][1];
								this->vertices[1].x = this->vertices[0].x + 16.0f;
								this->vertices[1].y = this->vertices[0].y;
								this->vertices[2].x = this->vertices[0].x;
								this->vertices[2].y = this->vertices[0].y + 19.0f;
								this->vertices[3].x = this->vertices[0].x + 16.0f;
								this->vertices[3].y = this->vertices[0].y + 19.0f;
								this->vertices[0].u = g_hudDigitGlyphs[this->trickDigits[i]].u0;
								this->vertices[0].v = g_hudDigitGlyphs[this->trickDigits[i]].v0;
								this->vertices[1].u = g_hudDigitGlyphs[this->trickDigits[i]].u1;
								this->vertices[1].v = g_hudDigitGlyphs[this->trickDigits[i]].v0;
								this->vertices[2].u = g_hudDigitGlyphs[this->trickDigits[i]].u0;
								this->vertices[2].v = g_hudDigitGlyphs[this->trickDigits[i]].v1;
								this->vertices[3].u = g_hudDigitGlyphs[this->trickDigits[i]].u1;
								this->vertices[3].v = g_hudDigitGlyphs[this->trickDigits[i]].v1;
								HudWriteQuad(this->quad, this->vertices, eQUADSOURCE_FOURCORNERS, HudDx(-1));
							}
							if (this->multiplierDigits[i] != -1) {
								this->vertices[0].colour = colour;
								this->vertices[1].colour = colour;
								this->vertices[2].colour = colour;
								this->vertices[3].colour = colour;
								this->vertices[0].x = g_secondNumberGlyphs[i].x - (g_firstNumberGlyphs[0].x + g_thirdNumberGlyphs[5].x + 16.0f) * (1.0f - this->slide);
								this->vertices[0].y = g_textRowPositions[this->kind][1];
								this->vertices[1].x = this->vertices[0].x + 16.0f;
								this->vertices[1].y = this->vertices[0].y;
								this->vertices[2].x = this->vertices[0].x;
								this->vertices[2].y = this->vertices[0].y + 19.0f;
								this->vertices[3].x = this->vertices[0].x + 16.0f;
								this->vertices[3].y = this->vertices[0].y + 19.0f;
								this->vertices[0].u = g_hudDigitGlyphs[this->multiplierDigits[i]].u0;
								this->vertices[0].v = g_hudDigitGlyphs[this->multiplierDigits[i]].v0;
								this->vertices[1].u = g_hudDigitGlyphs[this->multiplierDigits[i]].u1;
								this->vertices[1].v = g_hudDigitGlyphs[this->multiplierDigits[i]].v0;
								this->vertices[2].u = g_hudDigitGlyphs[this->multiplierDigits[i]].u0;
								this->vertices[2].v = g_hudDigitGlyphs[this->multiplierDigits[i]].v1;
								this->vertices[3].u = g_hudDigitGlyphs[this->multiplierDigits[i]].u1;
								this->vertices[3].v = g_hudDigitGlyphs[this->multiplierDigits[i]].v1;
								HudWriteQuad(this->quad, this->vertices, eQUADSOURCE_FOURCORNERS, HudDx(-1));
							}
						}
						if (this->alpha2 > 0.0f) {
							for (int i = 0; i < 8; i++) {
								if (this->comboDigits[i] != -1) {
									this->vertices[0].colour = colour2;
									this->vertices[1].colour = colour2;
									this->vertices[2].colour = colour2;
									this->vertices[3].colour = colour2;
									this->vertices[0].x = g_thirdNumberGlyphs[i].x;
									this->vertices[0].y = g_textRowPositions[this->kind][1] + 28.0f;
									this->vertices[1].x = this->vertices[0].x + 16.0f;
									this->vertices[1].y = this->vertices[0].y;
									this->vertices[2].x = this->vertices[0].x;
									this->vertices[2].y = this->vertices[0].y + 19.0f;
									this->vertices[3].x = this->vertices[0].x + 16.0f;
									this->vertices[3].y = this->vertices[0].y + 19.0f;
									this->vertices[0].u = g_hudDigitGlyphs[this->comboDigits[i]].u0;
									this->vertices[0].v = g_hudDigitGlyphs[this->comboDigits[i]].v0;
									this->vertices[1].u = g_hudDigitGlyphs[this->comboDigits[i]].u1;
									this->vertices[1].v = g_hudDigitGlyphs[this->comboDigits[i]].v0;
									this->vertices[2].u = g_hudDigitGlyphs[this->comboDigits[i]].u0;
									this->vertices[2].v = g_hudDigitGlyphs[this->comboDigits[i]].v1;
									this->vertices[3].u = g_hudDigitGlyphs[this->comboDigits[i]].u1;
									this->vertices[3].v = g_hudDigitGlyphs[this->comboDigits[i]].v1;
									HudWriteQuad(this->quad, this->vertices, eQUADSOURCE_FOURCORNERS, HudDx(-1));
								}
							}
						}
						this->saved = this->quad->EndBatch();
						this->quad->SetDepth(1.4f, 0.0f);
						this->quad->DrawQuads(this->saved);
					}
					drawText(HudDx(-1) + 115.0f - (g_firstNumberGlyphs[0].x + g_thirdNumberGlyphs[5].x + 16.0f) * (1.0f - this->slide),
					         HudDy(-1) + g_textRowPositions[this->kind][1], 1.1f, colour, 0.7f, 0.7f, "\x82\x77");
					SET_ALPHA_BLEND(blend);
				}
			}
			break;
		case eDRAWPHASE_DEPTH1:
		case eDRAWPHASE_DEPTH2:
			this->m_fZ = 0.9f;
			break;
		}
	}
}

// Address: 0x0021FF70
float g_unusedCounterPairs[6] = {
	50.0f, 25.0f, 100.0f, 50.0f, 150.0f, 75.0f
};
