/* JSRF Decompilation: JSRF/MissionClock.cpp
Object 0x0010E8F0-0x0010F4FD: the action CMissionClock (vtable
0x001D23F0, 16 slots; the exception handler 0x00189CA8 serves its constructor and its
destructor).

Evidence for the edges. The previous object (MissionWindowInterface and the window objects up to
0x0010E8EF) is followed by 0x0010E8F0, a constructor that stores the vtable 0x001D23F0 (at
0x0010E940), then the destructor 0x0010EAB0 (the same handler), Exec0Default (slot 1,
0x0010EB10), DrawListDefault (slot 3, 0x0010EC10, with the jump table 0x0010F3D4 and the byte
table 0x0010F3E0), two methods that Exec0Default calls through the table 0x002216E0 (0x0010F3F0,
0x0010F410), a free function (0x0010F4B0) and the scalar deleting destructor 0x0010F4E0
(slot 0). 0x0010F500 is a constructor that stores another vtable (0x001D24F0, MissionMenuLabel).
Objects.py cut this range at 0x0010EB10 as well; the vtable shows that 0x0010EB10 and
0x0010EC10 are slots 1 and 3 of this class.
*/

#include "MissionClock.hpp"
#include "CTextureSlots.hpp"
#include "Files.hpp"

// Address: 0x0010E8F0
// Status: matching
// Makes the clock of the window of the owner ownerId. Without a quad object (g_drawFactory
// refuses) the action deletes itself. frames is the time in frames (the caller of the test-run
// clear screen passes the score), kind the kind of clock.
CMissionClock::CMissionClock(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, DWORD frames, int kind, DWORD wholeSeconds, eACTID ownerId, DWORD flags) :
	CActBase(lpParent, ActID, ActFlag) {
	this->ownerId = ownerId;
	this->flags = flags;
	this->player = 0;
	this->quad = NULL;
	*(DWORD *)&this->time = 0xBF800000;
	this->total = (float)frames;
	this->lastTime_MAYBE = 0;
	this->playerKnown_MAYBE = 0;
	this->yOffset = 0.0f;
	this->type = kind;
	this->wholeSeconds_MAYBE = wholeSeconds;
	this->extraFlags_MAYBE = 0;
	this->hidden = 0;
	if (g_drawFactory->createChild(0x10, 0, &this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->colour = this->type != 3 ? 0xFFFFFFFF : 0xFF6496FF;
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_SPRNORM, 0, 0, 0));
		this->label[0].u = g_hudGlyphs[2].u0;
		this->label[0].v = g_hudGlyphs[2].v0;
		this->label[1].u = g_hudGlyphs[2].u1;
		this->label[1].v = g_hudGlyphs[2].v0;
		this->label[2].u = g_hudGlyphs[2].u0;
		this->label[2].v = g_hudGlyphs[2].v1;
		this->label[3].u = g_hudGlyphs[2].u1;
		this->label[3].v = g_hudGlyphs[2].v1;
		WriteDigits(0, 2, this->digits[0], 0);
		WriteDigits(0, 2, this->digits[1], 0);
		WriteDigits(0, 2, this->digits[2], 0);
	}
}

// Address: 0x0010EAB0
// Status: matching
CMissionClock::~CMissionClock() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x0010EB10
// Status: matching
// Sets the time through the method of the kind (table 0x002216E0), keeps it between 0 and an
// hour and makes the digits of minutes, seconds and hundredths.
void CMissionClock::Exec0Default() {
	if (this->playerKnown_MAYBE == 0 && (this->flags & 0x80000000)) {
		CActBase * owner = g_lpActMan->GetAction(this->ownerId);
		if (owner != NULL) {
			this->player = ((CMissionWindow *)owner)->PlayerCursor();
		}
	}
	(this->*g_missionClockMethods[this->type])();
	if (this->time < 0.0f) {
		this->time = 0.0f;
	}
	if (this->time > 3600.0f) {
		this->time = 3600.0f;
	}
	UINT seconds = tint(this->time);
	WriteDigits(seconds / 60, 2, this->digits[0], 0);
	WriteDigits(seconds % 60, 2, this->digits[1], 0);
	float tenths = (this->time - (float)seconds) * 10.0f;
	float scaled = tenths * 10.0f;
	int hundredths = tint(scaled);
	WriteDigits(hundredths, 2, this->digits[2], 0);
}

