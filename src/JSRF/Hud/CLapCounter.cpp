/* Four glyph strips for a player: a frame, two glyphs and digits */

#include "CLapCounter.hpp"
#include "HudEdge.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"

// Address: 0x00103040
// Deletes itself if g_drawFactory can't make a quad object
CLapCounter::CLapCounter(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->quad = NULL;
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(ownerId);
	this->lapMade = this->lap = owner->GetPlayerWord(ePLAYERWORD_LAP);
	MissionStats block;
	FillPauseSummary(&block);
	this->laps = block.pauseOptions->lapCount;
	this->player = owner->GetViewportIndex();
	this->phase = PHASE_NEW;
	this->unused_0x1E8 = 0;
	this->alpha = 0xFF;
	if (g_drawFactory->CreateQuadBatch(4, 0, &this->quad) < 0) {
		DELETE_ACTION(this);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, eSPRNORMDATA_TEXTURE, 0));
		for (int i = 0; i < 4; i++) {
			this->vertices[0][i].colour = -1;
			this->vertices[0][i].specular = 0xFFFFFF;
			this->vertices[1][i].colour = -1;
			this->vertices[1][i].specular = 0xFFFFFF;
			this->vertices[2][i].colour = -1;
			this->vertices[2][i].specular = 0xFFFFFF;
			this->vertices[3][i].colour = -1;
			this->vertices[3][i].specular = 0xFFFFFF;
		}
		this->vertices[0][0].x = g_lapDigitX + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[0][0].y = g_lapDigitY + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[0], 25.0f, 27.0f);
		this->vertices[2][0].x = g_lapsDigitX + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[2][0].y = g_lapsDigitY + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[2], 16.0f, 19.0f);
		SET_QUAD_GLYPH(this->vertices[2], g_hudDigitGlyphs[this->laps]);
		this->vertices[1][0].x = g_hudGlyphPositions[eHUDGLYPH_SLASH][0] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[1][0].y = g_hudGlyphPositions[eHUDGLYPH_SLASH][1] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[1], g_hudGlyphSizes[eHUDGLYPH_SLASH][0], g_hudGlyphSizes[eHUDGLYPH_SLASH][1]);
		SET_QUAD_GLYPH(this->vertices[1], g_hudGlyphs[eHUDGLYPH_SLASH]);
		this->vertices[3][0].x = g_hudGlyphPositions[eHUDGLYPH_LAP][0] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[3][0].y = g_hudGlyphPositions[eHUDGLYPH_LAP][1] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[3], g_hudGlyphSizes[eHUDGLYPH_LAP][0], g_hudGlyphSizes[eHUDGLYPH_LAP][1]);
		SET_QUAD_GLYPH(this->vertices[3], g_hudGlyphs[eHUDGLYPH_LAP]);
	}
}

// Address: 0x00103560
CLapCounter::~CLapCounter() {
	SAFE_RELEASE(this->quad);
}

// Address: 0x001035C0
// Phases: 0 reads the glyph and places the strips, 1 places the strips, 3 deletes the action
void CLapCounter::Exec0Default() {
	CMissionWindow * owner = (CMissionWindow *)g_lpActMan->GetAction(this->ownerId);
	this->lap = owner->GetPlayerWord(ePLAYERWORD_LAP);
	if (this->lap != this->lapMade) {
		this->phase = PHASE_SHOWS;
	}
	switch (this->phase) {
	case PHASE_NEW:
		MissionStats block;
		FillPauseSummary(&block);
		this->laps = block.pauseOptions->lapCount;
		SET_QUAD_GLYPH(this->vertices[2], g_hudDigitGlyphs[this->laps]);
		this->unused_0x1E8 = 0;
		this->alpha = 0xFF;
		this->lapMade = this->lap;
		this->phase = PHASE_PLACES;
	case PHASE_PLACES:
		this->vertices[0][0].x = g_lapDigitX + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[0][0].y = g_lapDigitY + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[0], 25.0f, 27.0f);
		this->vertices[2][0].x = g_lapsDigitX + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[2][0].y = g_lapsDigitY + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[2], 16.0f, 19.0f);
		SET_QUAD_GLYPH(this->vertices[2], g_hudDigitGlyphs[this->laps]);
		this->vertices[1][0].x = g_hudGlyphPositions[eHUDGLYPH_SLASH][0] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[1][0].y = g_hudGlyphPositions[eHUDGLYPH_SLASH][1] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[1], g_hudGlyphSizes[eHUDGLYPH_SLASH][0], g_hudGlyphSizes[eHUDGLYPH_SLASH][1]);
		SET_QUAD_GLYPH(this->vertices[1], g_hudGlyphs[eHUDGLYPH_SLASH]);
		this->vertices[3][0].x = g_hudGlyphPositions[eHUDGLYPH_LAP][0] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].x;
		this->vertices[3][0].y = g_hudGlyphPositions[eHUDGLYPH_LAP][1] + g_lapLayoutOffsets[VIEW_INDEX(this->player)].y;
		SET_QUAD_SIZE(this->vertices[3], g_hudGlyphSizes[eHUDGLYPH_LAP][0], g_hudGlyphSizes[eHUDGLYPH_LAP][1]);
		SET_QUAD_GLYPH(this->vertices[3], g_hudGlyphs[eHUDGLYPH_LAP]);
		this->phase = PHASE_SHOWS;
		break;
	case PHASE_ENDS:
		DELETE_ACTION(this);
		break;
	}
}

