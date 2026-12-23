/* Four glyph strips for a player: a frame, two glyphs and digits */

#include "CSummaryGlyphs_MAYBE.hpp"
#include "HudEdge.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x00103040
// Deletes itself if g_drawFactory can't make a quad object
CSummaryGlyphs_MAYBE::CSummaryGlyphs_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->quad = NULL;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->slotMade = this->slot = owner->GetPlayerWord(9);
	MissionStats block;
	FillPauseSummary(&block);
	this->glyph = block.pauseOptions->pauseGameType;
	this->player = owner->PlayerCursor();
	this->phase = 0;
	this->spare_MAYBE = 0;
	this->alpha = 0xFF;
	if (g_drawFactory->createChild(4, 0, &this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));
		for (int i = 0; i < 4; i++) {
			this->vertices[0][i].colour = -1;
			this->vertices[0][i].specular_MAYBE = 0xFFFFFF;
			this->vertices[1][i].colour = -1;
			this->vertices[1][i].specular_MAYBE = 0xFFFFFF;
			this->vertices[2][i].colour = -1;
			this->vertices[2][i].specular_MAYBE = 0xFFFFFF;
			this->vertices[3][i].colour = -1;
			this->vertices[3][i].specular_MAYBE = 0xFFFFFF;
		}
		this->vertices[0][0].x = g_frameOriginX + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[0][0].y = g_frameOriginY + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[0][1].x = this->vertices[0][0].x + 25.0f;
		this->vertices[0][1].y = this->vertices[0][0].y;
		this->vertices[0][2].x = this->vertices[0][0].x;
		this->vertices[0][2].y = this->vertices[0][0].y + 27.0f;
		this->vertices[0][3].x = this->vertices[0][1].x;
		this->vertices[0][3].y = this->vertices[0][2].y;
		this->vertices[2][0].x = g_glyphOriginX + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[2][0].y = g_glyphOriginY + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[2][1].x = this->vertices[2][0].x + 16.0f;
		this->vertices[2][1].y = this->vertices[2][0].y;
		this->vertices[2][2].x = this->vertices[2][0].x;
		this->vertices[2][2].y = this->vertices[2][0].y + 19.0f;
		this->vertices[2][3].x = this->vertices[2][1].x;
		this->vertices[2][3].y = this->vertices[2][2].y;
		this->vertices[2][0].u = g_hudDigitGlyphs[this->glyph].u0;
		this->vertices[2][0].v = g_hudDigitGlyphs[this->glyph].v0;
		this->vertices[2][1].u = g_hudDigitGlyphs[this->glyph].u1;
		this->vertices[2][1].v = g_hudDigitGlyphs[this->glyph].v0;
		this->vertices[2][2].u = g_hudDigitGlyphs[this->glyph].u0;
		this->vertices[2][2].v = g_hudDigitGlyphs[this->glyph].v1;
		this->vertices[2][3].u = g_hudDigitGlyphs[this->glyph].u1;
		this->vertices[2][3].v = g_hudDigitGlyphs[this->glyph].v1;
		this->vertices[1][0].x = g_platePosX_MAYBE + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[1][0].y = g_platePosY_MAYBE + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[1][1].x = g_plateWidth_MAYBE + this->vertices[1][0].x;
		this->vertices[1][1].y = this->vertices[1][0].y;
		this->vertices[1][2].x = this->vertices[1][0].x;
		this->vertices[1][2].y = g_plateHeight_MAYBE + this->vertices[1][0].y;
		this->vertices[1][3].x = this->vertices[1][1].x;
		this->vertices[1][3].y = this->vertices[1][2].y;
		this->vertices[1][0].u = g_iconGlyph_MAYBE.u0;
		this->vertices[1][0].v = g_iconGlyph_MAYBE.v0;
		this->vertices[1][1].u = g_iconGlyph_MAYBE.u1;
		this->vertices[1][1].v = g_iconGlyph_MAYBE.v0;
		this->vertices[1][2].u = g_iconGlyph_MAYBE.u0;
		this->vertices[1][2].v = g_iconGlyph_MAYBE.v1;
		this->vertices[1][3].u = g_iconGlyph_MAYBE.u1;
		this->vertices[1][3].v = g_iconGlyph_MAYBE.v1;
		this->vertices[3][0].x = g_slotOffsets[0][0] + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[3][0].y = g_slotOffsets[0][1] + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[3][1].x = g_slotSizes[0][0] + this->vertices[3][0].x;
		this->vertices[3][1].y = this->vertices[3][0].y;
		this->vertices[3][2].x = this->vertices[3][0].x;
		this->vertices[3][2].y = g_slotSizes[0][1] + this->vertices[3][0].y;
		this->vertices[3][3].x = this->vertices[3][1].x;
		this->vertices[3][3].y = this->vertices[3][2].y;
		this->vertices[3][0].u = g_plateGlyphs_MAYBE[0].u0;
		this->vertices[3][0].v = g_plateGlyphs_MAYBE[0].v0;
		this->vertices[3][1].u = g_plateGlyphs_MAYBE[0].u1;
		this->vertices[3][1].v = g_plateGlyphs_MAYBE[0].v0;
		this->vertices[3][2].u = g_plateGlyphs_MAYBE[0].u0;
		this->vertices[3][2].v = g_plateGlyphs_MAYBE[0].v1;
		this->vertices[3][3].u = g_plateGlyphs_MAYBE[0].u1;
		this->vertices[3][3].v = g_plateGlyphs_MAYBE[0].v1;
	}
}

