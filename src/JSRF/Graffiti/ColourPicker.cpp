/* JSRF Decompilation: JSRF/Graffiti/ColourPicker.cpp
Object 0x0012B530-0x0012C9CF: the members of the graffiti menu CGraffitiMenu (the action
eACTID_GRAFFITIMENU) for the colour picker: they make, free and clear its texture (0x12B530-0x12BDF0),
step its cursor (0x12BE10), paint the cursor into the texture (0x12C010) and draw the picker
(0x12C500). Functions are in original address order; compiled alone, the object emits them in that
order.
*/

#include "GraffitiMenuTypes.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Input/PadHost.hpp"

// The quad of the glyph of the tool
// Address: 0x00258FA8
GraffitiVertex g_pickerGlyphQuad[4] = {0};

// The surface the colour picker is painted into and the quad of the cursor box (its last two vertices also
// place the palette)
// Address: 0x00259008
// Layout: stand-in (the surface and the cursor quad as one struct: alone, the quad is aligned on 8, and the original has it at 0x0025900C right behind the surface)
struct ColourPickerCursor {
	CSurfaceBase * surface;
	GraffitiVertex quad[4];
};
ColourPickerCursor g_pickerCursor = {0};

// The quad of the frame of the picked colour
// Address: 0x00259070
GraffitiVertex g_pickerColourQuad[4] = {0};

// The quad buffer that draws them
// Address: 0x002590D0
CQuadBatch * g_pickerQuads = NULL;

// Address: 0x0012B530
// Status: matching
// Makes the texture of the colour picker (the cursor and a 256 by 256 picture) and paints it: the
// 8 by 16 swatches of 10 by 10 pixels from the colour table, the 10 by 10 white shape at (200, 0), the
// five 24 by 24 glyphs at (0, 200) and the 20 by 20 frame at (200, 50) around the picked colour.
void CGraffitiMenu::CreateColourPicker() {
	BYTE * locked;
	if (g_drawFactory->createChild(4, 0, &g_pickerQuads) < 0) {
		g_pickerQuads = NULL;
	}
	g_pMGameGLInterface->SetAddressMode(0, 0);
	this->keyD = g_textureSlots.CreateRenderTargetKey(0x100);
	g_pMGameGLInterface->SetAddressMode(0, 1);
	g_pMGameGLInterface->CreateSurface(0, 0, g_textureSlots.getTexIndex(this->keyD), 2, (CSurface **)&g_pickerCursor.surface);
	g_pickerCursor.surface->Fill(0xFFFFFFFF);
	g_pickerCursor.surface->Lock((void **)&locked, 0, 0);
	this->pixels = locked;
	UINT colour = 0;
	for (UINT row = 0; row < 8; row++) {
		for (UINT column = 0; column < 16; column++) {
			for (UINT y = 0; y < 10; y++) {
				for (UINT x = 0; x < 10; x++) {
					UINT offset = row * 0x2800 + y * 0x400 + column * 0x28 + x * 4;
					this->pixels[offset + 2] = g_pickerColours[colour];
					this->pixels[offset + 1] = g_pickerColours[colour + 1];
					this->pixels[offset + 0] = g_pickerColours[colour + 2];
					this->pixels[offset + 3] = 0xFF;
				}
			}
			colour += 3;
		}
	}
	for (UINT y = 0; y < 10; y++) {
		for (UINT x = 0; x < 10; x++) {
			UINT offset = y * 0x400 + x * 4 + 0x320;
			if (g_pickerCursorMask[y * 10 + x] != 0) {
				this->pixels[offset + 2] = 0xFF;
				this->pixels[offset + 1] = 0xFF;
				this->pixels[offset + 0] = 0xFF;
				this->pixels[offset + 3] = 0xFF;
			} else {
				this->pixels[offset + 2] = 0;
				this->pixels[offset + 1] = 0;
				this->pixels[offset + 0] = 0;
				this->pixels[offset + 3] = 0;
			}
		}
	}
	UINT left = 0;
	for (UINT glyph = 0; glyph < 5; glyph++) {
		for (UINT y = 0; y < 0x18; y++) {
			for (UINT x = left; x < left + 0x18; x++) {
				UINT offset = 0x32000 + y * 0x400 + x * 4;
				if (g_brushShapes[glyph * 0x18 + y][x - left] != 0) {
					this->pixels[offset + 2] = 0xFF;
					this->pixels[offset + 1] = 0xFF;
					this->pixels[offset + 0] = 0xFF;
					this->pixels[offset + 3] = 0xFF;
				} else {
					this->pixels[offset + 2] = 0;
					this->pixels[offset + 1] = 0;
					this->pixels[offset + 0] = 0;
					this->pixels[offset + 3] = 0;
				}
			}
		}
		left += 0x18;
	}
	for (UINT y = 0; y < 20; y++) {
		for (UINT x = 0; x < 20; x++) {
			UINT offset = y * 0x400 + x * 4 + 0xCB20;
			if (g_pickerFrameMask[y * 20 + x] == 0) {
				this->pixels[offset + 2] = this->colourR;
				this->pixels[offset + 1] = this->colourG;
				this->pixels[offset + 0] = this->colourB;
				this->pixels[offset + 3] = 0xFF;
			} else {
				this->pixels[offset + 2] = 0xFF;
				this->pixels[offset + 1] = 0xFF;
				this->pixels[offset + 0] = 0xFF;
				this->pixels[offset + 3] = 0xFF;
			}
		}
	}
	this->pickerBlink = 0;
	g_pickerCursor.surface->Unlock();
}

