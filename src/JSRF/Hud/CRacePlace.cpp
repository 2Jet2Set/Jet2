/* A player's place in a race: a digit and its "st", "nd", "rd" or "th". Unlike the original, places past the fourth
work too. From the tenth, a third quad left of the others shows the first digit (the batch has room for three). */

#include "CRacePlace.hpp"
#include "HudEdge.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Table rows for a place. Plates and their offsets: 1 "st", 2 "nd", 3 "rd", 4 "th".
static int Place(int place) { return place < 0 ? 0 : place > 99 ? 99 : place; }
static int Digit(int place) { return Place(place) % 10; }
static int Plate(int place) {
	place = Place(place);
	if (place <= 4) return place;
	return place % 10 >= 1 && place % 10 <= 3 && place / 10 != 1 ? place % 10 : 4;
}
static const float TENS_LEFT = 20.0f;   // offset of the first digit from the last

// Address: 0x00102920
// Deletes itself if g_drawFactory can't make a quad object
CRacePlace::CRacePlace(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->quad = NULL;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->placeMade = this->place = owner->GetPlayerWord(8);
	this->player = owner->GetViewportIndex();
	this->phase = 0;
	this->unused_0x124 = 0;
	this->alpha = 0xFF;
	if (g_drawFactory->CreateQuadBatch(3, 0, &this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));
		for (int i = 0; i < 4; i++) {
			this->vertices[0][i].colour = -1;
			this->vertices[0][i].specular = 0xFFFFFF;
			this->vertices[1][i].colour = -1;
			this->vertices[1][i].specular = 0xFFFFFF;
		}
		this->vertices[0][0].x = g_placeDigitX + g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[0][0].y = g_placeDigitY + g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[0][1].x = this->vertices[0][0].x + 25.0f;
		this->vertices[0][1].y = this->vertices[0][0].y;
		this->vertices[0][2].x = this->vertices[0][0].x;
		this->vertices[0][2].y = this->vertices[0][0].y + 27.0f;
		this->vertices[0][3].x = this->vertices[0][1].x;
		this->vertices[0][3].y = this->vertices[0][2].y;
		this->vertices[1][0].x = g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0] + g_hudGlyphPositions[eHUDGLYPH_LAP + Plate(this->place)][0];
		this->vertices[1][0].y = g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1] + g_hudGlyphPositions[eHUDGLYPH_LAP + Plate(this->place)][1];
		this->vertices[1][1].x = g_hudGlyphSizes[eHUDGLYPH_LAP + Plate(this->place)][0] + this->vertices[1][0].x;
		this->vertices[1][1].y = this->vertices[1][0].y;
		this->vertices[1][2].x = this->vertices[1][0].x;
		this->vertices[1][2].y = g_hudGlyphSizes[eHUDGLYPH_LAP + Plate(this->place)][1] + this->vertices[1][0].y;
		this->vertices[1][3].x = this->vertices[1][1].x;
		this->vertices[1][3].y = this->vertices[1][2].y;
	}
}

