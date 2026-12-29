/* A four-digit number of the owner that slides in when it changes */

#include "TrickCounter.hpp"
#include "HudEdge.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x00101BE0
// Deletes itself if g_drawFactory can't make a quad object
CTrickCounter::CTrickCounter(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, eACTID ownerId) :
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
	if (g_drawFactory->CreateQuadBatch(5, 0, &this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));
		for (int i = 0; i < 4; i++) {
			this->vertices[i].colour = -1;
			this->vertices[i].specular = 0xFFFFFF;
			this->label[i].colour = -1;
			this->label[i].specular = 0xFFFFFF;
		}
		this->label[0].u = g_hudGlyphs[eHUDGLYPH_TRICKS].u0;
		this->label[0].v = g_hudGlyphs[eHUDGLYPH_TRICKS].v0;
		this->label[1].u = g_hudGlyphs[eHUDGLYPH_TRICKS].u1;
		this->label[1].v = g_hudGlyphs[eHUDGLYPH_TRICKS].v0;
		this->label[2].u = g_hudGlyphs[eHUDGLYPH_TRICKS].u0;
		this->label[2].v = g_hudGlyphs[eHUDGLYPH_TRICKS].v1;
		this->label[3].u = g_hudGlyphs[eHUDGLYPH_TRICKS].u1;
		this->label[3].v = g_hudGlyphs[eHUDGLYPH_TRICKS].v1;
	}
}

// Address: 0x00101D60
CTrickCounter::~CTrickCounter() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x00101DC0
// A new number slides the counter in again. States: 0 start, 2 slide in, 3 wait 120 frames, 5 fade out, 6 delete.
void CTrickCounter::Exec0Default() {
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
void CTrickCounter::DrawListDefault(unsigned phase) {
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
						this->vertices[0].x = g_trickDigitPositions[i][0] - (g_hudGlyphSizes[eHUDGLYPH_TRICKS][0] + 19.0f) * (1.0f - this->slide);
						this->vertices[0].y = g_textRowPositions[this->kind][1];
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
						HudWriteQuad(this->quad, this->vertices, FALSE, HudDxAt(this->label[0].x));
					}
					this->label[0].colour = colour;
					this->label[1].colour = colour;
					this->label[2].colour = colour;
					this->label[3].colour = colour;
					this->label[0].x = g_hudGlyphPositions[eHUDGLYPH_TRICKS][0] - (g_hudGlyphSizes[eHUDGLYPH_TRICKS][0] + 19.0f) * (1.0f - this->slide);
					this->label[0].y = g_textRowPositions[this->kind][1];
					this->label[1].x = g_hudGlyphSizes[eHUDGLYPH_TRICKS][0] + this->label[0].x;
					this->label[1].y = this->label[0].y;
					this->label[2].x = this->label[0].x;
					this->label[2].y = g_hudGlyphSizes[eHUDGLYPH_TRICKS][1] + this->label[0].y;
					this->label[3].x = this->label[1].x;
					this->label[3].y = this->label[2].y;
					HudWriteQuad(this->quad, this->label, FALSE, HudDxAt(this->label[0].x));
					this->saved = this->quad->EndBatch();
					this->quad->SetDepth(1.4f, 0.0f);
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

// 0x001022A0 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x001022A0
// Status: matching
// CTrickCounter::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00220238
float g_trickDigitPositions[4][2] = { { 51.0f, 79.0f }, { 67.0f, 79.0f }, { 83.0f, 79.0f }, { 99.0f, 79.0f } };