// Address: 0x0010EC10
// Status: matching
// Passes 0, 3, 5 and 8 draw the clock: minutes and seconds as two glyph quads each, the
// hundredths as two and the label twice (the second one at the offset of the second glyph pair),
// at the origin of the window of the owner's player when bit 31 of flags is set. The kinds 1 and 4
// use the small glyphs (16 by 19), the others the big ones (25 by 27). Passes 2 and 7 sort the
// action in front. The origin is an array in the original (the stack slots follow it), the loops are
// do-while with the glyph pointer set before the digit pointer, and the glyph pointer is what is
// passed to the quad object.
void CMissionClock::DrawListDefault(unsigned phase) {
	float origin[2] = { 0.0f, 0.0f };
	if (!(this->hidden & 0x80000000)) {
		switch (phase) {
		case 0:
		case 3:
		case 5:
		case 8:
			if (g_texIndexPerStage[0] != this->texIndex) {
				g_texIndexPerStage[0] = this->texIndex;
				g_pMGameGLInterface->setTextureByIndex(0, this->texIndex);
			}
			if (g_texIndexPerStage[1] != -1) {
				g_texIndexPerStage[1] = -1;
				g_pMGameGLInterface->setTextureByIndex(1, -1);
			}
			if (this->quad->BeginBatch() >= 0) {
				int i;
				int * digit;
				MenuVertex * vertex;
				if (this->flags & 0x80000000) {
					origin[0] = g_playerOriginOffsets_MAYBE[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][0];
					origin[1] = g_playerOriginOffsets_MAYBE[this->player + g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) * 4][1];
				}
				origin[1] = origin[1] + this->yOffset;
				BOOL blend = g_alphaBlendEnabled;
				if (g_alphaBlendEnabled != TRUE) {
					g_alphaBlendEnabled = TRUE;
					g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
				}
				for (i = 0; i < 4; i++) {
					this->glyph[i].colour = this->colour;
					this->glyph[i].specular_MAYBE = this->colour;
					this->label[i].colour = this->colour;
					this->label[i].specular_MAYBE = this->colour;
				}
				i = 0;
				vertex = this->glyph;
				digit = this->digits[0];
				do {
					this->glyph[0].x = origin[0] + g_glyphPositions1_MAYBE[i + this->type * 2][0];
					this->glyph[0].y = origin[1] + g_glyphPositions1_MAYBE[i + this->type * 2][1];
					switch (this->type) {
					case 1:
					case 4:
						this->glyph[1].x = this->glyph[0].x + 16.0f;
						this->glyph[2].y = this->glyph[0].y + 19.0f;
						this->glyph[0].u = g_hudDigitGlyphs[*digit].u0;
						this->glyph[0].v = g_hudDigitGlyphs[*digit].v0;
						this->glyph[1].u = g_hudDigitGlyphs[*digit].u1;
						this->glyph[1].v = g_hudDigitGlyphs[*digit].v0;
						this->glyph[2].u = g_hudDigitGlyphs[*digit].u0;
						this->glyph[2].v = g_hudDigitGlyphs[*digit].v1;
						this->glyph[3].u = g_hudDigitGlyphs[*digit].u1;
						this->glyph[3].v = g_hudDigitGlyphs[*digit].v1;
						break;
					default:
						this->glyph[1].x = this->glyph[0].x + 25.0f;
						this->glyph[2].y = this->glyph[0].y + 27.0f;
						this->glyph[0].u = g_hudSlotGlyphs[*digit].u0;
						this->glyph[0].v = g_hudSlotGlyphs[*digit].v0;
						this->glyph[1].u = g_hudSlotGlyphs[*digit].u1;
						this->glyph[1].v = g_hudSlotGlyphs[*digit].v0;
						this->glyph[2].u = g_hudSlotGlyphs[*digit].u0;
						this->glyph[2].v = g_hudSlotGlyphs[*digit].v1;
						this->glyph[3].u = g_hudSlotGlyphs[*digit].u1;
						this->glyph[3].v = g_hudSlotGlyphs[*digit].v1;
					}
					this->glyph[1].y = this->glyph[0].y;
					this->glyph[2].x = this->glyph[0].x;
					this->glyph[3].x = this->glyph[1].x;
					this->glyph[3].y = this->glyph[2].y;
					this->quad->WriteQuad(vertex, FALSE);
					i++;
					digit++;
				} while (i < 2);
				i = 0;
				digit = this->digits[1];
				do {
					this->glyph[0].x = origin[0] + g_glyphPositions2_MAYBE[i + this->type * 2][0];
					this->glyph[0].y = origin[1] + g_glyphPositions2_MAYBE[i + this->type * 2][1];
					switch (this->type) {
					case 1:
					case 4:
						this->glyph[1].x = this->glyph[0].x + 16.0f;
						this->glyph[2].y = this->glyph[0].y + 19.0f;
						this->glyph[0].u = g_hudDigitGlyphs[*digit].u0;
						this->glyph[0].v = g_hudDigitGlyphs[*digit].v0;
						this->glyph[1].u = g_hudDigitGlyphs[*digit].u1;
						this->glyph[1].v = g_hudDigitGlyphs[*digit].v0;
						this->glyph[2].u = g_hudDigitGlyphs[*digit].u0;
						this->glyph[2].v = g_hudDigitGlyphs[*digit].v1;
						this->glyph[3].u = g_hudDigitGlyphs[*digit].u1;
						this->glyph[3].v = g_hudDigitGlyphs[*digit].v1;
						break;
					default:
						this->glyph[1].x = this->glyph[0].x + 25.0f;
						this->glyph[2].y = this->glyph[0].y + 27.0f;
						this->glyph[0].u = g_hudSlotGlyphs[*digit].u0;
						this->glyph[0].v = g_hudSlotGlyphs[*digit].v0;
						this->glyph[1].u = g_hudSlotGlyphs[*digit].u1;
						this->glyph[1].v = g_hudSlotGlyphs[*digit].v0;
						this->glyph[2].u = g_hudSlotGlyphs[*digit].u0;
						this->glyph[2].v = g_hudSlotGlyphs[*digit].v1;
						this->glyph[3].u = g_hudSlotGlyphs[*digit].u1;
						this->glyph[3].v = g_hudSlotGlyphs[*digit].v1;
					}
					this->glyph[1].y = this->glyph[0].y;
					this->glyph[2].x = this->glyph[0].x;
					this->glyph[3].x = this->glyph[1].x;
					this->glyph[3].y = this->glyph[2].y;
					this->quad->WriteQuad(vertex, FALSE);
					i++;
					digit++;
				} while (i < 2);
				i = 0;
				digit = this->digits[2];
				do {
					this->glyph[0].x = origin[0] + g_glyphPositions3_MAYBE[i + this->type * 2][0];
					this->glyph[0].y = origin[1] + g_glyphPositions3_MAYBE[i + this->type * 2][1];
					*(DWORD *)&this->glyph[1].y = *(DWORD *)&this->glyph[0].y;
					*(DWORD *)&this->glyph[2].x = *(DWORD *)&this->glyph[0].x;
					float right = this->glyph[0].x + 16.0f;
					this->glyph[1].x = right;
					float bottom = this->glyph[0].y + 19.0f;
					this->glyph[2].y = bottom;
					this->glyph[3].x = right;
					this->glyph[3].y = bottom;
					this->glyph[0].u = g_hudDigitGlyphs[*digit].u0;
					this->glyph[0].v = g_hudDigitGlyphs[*digit].v0;
					this->glyph[1].u = g_hudDigitGlyphs[*digit].u1;
					this->glyph[1].v = g_hudDigitGlyphs[*digit].v0;
					this->glyph[2].u = g_hudDigitGlyphs[*digit].u0;
					this->glyph[2].v = g_hudDigitGlyphs[*digit].v1;
					this->glyph[3].u = g_hudDigitGlyphs[*digit].u1;
					this->glyph[3].v = g_hudDigitGlyphs[*digit].v1;
					this->quad->WriteQuad(vertex, FALSE);
					i++;
					digit++;
				} while (i < 2);
				i = 0;
				do {
					this->label[0].x = origin[0] + g_labelPositions_MAYBE[i + this->type * 2][0];
					this->label[0].y = origin[1] + g_labelPositions_MAYBE[i + this->type * 2][1];
					float width = g_gaugeSizes[2][0];
					*(DWORD *)&this->label[1].y = *(DWORD *)&this->label[0].y;
					*(DWORD *)&this->label[2].x = *(DWORD *)&this->label[0].x;
					this->label[1].x = width + this->label[0].x;
					float height = g_gaugeSizes[2][1];
					*(DWORD *)&this->label[3].x = *(DWORD *)&this->label[1].x;
					this->label[2].y = height + this->label[0].y;
					*(DWORD *)&this->label[3].y = *(DWORD *)&this->label[2].y;
					this->quad->WriteQuad(this->label, FALSE);
					i++;
				} while (i < 2);
				this->saved = this->quad->EndBatch();
				this->quad->SetScale(1.4f, 0.0f);
				this->quad->DrawQuads(this->saved);
				if (g_alphaBlendEnabled != blend) {
					g_alphaBlendEnabled = blend;
					g_pMGameGLInterface->setAlphaBlendEnabled(blend);
				}
			}
			break;
		case 2:
		case 7:
			this->m_fZ = 1.0f;
			break;
		}
	}
}