// Address: 0x00102B90
CRacePlace::~CRacePlace() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x00102BF0
// Phases: 0 and 1 place the quads, 2 is shown, 3 deletes the action
void CRacePlace::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	this->place = owner->GetPlayerWord(8);
	switch (this->phase) {
	case 0:
		this->unused_0x124 = 0;
		this->alpha = 0xFF;
		this->placeMade = this->place;
		this->phase = 1;
	case 1:
		this->vertices[0][0].x = g_placeDigitX + g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
		this->vertices[0][0].y = g_placeDigitY + g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
		this->vertices[0][1].x = this->vertices[0][0].x + 25.0f;
		this->vertices[0][1].y = this->vertices[0][0].y;
		this->vertices[0][2].x = this->vertices[0][0].x;
		this->vertices[0][2].y = this->vertices[0][0].y + 27.0f;
		this->vertices[0][3].x = this->vertices[0][1].x;
		this->vertices[0][3].y = this->vertices[0][2].y;
		this->vertices[1][0].x = g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0] + g_hudGlyphPositions[eHUDGLYPH_LAP + Plate(this->place)][0];
		this->vertices[1][0].y = g_placeLayoutOffsets[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1] + g_hudGlyphPositions[eHUDGLYPH_LAP + Plate(this->place)][1];
		this->vertices[1][1].x = g_hudGlyphSizes[eHUDGLYPH_LAP + Plate(this->place)][0] + this->vertices[1][0].x;
		this->vertices[1][1].y = this->vertices[1][0].y;
		this->vertices[1][2].x = this->vertices[1][0].x;
		this->vertices[1][2].y = g_hudGlyphSizes[eHUDGLYPH_LAP + Plate(this->place)][1] + this->vertices[1][0].y;
		this->vertices[1][3].x = this->vertices[1][1].x;
		this->phase = 2;
		this->vertices[1][3].y = this->vertices[1][2].y;
		break;
	case 3:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x00102DB0
// Draws the quads while the owner's partFlags has bit 23
void CRacePlace::DrawListDefault(unsigned phase) {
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
					this->vertices[0][0].u = g_hudLargeDigitGlyphs[Digit(this->place)].u0;
					this->vertices[0][0].v = g_hudLargeDigitGlyphs[Digit(this->place)].v0;
					this->vertices[0][1].u = g_hudLargeDigitGlyphs[Digit(this->place)].u1;
					this->vertices[0][1].v = g_hudLargeDigitGlyphs[Digit(this->place)].v0;
					this->vertices[0][2].u = g_hudLargeDigitGlyphs[Digit(this->place)].u0;
					this->vertices[0][2].v = g_hudLargeDigitGlyphs[Digit(this->place)].v1;
					this->vertices[0][3].u = g_hudLargeDigitGlyphs[Digit(this->place)].u1;
					this->vertices[0][3].v = g_hudLargeDigitGlyphs[Digit(this->place)].v1;
					HudWriteQuad(this->quad, this->vertices[0], FALSE, HudDx(1));
					this->vertices[1][0].colour = colour;
					this->vertices[1][1].colour = colour;
					this->vertices[1][2].colour = colour;
					this->vertices[1][3].colour = colour;
					this->vertices[1][0].u = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].u0;
					this->vertices[1][0].v = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].v0;
					this->vertices[1][1].u = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].u1;
					this->vertices[1][1].v = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].v0;
					this->vertices[1][2].u = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].u0;
					this->vertices[1][2].v = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].v1;
					this->vertices[1][3].u = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].u1;
					this->vertices[1][3].v = g_hudGlyphs[eHUDGLYPH_LAP + Plate(this->place)].v1;
					HudWriteQuad(this->quad, this->vertices[1], FALSE, HudDx(1));
					if (Place(this->place) >= 10) {
						MenuVertex tens[4];
						const HudGlyph & glyph = g_hudLargeDigitGlyphs[Place(this->place) / 10];
						for (int i = 0; i < 4; i++) {
							tens[i] = this->vertices[0][i];
							tens[i].x -= TENS_LEFT;
							tens[i].u = i & 1 ? glyph.u1 : glyph.u0;
							tens[i].v = i & 2 ? glyph.v1 : glyph.v0;
						}
						HudWriteQuad(this->quad, tens, FALSE, HudDx(1));
					}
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

// Address: 0x00220258
float g_placeDigitX = 530.0f;

// Address: 0x0022025C
float g_placeDigitY = 152.0f;

// Address: 0x00220260
float g_placeLayoutOffsets[20][3] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -280.0f, 221.0f, 0.0f }, { 0.0f, 221.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -280.0f, 46.0f, 0.0f }, { 0.0f, 46.0f, 0.0f }, { -120.0f, 254.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -280.0f, 46.0f, 0.0f }, { 0.0f, 46.0f, 0.0f }, { -280.0f, 254.0f, 0.0f }, { 0.0f, 254.0f, 0.0f } };