// Address: 0x00103AE0
// Draws the four strips while the owner's partFlags has bit 16. The first strip's texture coordinates are set here,
// the others in Exec0Default.
void CLapCounter::DrawListDefault(unsigned phase) {
	DWORD colour = this->alpha << 24 | 0xFFFFFF;
	CActBase * owner = g_lpActMan->GetAction(this->ownerId);
	if (this->phase == PHASE_SHOWS) {
		switch (phase) {
		case eDRAWPHASE_OPAQUE1:
		case eDRAWPHASE_SORTED1:
		case eDRAWPHASE_OPAQUE2:
		case eDRAWPHASE_SORTED2:
			if (((CMissionWindow *)owner)->partFlags & eWINDOWPART_LAPS) {
				BOOL blend = g_alphaBlendEnabled;
				SET_ALPHA_BLEND(TRUE);
				SET_TEXTURE(0, this->texIndex);
				SET_TEXTURE(1, -1);
				if (this->quad->BeginBatch() >= 0) {
					this->vertices[0][0].colour = colour;
					this->vertices[0][1].colour = colour;
					this->vertices[0][2].colour = colour;
					this->vertices[0][3].colour = colour;
					SET_QUAD_GLYPH(this->vertices[0], g_hudLargeDigitGlyphs[this->lap]);
					HudWriteQuad(this->quad, this->vertices[0], eQUADSOURCE_FOURCORNERS, HudDx(1));
					this->vertices[1][0].colour = colour;
					this->vertices[1][1].colour = colour;
					this->vertices[1][2].colour = colour;
					this->vertices[1][3].colour = colour;
					HudWriteQuad(this->quad, this->vertices[1], eQUADSOURCE_FOURCORNERS, HudDx(1));
					this->vertices[2][0].colour = colour;
					this->vertices[2][1].colour = colour;
					this->vertices[2][2].colour = colour;
					this->vertices[2][3].colour = colour;
					HudWriteQuad(this->quad, this->vertices[2], eQUADSOURCE_FOURCORNERS, HudDx(1));
					this->vertices[3][0].colour = colour;
					this->vertices[3][1].colour = colour;
					this->vertices[3][2].colour = colour;
					this->vertices[3][3].colour = colour;
					HudWriteQuad(this->quad, this->vertices[3], eQUADSOURCE_FOURCORNERS, HudDx(1));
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

// Address: 0x00220350
float g_lapDigitX = 472.0f;

// Address: 0x00220354
float g_lapDigitY = 114.0f;

// Address: 0x00220358
float g_lapsDigitX = 520.0f;

// Address: 0x0022035C
float g_lapsDigitY = 122.0f;

// Address: 0x00220360
D3DVECTOR g_lapLayoutOffsets[20] = {
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ -429.0f, 257.0f, 0.0f },
	{ -149.0f, 257.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ -429.0f, 82.0f, 0.0f },
	{ -149.0f, 82.0f, 0.0f },
	{ -309.0f, 290.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f },
	{ -429.0f, 82.0f, 0.0f },
	{ -149.0f, 82.0f, 0.0f },
	{ -429.0f, 290.0f, 0.0f },
	{ -149.0f, 290.0f, 0.0f }
};
