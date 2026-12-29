/* A three-digit number of the owner, shown in one of the window's rows */

#include "SoulNumber.hpp"
#include "HudEdge.hpp"
#include "CRacePlace.hpp"
#include "CLapCounter.hpp"
#include "CStaminaGauge.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x001047B0
// Deletes itself if g_drawFactory can't make a quad object
CSoulNumber::CSoulNumber(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int row, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->row = row;
	this->quad = NULL;
	this->state = 0;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->shown = this->value = owner->GetPlayerWord(11) + 1;
	WriteDigits(this->value, 3, this->digits, 0);
	if (g_drawFactory->CreateQuadBatch(4, 0, &this->quad) < 0) {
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
		this->label[0].u = g_hudGlyphs[eHUDGLYPH_SOULS].u0;
		this->label[0].v = g_hudGlyphs[eHUDGLYPH_SOULS].v0;
		this->label[1].u = g_hudGlyphs[eHUDGLYPH_SOULS].u1;
		this->label[1].v = g_hudGlyphs[eHUDGLYPH_SOULS].v0;
		this->label[2].u = g_hudGlyphs[eHUDGLYPH_SOULS].u0;
		this->label[2].v = g_hudGlyphs[eHUDGLYPH_SOULS].v1;
		this->label[3].u = g_hudGlyphs[eHUDGLYPH_SOULS].u1;
		this->label[3].v = g_hudGlyphs[eHUDGLYPH_SOULS].v1;
	}
}

// Address: 0x00104930
CSoulNumber::~CSoulNumber() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x00104990
// A new number starts over with sound 0xF. States: 0 start, 1 set the digits, 3 wait 120 frames, 5 fade out, 6
// delete.
void CSoulNumber::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		this->value = owner->GetPlayerWord(11) + 1;
		if (this->value != this->shown) {
			this->state = 0;
		}
		switch (this->state) {
		case 0:
			this->counter = 0;
			this->alpha = 0xFF;
			this->shown = this->value;
			this->state = 1;
			PlaySystemSound(0xF);
		case 1:
			WriteDigits(this->value, 3, this->digits, 0);
			this->state = 3;
			return;
		case 3:
			this->counter++;
			if (this->counter > 0x78) {
				this->state = 5;
				return;
			}
			break;
		case 5:
			this->alpha -= 10;
			if (this->alpha < 0) {
				this->alpha = 0;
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

// Address: 0x00104AB0
// Draws the digits and the label while the owner's partFlags has bit 20
void CSoulNumber::DrawListDefault(unsigned phase) {
	CActBase * owner = g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		DWORD colour = this->alpha << 24 | 0xFFFFFF;
		switch (phase) {
		case 0:
		case 3:
		case 5:
		case 8:
			if (((CMissionWindow *)owner)->partFlags & 0x100000) {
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
					for (int i = 0; i < 3; i++) {
						this->vertices[0].colour = colour;
						this->vertices[1].colour = colour;
						this->vertices[2].colour = colour;
						this->vertices[3].colour = colour;
						this->vertices[0].x = g_textRowPositions[this->row][0] + g_counterDigitOffsets[i][0];
						this->vertices[0].y = g_textRowPositions[this->row][1];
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
						HudWriteQuad(this->quad, this->vertices, FALSE, HudDx(-1));
					}
					this->label[0].colour = colour;
					this->label[1].colour = colour;
					this->label[2].colour = colour;
					this->label[3].colour = colour;
					this->label[0].x = g_hudGlyphPositions[eHUDGLYPH_SOULS][0] + g_textRowPositions[this->row][0];
					this->label[0].y = g_textRowPositions[this->row][1];
					this->label[1].x = g_hudGlyphSizes[eHUDGLYPH_SOULS][0] + this->label[0].x;
					this->label[1].y = this->label[0].y;
					this->label[2].x = this->label[0].x;
					this->label[2].y = g_hudGlyphSizes[eHUDGLYPH_SOULS][1] + this->label[0].y;
					this->label[3].x = this->label[1].x;
					this->label[3].y = this->label[2].y;
					HudWriteQuad(this->quad, this->label, FALSE, HudDx(-1));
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

// 0x00104DE0 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x00104DE0
// Status: matching
// CSoulNumber::`scalar_deleting_destructor', generated with the vtable.