// Address: 0x0012BDA0
// Status: matching
// Releases the cursor of the colour picker and frees its texture and surface.
void CGraffitiMenu::FreeColourPicker() {
	if (g_pickerQuads != NULL) {
		g_pickerQuads->Release();
		g_pickerQuads = NULL;
	}
	if (this->keyD != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->keyD);
	}
	if (g_pickerCursor.surface != NULL) {
		operator delete(g_pickerCursor.surface);
		g_pickerCursor.surface = NULL;
	}
}

// Address: 0x0012BDF0
// Status: matching
// Clears the cursor, the texture key and the surface of the colour picker.
void CGraffitiMenu::ClearColourPicker() {
	g_pickerQuads = NULL;
	this->keyD = 0xFFFFFFFF;
	g_pickerCursor.surface = NULL;
}

// Address: 0x0012BE10
// Status: matching
// Steps the colour picker with the direction buttons: each button counts the frames it is held and
// repeats after 25 frames; the picker is 16 columns of shades by 8 rows, and the colour is read from
// the table at its position.
void CGraffitiMenu::InputColourPicker() {
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x1000) {
		this->holdUp++;
	} else {
		this->holdUp = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x2000) {
		this->holdDown++;
	} else {
		this->holdDown = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
		this->holdLeft++;
	} else {
		this->holdLeft = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
		this->holdRight++;
	} else {
		this->holdRight = 0;
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || this->holdLeft > 25) {
		this->PlayMenuSound(3);
		if (this->holdLeft > 25) {
			this->holdLeft = 20;
		}
		this->pickerColumn -= 1.0f;
		if (this->pickerColumn < 0.0f) {
			this->pickerColumn = 15.0f;
		}
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || this->holdRight > 25) {
		this->PlayMenuSound(3);
		if (this->holdRight > 25) {
			this->holdRight = 20;
		}
		this->pickerColumn += 1.0f;
		if (this->pickerColumn > 15.0f) {
			this->pickerColumn = 0;
		}
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x1000) || this->holdUp > 25) {
		this->PlayMenuSound(3);
		if (this->holdUp > 25) {
			this->holdUp = 20;
		}
		this->pickerRow -= 1.0f;
		if (this->pickerRow < 0.0f) {
			this->pickerRow = 7.0f;
		}
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x2000) || this->holdDown > 25) {
		this->PlayMenuSound(3);
		if (this->holdDown > 25) {
			this->holdDown = 20;
		}
		this->pickerRow += 1.0f;
		if (this->pickerRow > 7.0f) {
			this->pickerRow = 0;
		}
	}
	int index = (int)((this->pickerRow * 16.0f + this->pickerColumn) * 3.0f);
	this->colourR = g_pickerColours[index];
	this->colourG = g_pickerColours[index + 1];
	this->colourB = g_pickerColours[index + 2];
}