// Address: 0x00103560
CSummaryGlyphs_MAYBE::~CSummaryGlyphs_MAYBE() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x001035C0
// Phases: 0 reads the glyph and places the strips, 1 places the strips, 3 deletes the action
void CSummaryGlyphs_MAYBE::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	this->slot = owner->GetPlayerWord(9);
	if (this->slot != this->slotMade) {
		this->phase = 2;
	}
	switch (this->phase) {
	case 0:
		MissionStats block;
		FillPauseSummary(&block);
		this->glyph = block.pauseOptions->pauseGameType;
		this->vertices[2][0].u = g_hudDigitGlyphs[this->glyph].u0;
		this->vertices[2][0].v = g_hudDigitGlyphs[this->glyph].v0;
		this->vertices[2][1].u = g_hudDigitGlyphs[this->glyph].u1;
		this->vertices[2][1].v = g_hudDigitGlyphs[this->glyph].v0;
		this->vertices[2][2].u = g_hudDigitGlyphs[this->glyph].u0;
		this->vertices[2][2].v = g_hudDigitGlyphs[this->glyph].v1;
		this->vertices[2][3].u = g_hudDigitGlyphs[this->glyph].u1;
		this->vertices[2][3].v = g_hudDigitGlyphs[this->glyph].v1;
		this->spare_MAYBE = 0;
		this->alpha = 0xFF;
		this->slotMade = this->slot;
		this->phase = 1;
	case 1:
		this->vertices[0][0].x = g_frameOriginX + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[0][0].y = g_frameOriginY + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[0][1].x = this->vertices[0][0].x + 25.0f;
		this->vertices[0][1].y = this->vertices[0][0].y;
		this->vertices[0][2].x = this->vertices[0][0].x;
		this->vertices[0][2].y = this->vertices[0][0].y + 27.0f;
		this->vertices[0][3].x = this->vertices[0][1].x;
		this->vertices[0][3].y = this->vertices[0][2].y;
		this->vertices[2][0].x = g_glyphOriginX + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[2][0].y = g_glyphOriginY + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[2][1].x = this->vertices[2][0].x + 16.0f;
		this->vertices[2][1].y = this->vertices[2][0].y;
		this->vertices[2][2].x = this->vertices[2][0].x;
		this->vertices[2][2].y = this->vertices[2][0].y + 19.0f;
		this->vertices[2][3].x = this->vertices[2][1].x;
		this->vertices[2][3].y = this->vertices[2][2].y;
		this->vertices[2][0].u = g_hudDigitGlyphs[this->glyph].u0;
		this->vertices[2][0].v = g_hudDigitGlyphs[this->glyph].v0;
		this->vertices[2][1].u = g_hudDigitGlyphs[this->glyph].u1;
		this->vertices[2][1].v = g_hudDigitGlyphs[this->glyph].v0;
		this->vertices[2][2].u = g_hudDigitGlyphs[this->glyph].u0;
		this->vertices[2][2].v = g_hudDigitGlyphs[this->glyph].v1;
		this->vertices[2][3].u = g_hudDigitGlyphs[this->glyph].u1;
		this->vertices[2][3].v = g_hudDigitGlyphs[this->glyph].v1;
		this->vertices[1][0].x = g_platePosX_MAYBE + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[1][0].y = g_platePosY_MAYBE + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[1][1].x = g_plateWidth_MAYBE + this->vertices[1][0].x;
		this->vertices[1][1].y = this->vertices[1][0].y;
		this->vertices[1][2].x = this->vertices[1][0].x;
		this->vertices[1][2].y = g_plateHeight_MAYBE + this->vertices[1][0].y;
		this->vertices[1][3].x = this->vertices[1][1].x;
		this->vertices[1][3].y = this->vertices[1][2].y;
		this->vertices[1][0].u = g_iconGlyph_MAYBE.u0;
		this->vertices[1][0].v = g_iconGlyph_MAYBE.v0;
		this->vertices[1][1].u = g_iconGlyph_MAYBE.u1;
		this->vertices[1][1].v = g_iconGlyph_MAYBE.v0;
		this->vertices[1][2].u = g_iconGlyph_MAYBE.u0;
		this->vertices[1][2].v = g_iconGlyph_MAYBE.v1;
		this->vertices[1][3].u = g_iconGlyph_MAYBE.u1;
		this->vertices[1][3].v = g_iconGlyph_MAYBE.v1;
		this->vertices[3][0].x = g_slotOffsets[0][0] + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[3][0].y = g_slotOffsets[0][1] + g_summaryLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[3][1].x = g_slotSizes[0][0] + this->vertices[3][0].x;
		this->vertices[3][1].y = this->vertices[3][0].y;
		this->vertices[3][2].x = this->vertices[3][0].x;
		this->vertices[3][2].y = g_slotSizes[0][1] + this->vertices[3][0].y;
		this->vertices[3][3].x = this->vertices[3][1].x;
		this->vertices[3][3].y = this->vertices[3][2].y;
		this->vertices[3][0].u = g_plateGlyphs_MAYBE[0].u0;
		this->vertices[3][0].v = g_plateGlyphs_MAYBE[0].v0;
		this->vertices[3][1].u = g_plateGlyphs_MAYBE[0].u1;
		this->vertices[3][1].v = g_plateGlyphs_MAYBE[0].v0;
		this->vertices[3][2].u = g_plateGlyphs_MAYBE[0].u0;
		this->vertices[3][2].v = g_plateGlyphs_MAYBE[0].v1;
		this->vertices[3][3].u = g_plateGlyphs_MAYBE[0].u1;
		this->vertices[3][3].v = g_plateGlyphs_MAYBE[0].v1;
		this->phase = 2;
		break;
	case 3:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x00103AE0
// Draws the four strips while the owner's partFlags has bit 16. The first strip's texture coordinates are set here,
// the others in Exec0Default.
void CSummaryGlyphs_MAYBE::DrawListDefault(unsigned phase) {
	DWORD colour = this->alpha << 24 | 0xFFFFFF;
	CActBase * owner = g_lpActMan->GetAction(this->ownerId);
	if (this->phase == 2) {
		switch (phase) {
		case 0:
		case 3:
		case 5:
		case 8:
			if (((CMissionWindow *)owner)->partFlags & 0x10000) {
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
					this->vertices[0][0].colour = colour;
					this->vertices[0][1].colour = colour;
					this->vertices[0][2].colour = colour;
					this->vertices[0][3].colour = colour;
					this->vertices[0][0].u = g_hudSlotGlyphs[this->slot].u0;
					this->vertices[0][0].v = g_hudSlotGlyphs[this->slot].v0;
					this->vertices[0][1].u = g_hudSlotGlyphs[this->slot].u1;
					this->vertices[0][1].v = g_hudSlotGlyphs[this->slot].v0;
					this->vertices[0][2].u = g_hudSlotGlyphs[this->slot].u0;
					this->vertices[0][2].v = g_hudSlotGlyphs[this->slot].v1;
					this->vertices[0][3].u = g_hudSlotGlyphs[this->slot].u1;
					this->vertices[0][3].v = g_hudSlotGlyphs[this->slot].v1;
					HudWriteQuad(this->quad, this->vertices[0], FALSE, HudDx(1));
					this->vertices[1][0].colour = colour;
					this->vertices[1][1].colour = colour;
					this->vertices[1][2].colour = colour;
					this->vertices[1][3].colour = colour;
					HudWriteQuad(this->quad, this->vertices[1], FALSE, HudDx(1));
					this->vertices[2][0].colour = colour;
					this->vertices[2][1].colour = colour;
					this->vertices[2][2].colour = colour;
					this->vertices[2][3].colour = colour;
					HudWriteQuad(this->quad, this->vertices[2], FALSE, HudDx(1));
					this->vertices[3][0].colour = colour;
					this->vertices[3][1].colour = colour;
					this->vertices[3][2].colour = colour;
					this->vertices[3][3].colour = colour;
					HudWriteQuad(this->quad, this->vertices[3], FALSE, HudDx(1));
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

// Address: 0x00220350
float g_frameOriginX = 472.0f;

// Address: 0x00220354
float g_frameOriginY = 114.0f;

// Address: 0x00220358
float g_glyphOriginX = 520.0f;

// Address: 0x0022035C
float g_glyphOriginY = 122.0f;

// Address: 0x00220360
float g_summaryLayoutOffsets[20][3] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -429.0f, 257.0f, 0.0f }, { -149.0f, 257.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -429.0f, 82.0f, 0.0f }, { -149.0f, 82.0f, 0.0f }, { -309.0f, 290.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -429.0f, 82.0f, 0.0f }, { -149.0f, 82.0f, 0.0f }, { -429.0f, 290.0f, 0.0f }, { -149.0f, 290.0f, 0.0f } };