// Address: 0x0010F3F0
// Status: matching
// Time of the kinds 0, 1 and 4 to 6: the frames the clock was made with, in seconds.
void CMissionClock::SetTimeFromTotal() {
	this->time = this->total * 0.016666668f;
}

// Address: 0x0010F410
// Status: matching
// Time of the kinds 2 and 3: the frames that action 9 counts, in seconds (0 without it). Kind 2
// shows it red up to 30 seconds.
void CMissionClock::SetTimeFromCounter() {
	if (g_lpActMan->GetGlobal(eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED) > 1) {
		this->yOffset = 40.0f;
	}
	CActBase * counter = g_lpActMan->GetAction((eACTID)9);
	if (counter != NULL) {
		this->time = (float)*(UINT *)((BYTE *)counter + 0x1048) * 0.016666668f;
	} else {
		this->time = 0.0f;
	}
	if (this->type == 2) {
		if (this->time > 30.0f) {
			this->colour = 0xFFFFFFFF;
		} else {
			this->colour = 0xFFFF0000;
		}
	}
}

// Address: 0x0010F4B0
// Status: matching
void __cdecl SetClockHidden(CMissionClock * clock, BOOL hidden) {
	if (clock != NULL) {
		if (hidden) {
			clock->hidden |= 0x80000000;
		} else {
			clock->hidden &= 0x7FFFFFFF;
		}
	}
}

// 0x0010F4E0 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x0010F4E0
// Status: matching
// CMissionClock::`scalar_deleting_destructor', generated with the vtable.