// Address: 0x0012C010
// Status: matching
// Draws the cursor of the colour picker into its texture: a 10 by 10 picture at (200, 0) in the colour
// of the outline and the 20 by 20 picture at (200, 50) in the colour that is picked, then counts the
// frames of its blink. The loops are rolled in the source: VC7 unrolls them by 5 and by 4 as the original.
// `offset` is one local of the whole function: declared in each loop, it renumbers the temporaries and the
// second unrolled copy of the second picture gets [ebx + eax + k] addresses
// The second picture is 20 rows high (the original's row bound is 0xCB24 + 20 * 0x400).
void CGraffitiMenu::DrawColourPickerCursor() {
	BYTE * locked;
	UINT offset;
	g_pickerCursor.surface->Lock((void **)&locked, 0, 0);
	this->pixels = locked;
	for (UINT y = 0; y < 10; y++) {
		for (UINT x = 0; x < 10; x++) {
			offset = y * 0x400 + x * 4 + 0x320;
			if (g_pickerCursorMask[y * 10 + x] != 0) {
				this->pixels[offset + 2] = this->blinkR;
				this->pixels[offset + 1] = this->blinkG;
				this->pixels[offset + 0] = this->blinkB;
				this->pixels[offset + 3] = 0xFF;
			} else {
				this->pixels[offset + 2] = 0;
				this->pixels[offset + 1] = 0;
				this->pixels[offset + 0] = 0;
				this->pixels[offset + 3] = 0;
			}
		}
	}
	for (UINT y = 0; y < 20; y++) {
		for (UINT x = 0; x < 20; x++) {
			offset = y * 0x400 + x * 4 + 0xCB20;
			if (g_pickerFrameMask[y * 20 + x] == 0) {
				this->pixels[offset + 2] = this->colourR;
				this->pixels[offset + 1] = this->colourG;
				this->pixels[offset + 0] = this->colourB;
				this->pixels[offset + 3] = 0xFF;
			} else {
				this->pixels[offset + 2] = 0xFF;
				this->pixels[offset + 1] = 0xFF;
				this->pixels[offset + 0] = 0xFF;
				this->pixels[offset + 3] = 0xFF;
			}
		}
	}
	g_pickerCursor.surface->Unlock();
	if (++this->pickerBlink > 0x24) {
		this->pickerBlink = 0;
	}
}

