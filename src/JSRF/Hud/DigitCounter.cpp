/* A four-digit number of the owner that slides in when it changes */

#include "DigitCounter.hpp"
#include "HudEdge.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x00101BE0
// Deletes itself if g_drawFactory can't make a quad object
CDigitCounter::CDigitCounter(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->kind = kind;
	this->quad = NULL;
	this->shown = 0;
	this->value = 0;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->shown = this->value = owner->GetPlayerWord(10);
	WriteDigits(this->value, 4, this->digits, 0);
	this->state = 0;
	this->alpha = 1.0f;
	this->slide = 0.0f;
	if (g_drawFactory->createChild(5, 0, &this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));
		for (int i = 0; i < 4; i++) {
			this->vertices[i].colour = -1;
			this->vertices[i].specular_MAYBE = 0xFFFFFF;
			this->frame[i].colour = -1;
			this->frame[i].specular_MAYBE = 0xFFFFFF;
		}
		this->frame[0].u = g_hudFrameGlyph.u0;
		this->frame[0].v = g_hudFrameGlyph.v0;
		this->frame[1].u = g_hudFrameGlyph.u1;
		this->frame[1].v = g_hudFrameGlyph.v0;
		this->frame[2].u = g_hudFrameGlyph.u0;
		this->frame[2].v = g_hudFrameGlyph.v1;
		this->frame[3].u = g_hudFrameGlyph.u1;
		this->frame[3].v = g_hudFrameGlyph.v1;
	}
}

// Address: 0x00101D60
CDigitCounter::~CDigitCounter() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x00101DC0
// A new number slides the counter in again. States: 0 start, 2 slide in, 3 wait 120 frames, 5 fade out, 6 delete.
void CDigitCounter::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		this->value = owner->GetPlayerWord(10);
		if (this->value != this->shown) {
			this->counter = 0;
			this->alpha = 1.0f;
			if (this->state > 3) {
				this->state = 3;
			}
			this->shown = this->value;
			WriteDigits(this->value, 4, this->digits, 0);
		}
		switch (this->state) {
		case 0:
			this->counter = 0;
			this->alpha = 1.0f;
			this->slide = 0.0f;
			this->state = 2;
		case 2:
			this->slide += 0.1f;
			if (this->slide >= 1.0f) {
				this->slide = 1.0f;
				this->state = 3;
				return;
			}
			break;
		case 3:
			this->counter++;
			if (this->counter > 0x78) {
				this->state = 5;
				return;
			}
			break;
		case 5:
			this->alpha -= (1.0f / 30.0f);
			if (this->alpha < 0.0f) {
				this->alpha = 0.0f;
				this->state = 6;
				return;
			}
			break;
		case 6:
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			break;
		}
	}
}

// Address: 0x00101F20
// Draws the digits and the label while the owner's partFlags has bit 29
void CDigitCounter::DrawListDefault(unsigned phase) {
	CActBase * owner = g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		switch (phase) {
		case 0:
		case 3:
		case 5:
		case 8:
			if (this->alpha > 0.0f && (((CMissionWindow *)owner)->partFlags & 0x20000000)) {
				DWORD colour = rint(this->alpha * 255.0f) << 24 | 0xFFFFFF;
				BOOL blend = g_alphaBlendEnabled;
				if (g_alphaBlendEnabled != TRUE) {
					g_alphaBlendEnabled = TRUE;
					g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
				}
				if (g_texIndexPerStage[0] != this->texIndex) {
					g_texIndexPerStage[0] = this->texIndex;
					g_pMGameGLInterface->setTextureByIndex(0, this->texIndex);
				}
				if (g_texIndexPerStage[1] != -1) {
					g_texIndexPerStage[1] = -1;
					g_pMGameGLInterface->setTextureByIndex(1, -1);
				}
				if (this->quad->BeginBatch() >= 0) {
					for (int i = 0; i < 4; i++) {
						this->vertices[0].colour = colour;
						this->vertices[1].colour = colour;
						this->vertices[2].colour = colour;
						this->vertices[3].colour = colour;
						this->vertices[0].x = g_hudSlotPositions_MAYBE[i][0] - (g_labelFrameWidth + 19.0f) * (1.0f - this->slide);
						this->vertices[0].y = g_textRowPositions_MAYBE[this->kind][1];
						this->vertices[1].x = this->vertices[0].x + 16.0f;
						this->vertices[1].y = this->vertices[0].y;
						this->vertices[2].x = this->vertices[0].x;
						this->vertices[2].y = this->vertices[0].y + 19.0f;
						this->vertices[3].x = this->vertices[0].x + 16.0f;
						this->vertices[3].y = this->vertices[0].y + 19.0f;
						this->vertices[0].u = g_hudDigitGlyphs[this->digits[i]].u0;
						this->vertices[0].v = g_hudDigitGlyphs[this->digits[i]].v0;
						this->vertices[1].u = g_hudDigitGlyphs[this->digits[i]].u1;
						this->vertices[1].v = g_hudDigitGlyphs[this->digits[i]].v0;
						this->vertices[2].u = g_hudDigitGlyphs[this->digits[i]].u0;
						this->vertices[2].v = g_hudDigitGlyphs[this->digits[i]].v1;
						this->vertices[3].u = g_hudDigitGlyphs[this->digits[i]].u1;
						this->vertices[3].v = g_hudDigitGlyphs[this->digits[i]].v1;
						HudWriteQuad(this->quad, this->vertices, FALSE, HudDxAt(this->frame[0].x));
					}
					this->frame[0].colour = colour;
					this->frame[1].colour = colour;
					this->frame[2].colour = colour;
					this->frame[3].colour = colour;
					this->frame[0].x = g_plateGlyphs_MAYBE[7].u1 - (g_labelFrameWidth + 19.0f) * (1.0f - this->slide);
					this->frame[0].y = g_textRowPositions_MAYBE[this->kind][1];
					this->frame[1].x = g_labelFrameWidth + this->frame[0].x;
					this->frame[1].y = this->frame[0].y;
					this->frame[2].x = this->frame[0].x;
					this->frame[2].y = g_labelFrameHeight + this->frame[0].y;
					this->frame[3].x = this->frame[1].x;
					this->frame[3].y = this->frame[2].y;
					HudWriteQuad(this->quad, this->frame, FALSE, HudDxAt(this->frame[0].x));
					this->saved = this->quad->EndBatch();
					this->quad->SetScale(1.4f, 0.0f);
					this->quad->DrawQuads(this->saved);
				}
				if (g_alphaBlendEnabled != blend) {
					g_alphaBlendEnabled = blend;
					g_pMGameGLInterface->setAlphaBlendEnabled(blend);
				}
			}
			break;
		case 2:
		case 7:
			this->m_fZ = 0.9f;
			break;
		}
	}
}

extern HudGlyph g_hudFrameGlyph;

