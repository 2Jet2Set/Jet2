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
	this->state = STATE_NEW;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->shown = this->value = owner->GetPlayerWord(ePLAYERWORD_SOULNUMBER) + 1;
	WriteDigits(this->value, 3, this->digits, 0);
	if (g_drawFactory->CreateQuadBatch(4, 0, &this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));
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
	SAFE_RELEASE(this->quad);
}

// Address: 0x00104990
// A new number starts over with sound 0xF. States: 0 start, 1 set the digits, 3 wait 120 frames, 5 fade out, 6
// delete.
void CSoulNumber::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	if (owner != NULL) {
		this->value = owner->GetPlayerWord(ePLAYERWORD_SOULNUMBER) + 1;
		if (this->value != this->shown) {
			this->state = STATE_NEW;
		}
		switch (this->state) {
		case STATE_NEW:
			this->counter = 0;
			this->alpha = 0xFF;
			this->shown = this->value;
			this->state = STATE_WRITES_DIGITS;
			PlaySystemSound(0xF);
		case STATE_WRITES_DIGITS:
			WriteDigits(this->value, 3, this->digits, 0);
			this->state = STATE_WAITS;
			return;
		case STATE_WAITS:
			this->counter++;
			if (this->counter > 0x78) {
				this->state = STATE_FADES_OUT;
				return;
			}
			break;
		case STATE_FADES_OUT:
			this->alpha -= 10;
			if (this->alpha < 0) {
				this->alpha = 0;
				this->state = STATE_ENDS;
				return;
			}
			break;
		case STATE_ENDS:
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
		case eDRAWPHASE_OPAQUE1:
		case eDRAWPHASE_SORTED1:
		case eDRAWPHASE_OPAQUE2:
		case eDRAWPHASE_SORTED2:
			if (((CMissionWindow *)owner)->partFlags & eWINDOWPART_SOULNUMBER) {
				BOOL blend = g_alphaBlendEnabled;
				SET_ALPHA_BLEND(TRUE);
				SET_TEXTURE(0, this->texIndex);
				SET_TEXTURE(1, -1);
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
						HudWriteQuad(this->quad, this->vertices, eQUADSOURCE_FOURCORNERS, HudDx(-1));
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
					HudWriteQuad(this->quad, this->label, eQUADSOURCE_FOURCORNERS, HudDx(-1));
					this->saved = this->quad->EndBatch();
					this->quad->SetDepth(1.4f, 0.0f);
					this->quad->DrawQuads(this->saved);
				}
				SET_ALPHA_BLEND(blend);
			}
			break;
		case eDRAWPHASE_DEPTH1:
		case eDRAWPHASE_DEPTH2:
			this->m_fZ = 0.9f;
			break;
		}
	}
}

// Address: 0x00104DE0
// CSoulNumber::`scalar_deleting_destructor', generated with the vtable.