// Address: 0x0012C500
// Status: matching
// The cursor box products are parenthesized, `(this->pickerColumn * 10.0f) + 420.0f`: VC7 keeps the parentheses
// of a float expression, and without them it schedules the setParameters pushes of the second and fourth
// quads at other places among the vertex stores (likely a macro in the original).
// Draws the colour picker after DrawColourPickerCursor has painted its texture: the 160 by 80 palette
// (the texture of keyD) at (420, 358), the cursor box on the swatch (pickerColumn, pickerRow) at 10 pixels per
// step, the glyph of the tool and the 20 by 20 frame of the picked colour.
void CGraffitiMenu::DrawColourPicker() {
	DrawColourPickerCursor();
	if (g_pickerQuads->BeginBatch() >= 0) {
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->keyD)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->keyD);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->keyD));
		}
		GraffitiVertex * pair = &g_pickerCursor.quad[2];
		pair[0].x = 420.0f;
		pair[0].y = 358.0f;
		pair[0].colour = -1;
		pair[0].specular_MAYBE = 0;
		pair[0].u = 0.0f;
		pair[0].v = 0.0f;
		pair[1].x = 580.0f;
		pair[1].y = 438.0f;
		pair[1].colour = -1;
		pair[1].specular_MAYBE = 0;
		pair[1].u = 160.0f;
		pair[1].v = 80.0f;
		g_pickerQuads->SetScale(2.0f, -0.1f);
		g_pickerQuads->WriteQuad(pair, 1);
		g_pickerCursor.quad[0].x = (this->pickerColumn * 10.0f) + 420.0f;
		g_pickerCursor.quad[0].y = (this->pickerRow * 10.0f) + 358.0f;
		g_pickerCursor.quad[0].colour = -1;
		g_pickerCursor.quad[0].specular_MAYBE = -1;
		g_pickerCursor.quad[0].u = 200.0f;
		g_pickerCursor.quad[0].v = 0.0f;
		g_pickerCursor.quad[1].x = (this->pickerColumn * 10.0f) + 430.0f;
		g_pickerCursor.quad[1].y = (this->pickerRow * 10.0f) + 358.0f;
		g_pickerCursor.quad[1].colour = -1;
		g_pickerCursor.quad[1].specular_MAYBE = -1;
		g_pickerCursor.quad[1].u = 210.0f;
		g_pickerCursor.quad[1].v = 0.0f;
		g_pickerCursor.quad[2].x = (this->pickerColumn * 10.0f) + 420.0f;
		g_pickerCursor.quad[2].y = (this->pickerRow * 10.0f) + 368.0f;
		g_pickerCursor.quad[2].colour = -1;
		g_pickerCursor.quad[2].specular_MAYBE = -1;
		g_pickerCursor.quad[2].u = 200.0f;
		g_pickerCursor.quad[2].v = 10.0f;
		g_pickerCursor.quad[3].x = (this->pickerColumn * 10.0f) + 430.0f;
		g_pickerCursor.quad[3].y = (this->pickerRow * 10.0f) + 368.0f;
		g_pickerCursor.quad[3].colour = -1;
		g_pickerCursor.quad[3].specular_MAYBE = -1;
		g_pickerCursor.quad[3].u = 210.0f;
		g_pickerCursor.quad[3].v = 10.0f;
		g_pickerQuads->SetScale(2.0f, -0.1f);
		g_pickerQuads->WriteQuad(g_pickerCursor.quad, 0);
		g_pickerGlyphQuad[0].x = 390.0f;
		g_pickerGlyphQuad[0].y = 404.0f;
		g_pickerGlyphQuad[0].colour = -1;
		g_pickerGlyphQuad[0].specular_MAYBE = 0;
		g_pickerGlyphQuad[0].u = (float)(this->tool * 24);
		g_pickerGlyphQuad[0].v = 200.0f;
		g_pickerGlyphQuad[1].x = 414.0f;
		g_pickerGlyphQuad[1].y = 404.0f;
		g_pickerGlyphQuad[1].colour = -1;
		g_pickerGlyphQuad[1].specular_MAYBE = 0;
		g_pickerGlyphQuad[1].u = (float)(this->tool * 24) + 24.0f;
		g_pickerGlyphQuad[1].v = 200.0f;
		g_pickerGlyphQuad[2].x = 390.0f;
		g_pickerGlyphQuad[2].y = 428.0f;
		g_pickerGlyphQuad[2].colour = -1;
		g_pickerGlyphQuad[2].specular_MAYBE = 0;
		g_pickerGlyphQuad[2].u = (float)(this->tool * 24);
		g_pickerGlyphQuad[2].v = 224.0f;
		g_pickerGlyphQuad[3].x = 414.0f;
		g_pickerGlyphQuad[3].y = 428.0f;
		g_pickerGlyphQuad[3].colour = -1;
		g_pickerGlyphQuad[3].specular_MAYBE = 0;
		g_pickerGlyphQuad[3].u = (float)(this->tool * 24) + 24.0f;
		g_pickerGlyphQuad[3].v = 224.0f;
		g_pickerQuads->SetScale(2.0f, -0.1f);
		g_pickerQuads->WriteQuad(g_pickerGlyphQuad, 0);
		g_pickerColourQuad[0].x = 394.0f;
		g_pickerColourQuad[0].y = 364.0f;
		g_pickerColourQuad[0].colour = -1;
		g_pickerColourQuad[0].specular_MAYBE = 0;
		g_pickerColourQuad[0].u = 200.0f;
		g_pickerColourQuad[0].v = 50.0f;
		g_pickerColourQuad[1].x = 414.0f;
		g_pickerColourQuad[1].y = 364.0f;
		g_pickerColourQuad[1].colour = -1;
		g_pickerColourQuad[1].specular_MAYBE = 0;
		g_pickerColourQuad[1].u = 220.0f;
		g_pickerColourQuad[1].v = 50.0f;
		g_pickerColourQuad[2].x = 394.0f;
		g_pickerColourQuad[2].y = 384.0f;
		g_pickerColourQuad[2].colour = -1;
		g_pickerColourQuad[2].specular_MAYBE = 0;
		g_pickerColourQuad[2].u = 200.0f;
		g_pickerColourQuad[2].v = 70.0f;
		g_pickerColourQuad[3].x = 414.0f;
		g_pickerColourQuad[3].y = 384.0f;
		g_pickerColourQuad[3].colour = -1;
		g_pickerColourQuad[3].specular_MAYBE = 0;
		g_pickerColourQuad[3].u = 220.0f;
		g_pickerColourQuad[3].v = 70.0f;
		g_pickerQuads->SetScale(2.0f, -0.1f);
		g_pickerQuads->WriteQuad(g_pickerColourQuad, 0);
		g_pickerQuads->EndBatch();
	}
	g_pickerQuads->DrawQuads(-1);
}

