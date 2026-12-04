/* JSRF Decompilation: JSRF/Hud/CSlotGlyphs_MAYBE.cpp
Object 0x00102920-0x0010303D: the action CSlotGlyphs_MAYBE (vtable 0x001D1E18, 16
slots; the exception handler 0x001898D8 serves its constructor and its
destructor).


The two strips of four vertices are put at the place of the window of the
player's camera layout (tables at 0x00220260 and 0x00220960); the constructor and
Exec0Default compute the same corners.
*/

#include "CSlotGlyphs_MAYBE.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x00102920
// Status: matching
// Quality: stand-in (corners of the strips copied through DWORD casts)
// Makes the strips for the owner ownerId (a player object). Without a quad
// object (g_drawFactory refuses) the action deletes itself.
CSlotGlyphs_MAYBE::CSlotGlyphs_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->quad = NULL;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->slotMade = this->slot = owner->GetPlayerWord(8);
	this->player = owner->PlayerCursor();
	this->phase = 0;
	this->spare_MAYBE = 0;
	this->alpha = 0xFF;
	if (g_drawFactory->createChild(3, 0, &this->quad) < 0) {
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
		}
		this->vertices[0][0].x = g_windowOriginX + g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[0][0].y = g_windowOriginY + g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		*(DWORD *)&this->vertices[0][1].y = *(DWORD *)&this->vertices[0][0].y;
		*(DWORD *)&this->vertices[0][2].x = *(DWORD *)&this->vertices[0][0].x;
		this->vertices[0][1].x = this->vertices[0][0].x + 25.0f;
		this->vertices[0][2].y = this->vertices[0][0].y + 27.0f;
		this->vertices[0][3].x = this->vertices[0][1].x;
		this->vertices[0][3].y = this->vertices[0][2].y;
		this->vertices[1][0].x = g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0] + g_slotOffsets[this->slot][0];
		this->vertices[1][0].y = g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1] + g_slotOffsets[this->slot][1];
		this->vertices[1][1].x = g_slotSizes[this->slot][0] + this->vertices[1][0].x;
		*(DWORD *)&this->vertices[1][1].y = *(DWORD *)&this->vertices[1][0].y;
		*(DWORD *)&this->vertices[1][2].x = *(DWORD *)&this->vertices[1][0].x;
		this->vertices[1][2].y = g_slotSizes[this->slot][1] + this->vertices[1][0].y;
		*(DWORD *)&this->vertices[1][3].x = *(DWORD *)&this->vertices[1][1].x;
		*(DWORD *)&this->vertices[1][3].y = *(DWORD *)&this->vertices[1][2].y;
	}
}

// Address: 0x00102B90
// Status: matching
CSlotGlyphs_MAYBE::~CSlotGlyphs_MAYBE() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x00102BF0
// Status: matching
// Quality: stand-in (corners of the strips copied through DWORD casts, the phase stored between the last two)
// Follows the slot of the owner. Phase 0 and 1 put the strips at the place of the
// window (as the constructor does), phase 3 deletes the action.
void CSlotGlyphs_MAYBE::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	this->slot = owner->GetPlayerWord(8);
	switch (this->phase) {
	case 0:
		this->spare_MAYBE = 0;
		this->alpha = 0xFF;
		this->slotMade = this->slot;
		this->phase = 1;
	case 1:
		this->vertices[0][0].x = g_windowOriginX + g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[0][0].y = g_windowOriginY + g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		*(DWORD *)&this->vertices[0][1].y = *(DWORD *)&this->vertices[0][0].y;
		*(DWORD *)&this->vertices[0][2].x = *(DWORD *)&this->vertices[0][0].x;
		this->vertices[0][1].x = this->vertices[0][0].x + 25.0f;
		this->vertices[0][2].y = this->vertices[0][0].y + 27.0f;
		this->vertices[0][3].x = this->vertices[0][1].x;
		this->vertices[0][3].y = this->vertices[0][2].y;
		this->vertices[1][0].x = g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0] + g_slotOffsets[this->slot][0];
		this->vertices[1][0].y = g_cameraLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1] + g_slotOffsets[this->slot][1];
		this->vertices[1][1].x = g_slotSizes[this->slot][0] + this->vertices[1][0].x;
		*(DWORD *)&this->vertices[1][1].y = *(DWORD *)&this->vertices[1][0].y;
		*(DWORD *)&this->vertices[1][2].x = *(DWORD *)&this->vertices[1][0].x;
		this->vertices[1][2].y = g_slotSizes[this->slot][1] + this->vertices[1][0].y;
		*(DWORD *)&this->vertices[1][3].x = *(DWORD *)&this->vertices[1][1].x;
		this->phase = 2;
		*(DWORD *)&this->vertices[1][3].y = *(DWORD *)&this->vertices[1][2].y;
		break;
	case 3:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x00102DB0
// Status: matching
// Passes 0, 3, 5 and 8 draw the two strips as glyph quads (the owner must show the
// window: bit 0x800000 of its word at 0x16AC) with the alpha as the top byte of
// the colour; passes 2 and 7 sort the action in front. The coordinates of the second strip
// come from the glyph table by the slot, as raw dword copies.
void CSlotGlyphs_MAYBE::DrawListDefault(unsigned phase) {
	if (this->phase == 2) {
		DWORD colour = this->alpha << 24 | 0xFFFFFF;
		CActBase * owner = g_lpActMan->GetAction(this->ownerId);
		switch (phase) {
		case 0:
		case 3:
		case 5:
		case 8:
			if (((CMissionWindow *)owner)->partFlags & 0x800000) {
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
					this->quad->WriteQuad(this->vertices[0], FALSE);
					this->vertices[1][0].colour = colour;
					this->vertices[1][1].colour = colour;
					this->vertices[1][2].colour = colour;
					this->vertices[1][3].colour = colour;
					this->vertices[1][0].u = g_plateGlyphs_MAYBE[this->slot].u0;
					this->vertices[1][0].v = g_plateGlyphs_MAYBE[this->slot].v0;
					this->vertices[1][1].u = g_plateGlyphs_MAYBE[this->slot].u1;
					this->vertices[1][1].v = g_plateGlyphs_MAYBE[this->slot].v0;
					this->vertices[1][2].u = g_plateGlyphs_MAYBE[this->slot].u0;
					this->vertices[1][2].v = g_plateGlyphs_MAYBE[this->slot].v1;
					this->vertices[1][3].u = g_plateGlyphs_MAYBE[this->slot].u1;
					this->vertices[1][3].v = g_plateGlyphs_MAYBE[this->slot].v1;
					this->quad->WriteQuad(this->vertices[1], FALSE);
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

// 0x00103020 is the scalar deleting destructor (slot 0), generated here.

// Address: 0x00103020
// Status: matching
// CSlotGlyphs_MAYBE::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00220258
float g_windowOriginX = 530.0f;

// Address: 0x0022025C
float g_windowOriginY = 152.0f;

// Address: 0x00220260
float g_cameraLayoutOffsets[20][3] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -280.0f, 221.0f, 0.0f }, { 0.0f, 221.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -280.0f, 46.0f, 0.0f }, { 0.0f, 46.0f, 0.0f }, { -120.0f, 254.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -280.0f, 46.0f, 0.0f }, { 0.0f, 46.0f, 0.0f }, { -280.0f, 254.0f, 0.0f }, { 0.0f, 254.0f, 0.0f } };


extern HudGlyph g_hudSlotGlyphs[11];