extern BYTE g_pickerColours[384];

extern BYTE g_pickerCursorMask[100];

extern BYTE g_pickerFrameMask[400];

extern float g_pickerSizes_MAYBE[5];

extern int g_pickerSteps_MAYBE[16];

// Address: 0x002280E8
BYTE g_pickerColours[384] = { 0xff, 0, 0, 0xff, 0xff, 0, 0, 0xff, 0, 0, 0xff, 0xff, 0, 0, 0xff, 0xff, 0, 0xff, 0xf9, 0xf9, 0xff, 0xe0, 0xe0, 0xe6, 0xd3, 0xd3, 0xd9, 0xc7, 0xc7, 0xcc, 0xb4, 0xb4, 0xb9, 0xaa, 0xaa, 0xaf, 0xa6, 0xa6, 0xa6, 0x99, 0x99, 0x99, 0x8c, 0x8c, 0x8c, 0x80, 0x80, 0x80, 0xdf, 0, 0x29, 0xf9, 0xf4, 0, 0, 0x9f, 0x62, 0, 0xb2, 0xeb, 0x3d, 0x11, 0x7b, 0xe2, 0, 0x7f, 0x73, 0x73, 0x73, 0x66, 0x66, 0x66, 0x59, 0x59, 0x59, 0x4d, 0x4d, 0x4d, 0x40, 0x40, 0x40, 0x33, 0x33, 0x33, 0x26, 0x26, 0x26, 0x1a, 0x1a, 0x1a, 0xd, 0xd, 0xd, 1, 1, 1, 0xf3, 0x9e, 0x77, 0xf6, 0xb5, 0x80, 0xf9, 0xcd, 0x8a, 0xff, 0xf9, 0x9d, 0xc7, 0xe1, 0x9e, 0xa8, 0xd5, 0x9d, 0x89, 0xca, 0x9d, 0x8c, 0xcc, 0xca, 0x8d, 0xcf, 0xf4, 0x94, 0xaa, 0xd6, 0x95, 0x95, 0xc6, 0x96, 0x81, 0xb7, 0xae, 0x88, 0xb8, 0xc7, 0x90, 0xba, 0xf4, 0xa0, 0xbd, 0xf4, 0x9f, 0x9b, 0xea, 0x6b, 0x48, 0xf0, 0x94, 0x50, 0xf5, 0xb7, 0x57, 0xfd, 0xf6, 0x66, 0xa9, 0xd4, 0x6d, 0x78, 0xc4, 0x70, 0x2f, 0xb4, 0x72, 0x3c, 0xb8, 0xb5, 0x3f, 0xbb, 0xef, 0x5f, 0x8a, 0xc5, 0x66, 0x6e, 0xb0, 0x6a, 0x4f, 0x9a, 0x8e, 0x56, 0x9b, 0xaf, 0x5d, 0x9c, 0xed, 0x6b, 0x9e, 0xec, 0x6b, 0x76, 0xdf, 0, 0x29, 0xe7, 0x65, 0x1a, 0xee, 0x9c, 0, 0xf9, 0xf4, 0, 0x7d, 0xc6, 0x22, 0, 0xb0, 0x3b, 0, 0x9f, 0x62, 0, 0xa4, 0x9e, 0, 0xb2, 0xeb, 0, 0x69, 0xb3, 0x32, 0x43, 0x95, 0x3d, 0x11, 0x7b, 0x66, 9, 0x7b, 0x92, 0, 0x7b, 0xe2, 0, 0x7f, 0xe1, 0, 0x57, 0x96, 0, 0x18, 0x9b, 0x41, 0xe, 0xa0, 0x68, 0, 0xa8, 0xa4, 0, 0x52, 0x84, 0x13, 0, 0x75, 0x24, 0, 0x69, 0x3f, 0, 0x6d, 0x69, 0, 0x77, 0x9e, 0, 0x44, 0x77, 0x1e, 0x2a, 0x63, 0x26, 7, 0x51, 0x42, 4, 0x51, 0x61, 0, 0x51, 0x98, 0, 0x53, 0x97, 0, 0x38, 0x6c, 0, 0xe, 0x70, 0x2d, 7, 0x74, 0x4a, 0, 0x7a, 0x77, 0, 0x3a, 0x5f, 0xb, 0, 0x54, 0x18, 0, 0x4b, 0x2c, 0, 0x4e, 0x4b, 0, 0x55, 0x72, 0, 0x2f, 0x55, 0x13, 0x1c, 0x46, 0x19, 4, 0x39, 0x2e, 2, 0x39, 0x44, 0, 0x39, 0x6e, 0, 0x3b, 0x6d, 0, 0x26, 0xcb, 0xb9, 0x9c, 0x9e, 0x8b, 0x75, 0x76, 0x64, 0x55, 0x52, 0x44, 0x3c, 0x33, 0x2a, 0x29, 0xc8, 0xa4, 0x6e, 0xa9, 0x83, 0x4f, 0x8c, 0x66, 0x36, 0x73, 0x4d, 0x22, 0x5b, 0x37, 0x14, 0x1a, 0x1a, 0x1a, 0x4e, 0x53, 0x5d, 0x10, 0x17, 0x18, 0x21, 0x2e, 0x33, 0x10, 0x17, 0x18, 2, 2, 2 };

// Address: 0x00228268
BYTE g_pickerCursorMask[100] = {
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
	36, 1, 1, 1, 1, 1, 1, 1, 1, 11,
	35, 1, 0, 0, 0, 0, 0, 0, 1, 12,
	34, 1, 0, 0, 0, 0, 0, 0, 1, 13,
	33, 1, 0, 0, 0, 0, 0, 0, 1, 14,
	32, 1, 0, 0, 0, 0, 0, 0, 1, 15,
	31, 1, 0, 0, 0, 0, 0, 0, 1, 16,
	30, 1, 0, 0, 0, 0, 0, 0, 1, 17,
	29, 1, 1, 1, 1, 1, 1, 1, 1, 18,
	28, 27, 26, 25, 24, 23, 22, 21, 20, 19
};

// Address: 0x002282D0
BYTE g_pickerFrameMask[400] = {
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};

// Address: 0x00228460
float g_pickerSizes_MAYBE[5] = { 4.0f, 8.0f, 12.0f, 16.0f, 24.0f };

// Address: 0x00228478
int g_pickerSteps_MAYBE[16] = { 0, 0, 0, 1, 1, 0, 1, 1, 2, 0, 2, 1, 3, 0, 3, 1 };
