/* JSRF Decompilation: JSRF/GraffitiMenuEditor.cpp
Object 0x001302B0-0x00132D5F: members of the graffiti menu CGraffitiMenu (the action eACTID_GRAFFITIMENU)
for the tag editor. They step the stamp picker (0x1302B0, 0x1302F0), make and free the textures and quad
buffers of the editor (0x1303F0-0x1307C0), steer the brush (0x1308B0, 0x1308D0), spray grains and paint
them into the picture (0x130BA0-0x1316F0), draw the cursor and the picture (0x131720, 0x131F60), draw the
quads of the board (0x1320E0, 0x132290), make and free the size quads (0x132550, 0x132580), count down
the grains of the slots (0x1325B0), draw the pen strokes (0x132600, 0x1328D0) and step the editor
(0x132BC0). Functions are in original address order; compiled alone, the object emits them in that order.

Edge evidence.
- Start: see GraffitiTagSave.cpp; the edge lies in (0x0012F600, 0x001308D0] and is taken at 0x001302B0.
- Same object: StepEditor (0x00132BC0) calls MoveBrush (0x001308D0) and StartGrain (0x00130BA0) without
  reloading ecx between them, so MoveBrush is compiled in this object.
- End: the menu pages from 0x00132D60 on are the next object (GraffitiMenuPages). Its tables of digits and tag
  sizes are its own data: their strings lie in the image behind this object's one constant of its own,
  15000.0f (0x1DE128, DrawSizeQuad), where only another object's data can lie, and their .data follows this
  object's at 0x0022C608. The edge lies in (0x00132BC0, 0x00133450] and is taken at 0x00132D60, where the
  pages of the menu start.
*/

#include "GraffitiMenuTypes.hpp"
#include "CTextureSlots.hpp"
#include "PadHost.hpp"

// Address: 0x001302B0
// Status: matching
// Unpacks the bits of the stamp (32 dwords of 32 bits) into one dword a pixel.
void CGraffitiMenu::UnpackStamp() {
	for (UINT y = 0; y < 32; y++) {
		UINT bits = g_stampBitmaps[this->stamp][y];
		for (UINT x = 0; x < 32; x++) {
			g_stampPixels[y * 32 + x] = bits >> 31;
			bits <<= 1;
		}
	}
}

// Address: 0x001302F0
// Status: matching
// Steps the stamp with the up and down buttons (held buttons repeat after 25 frames), plays the click and
// unpacks the new stamp. Marks four flags of the menu either way.
void CGraffitiMenu::StepStamp() {
	if (this->padState == 0) {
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
		if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || this->holdRight > 25) {
			((CCharacterGrid *)this)->PlayMenuSound(3);
			if (this->holdRight > 25) {
				this->holdRight = 20;
			}
			this->stamp++;
			if (this->stamp >= 64) {
				this->stamp = 0;
			}
		} else if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || this->holdLeft > 25) {
			((CCharacterGrid *)this)->PlayMenuSound(3);
			if (this->holdLeft > 25) {
				this->holdLeft = 20;
			}
			this->stamp--;
			if (this->stamp < 0) {
				this->stamp = 63;
			}
		} else {
			goto flags;
		}
		this->UnpackStamp();
	}
flags:
	this->modelShown[0x2EC8 - 0x2E9C] = 1;
	this->modelShown[0x2ECA - 0x2E9C] = 1;
	this->modelShown[0x2ECB - 0x2E9C] = 1;
	this->modelShown[0x2ECC - 0x2E9C] = 1;
}

// Address: 0x001303F0
// Status: matching
// The pixel loop is a plain loop with the byte index in a local; VC7 unrolls it by four itself, and only then
// are the stores addressed index first ([eax+edi+k]) as in the original. Unrolled by hand it is pointer first.
// Makes the four quad buffers and the three textures of the editor: the picture (two textures of the size of
// the tag, cleared) and a 32 by 32 one on which the bitmap of the tool is drawn, white where it is set.
void CGraffitiMenu::CreateEditor() {
	if (g_drawFactory->createChild(1, 0, &g_editorPictureQuads) < 0) {
		g_editorPictureQuads = NULL;
	}
	if (g_drawFactory->createChild(1, 0, &g_spareQuads_MAYBE) < 0) {
		g_spareQuads_MAYBE = NULL;
	}
	if (g_drawFactory->createChild(1, 0, &g_brushCursorQuads) < 0) {
		g_brushCursorQuads = NULL;
	}
	if (g_drawFactory->createChild(1, 0, &g_menuQuads) < 0) {
		g_menuQuads = NULL;
	}
	g_pMGameGLInterface->SetAddressMode(0, 0);
	this->keyA = g_textureSlots.CreateRenderTargetKey(g_pictureFrames[this->sizeIndex * 5 + this->variant].pitch);
	g_pMGameGLInterface->SetAddressMode(0, 1);
	g_pMGameGLInterface->CreateSurface(0, 0, g_textureSlots.getTexIndex(this->keyA), 2, (CSurface **)&this->surfaceA);
	this->surfaceA->Fill(0);
	g_pMGameGLInterface->SetAddressMode(0, 0);
	this->keyB = g_textureSlots.CreateDepthBufferKey_MAYBE(g_pictureFrames[this->sizeIndex * 5 + this->variant].pitch);
	g_pMGameGLInterface->SetAddressMode(0, 1);
	g_pMGameGLInterface->CreateSurface(0, 0, g_textureSlots.getTexIndex(this->keyB), 2, (CSurface **)&this->surfaceB);
	this->surfaceB->Fill(0);
	g_pMGameGLInterface->SetAddressMode(0, 0);
	this->keyC = g_textureSlots.CreateRenderTargetKey(0x20);
	g_pMGameGLInterface->SetAddressMode(0, 1);
	g_pMGameGLInterface->CreateSurface(0, 0, g_textureSlots.getTexIndex(this->keyC), 2, (CSurface **)&this->surfaceC);
	BYTE * pixels;
	this->surfaceC->Lock((void **)&pixels, 0, 0);
	this->pixels = pixels;
	for (UINT y = 0; y < 24; y++) {
		for (UINT x = 0; x < 24; x++) {
			UINT i = (y * 32 + x) * 4;
			if (g_brushOutlines[y + this->tool * 24][x] != 0) {
				this->pixels[i + 2] = 0;
				this->pixels[i + 1] = 0;
				this->pixels[i] = 0xFF;
				this->pixels[i + 3] = 0xFF;
			} else {
				this->pixels[i + 2] = 0;
				this->pixels[i + 1] = 0;
				this->pixels[i] = 0;
				this->pixels[i + 3] = 0;
			}
		}
	}
	this->surfaceC->Unlock();
}

// Address: 0x00130780
// Status: matching
// Clears the texture keys, the surfaces and the quad buffers of the editor.
void CGraffitiMenu::ClearEditor() {
	this->keyA = 0xFFFFFFFF;
	this->keyB = 0xFFFFFFFF;
	this->keyC = 0xFFFFFFFF;
	this->surfaceA = NULL;
	this->surfaceB = NULL;
	this->surfaceC = NULL;
	g_editorPictureQuads = NULL;
	g_spareQuads_MAYBE = NULL;
	g_brushCursorQuads = NULL;
	g_menuQuads = NULL;
}

// Address: 0x001307C0
// Status: matching
// Releases the four quad buffers, frees the three textures and deletes their surfaces.
void CGraffitiMenu::FreeEditor() {
	if (g_editorPictureQuads != NULL) {
		g_editorPictureQuads->Release();
		g_editorPictureQuads = NULL;
	}
	if (g_spareQuads_MAYBE != NULL) {
		g_spareQuads_MAYBE->Release();
		g_spareQuads_MAYBE = NULL;
	}
	if (g_brushCursorQuads != NULL) {
		g_brushCursorQuads->Release();
		g_brushCursorQuads = NULL;
	}
	if (g_menuQuads != NULL) {
		g_menuQuads->Release();
		g_menuQuads = NULL;
	}
	if (this->keyA != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->keyA);
	}
	if (this->surfaceA != NULL) {
		operator delete(this->surfaceA);
		this->surfaceA = NULL;
	}
	if (this->keyB != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->keyB);
	}
	if (this->surfaceB != NULL) {
		operator delete(this->surfaceB);
		this->surfaceB = NULL;
	}
	if (this->keyC != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(this->keyC);
	}
	if (this->surfaceC != NULL) {
		operator delete(this->surfaceC);
		this->surfaceC = NULL;
	}
}

// Address: 0x001308B0
// Status: matching
// Steps the tool back with the button 0x100, wrapping from the first to the last (five tools).
void CGraffitiMenu::PreviousTool() {
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x100) {
		this->tool--;
		if (this->tool < 0) {
			this->tool = 4;
		}
	}
}

// Address: 0x001308D0
// Status: matching
// Moves the brush with the left stick (twice the stick a frame), keeps it inside the picture less the
// size of the tool, and scrolls the picture when the brush gets within 50 of its edge.
void CGraffitiMenu::MoveBrush() {
	float limit;
	UINT variant = this->variant;
	if (g_activeControllerInput_MAYBE.lStickMagnitude < 0.2) {
		this->still++;
		return;
	}
	this->still = 0;
	float dx = g_activeControllerInput_MAYBE.lStickX + g_activeControllerInput_MAYBE.lStickX;
	int size = this->sizeIndex;
	int index = size * 5 + variant;
	float dy = g_activeControllerInput_MAYBE.lStickY + g_activeControllerInput_MAYBE.lStickY;
	if (this->brushX <= g_pictureFrames[index].width) {
		this->brushX = dx + this->brushX;
	}
	if (this->brushY <= g_pictureFrames[index].height) {
		this->brushY = dy + this->brushY;
	}
	float low = g_brushMinOffset[this->tool] * g_sizeScales[size];
	float reach = (g_brushReach[this->tool] + 2.0f) * g_sizeScales[size];
	float highX = g_pictureFrames[index].width - reach;
	if (highX < this->brushX) {
		this->brushX = highX;
	}
	if (low > this->brushX) {
		this->brushX = low;
	}
	float highY = g_pictureFrames[index].height - reach;
	if (highY < this->brushY) {
		this->brushY = highY;
	}
	if (this->brushY < low) {
		this->brushY = low;
	}
	if (dx > 0.0f) {
		limit = g_pictureFrames[index].width - g_pictureFrames[index].left;
		if (limit > this->scrollX && g_pictureFrames[index].left - 50.0f < this->brushX) {
			dx = dx + this->scrollX;
			this->scrollX = dx;
			if (dx > limit) {
				this->scrollX = limit;
			}
		}
	} else {
		if (0.0f < this->scrollX && this->brushX < this->scrollX + 50.0f) {
			dx = dx + this->scrollX;
			this->scrollX = dx;
			if (dx < 0.0f) {
				this->scrollX = 0;
			}
		}
	}
	if (dy > 0.0f) {
		limit = g_pictureFrames[index].height - g_pictureFrames[index].top;
		if (limit > this->scrollY && g_pictureFrames[index].top - 50.0f < this->brushY) {
			dy = dy + this->scrollY;
			this->scrollY = dy;
			if (dy > limit) {
				this->scrollY = limit;
				return;
			}
		}
	} else {
		if (0.0f < this->scrollY && this->brushY < this->scrollY + 50.0f) {
			dy = dy + this->scrollY;
			this->scrollY = dy;
			if (dy < 0.0f) {
				this->scrollY = 0;
			}
		}
	}
}

// Address: 0x00130BA0
// Status: matching
// The original reloads this->tool after the store of the speed and never uses it: the remains of a test on
// the tool whose two arms are the same, merged after register allocation (compare and jump gone, the load
// kept). The tested value is unknown (4 is a placeholder); the arms must hold the two stores in this order,
// with the store of +0x08 after the test (in the arms it gives other registers, the count alone merges
// early and leaves no load). The life added in each arm of the still test (not once after it) gives the
// original's this in esi and the extra life in ebx.
// Starts a grain of the spray at the brush once the pause since the last one is over: it takes the first free
// grain of the 16, scales the position to the size of the picture, scatters it by the tool's mask and gives it
// its colour, its strength as alpha and a life of 60 frames plus a random number. The pause until the next
// grain is the tool's, plus a random number when the stick is still.
void CGraffitiMenu::StartGrain() {
	if (this->sprayDelay < 0x78) {
		return;
	}
	int n;
	for (n = 0; n < 16; n++) {
		if (this->grains[n].active == 0) {
			goto found;
		}
	}
	return;
found:
	this->grains[n].active = 1;
	this->grains[n].x = this->brushX;
	this->grains[n].y = this->brushY;
	if (this->sizeIndex == 1) {
		this->grains[n].x = this->grains[n].x * 0.5f;
		this->grains[n].y = this->grains[n].y * 0.5f;
	} else if (this->sizeIndex == 2) {
		this->grains[n].x = this->grains[n].x * 0.25f;
		this->grains[n].y = this->grains[n].y * 0.25f;
	}
	this->grains[n].x = this->grains[n].x + 12.0f;
	this->grains[n].y = this->grains[n].y + 12.0f;
	UINT r = Random();
	r = g_grainScatterMasks[this->tool] & (this->counter + r);
	float scatter;
	if ((r & 1) != 0) {
		scatter = g_grainScatterOdd[r];
	} else {
		scatter = g_grainScatterEven[r];
	}
	this->grains[n].x = scatter + this->grains[n].x;
	this->grains[n].y = (float)(r & 3) + this->grains[n].y;
	this->grains[n].life = 0x3C;
	UINT extra = Random();
	if (this->still == 0) {
		extra &= 0x7F;
		this->grains[n].life = this->grains[n].life + (WORD)extra;
	} else {
		extra &= 0x1FF;
		r = Random();
		if (extra >= 0x100) {
			extra -= r & 0xFF;
		}
		this->grains[n].life = this->grains[n].life + (WORD)extra;
	}
	this->grains[n].speed = g_grainSpeeds[this->tool];
	if (this->tool == 4) {
		this->grains[n].wait = 1;
		this->grains[n].count = 1;
	} else {
		this->grains[n].wait = 1;
		this->grains[n].count = 1;
	}
	this->grains[n].fall = 0;
	this->grains[n].red = (BYTE)this->colourR;
	this->grains[n].green = (BYTE)this->colourG;
	this->grains[n].blue = (BYTE)this->colourB;
	UINT alpha = (UINT)((this->strength + 1) * 0xFF) / 0xFF;
	if (alpha > 0xFE) {
		alpha = 0xFE;
	}
	this->grains[n].alpha = (BYTE)alpha;
	this->sprayDelay = g_grainDelays[this->tool];
	r = Random();
	this->sprayDelay = this->sprayDelay + (r & 7);
	if (this->still == 0) {
		this->sprayDelay = g_grainDelays[this->tool] + this->sprayDelay;
	}
}

// Address: 0x00130DD0
// Status: matching
// The second and third pixel are a two-pass loop that VC7 unrolls completely: only then is the red byte stored
// through [pixels + n * 4 + 6] before n * 4 + 4 is made (lea); written out by hand, every spelling made n * 4
// first or folded it all into the addressing modes. The lock is written into the parameter's slot (the
// compiler shares the stack slot of the dead parameter with the local).
// Paints a grain into the picture: it moves down by its speed, and where it lands inside the texture the
// colour and alpha of the grain are written to one pixel, two for a grain of count 2 and three for count 3.
void CGraffitiMenu::PaintGrain(int index) {
	int x = (int)this->grains[index].x;
	int y = (int)this->grains[index].y + (int)this->grains[index].fall;
	this->grains[index].fall = this->grains[index].speed + this->grains[index].fall;
	BYTE * pixels;
	this->surfaceA->Lock((void **)&pixels, 0, 0);
	this->pixels = pixels;
	if ((float)(UINT)(x + 2) >= g_pictureFrames[this->sizeIndex * 5 + this->variant].u1) {
		return;
	}
	if ((float)(UINT)y >= g_pictureFrames[this->sizeIndex * 5 + this->variant].v1) {
		return;
	}
	int i = (g_pictureFrames[this->sizeIndex * 5 + this->variant].pitch * y + x) * 4;
	this->pixels[i + 2] = this->grains[index].red;
	this->pixels[i + 1] = this->grains[index].green;
	this->pixels[i] = this->grains[index].blue;
	this->pixels[i + 3] = this->grains[index].alpha;
	for (int k = 1; k < 3; k++) {
		if (this->grains[index].count >= k + 1) {
			int j = (g_pictureFrames[this->sizeIndex * 5 + this->variant].pitch * y + x + k) * 4;
			this->pixels[j + 2] = this->grains[index].red;
			this->pixels[j + 1] = this->grains[index].green;
			this->pixels[j] = this->grains[index].blue;
			this->pixels[j + 3] = this->grains[index].alpha;
		}
	}
	this->surfaceA->Unlock();
}

// Address: 0x00130FD0
// Status: matching
// The size of the stamp: the original branches (then: ebx = 0x20 and the slot; else: the slot = 0x18; then
// ebx from the slot), which a plain if/else or ternary turns into setcc/lea, a switch into dec/je and a
// default-then-if into a hoisted store. The shape is an else-if on another member whose two arms are the
// same: VC7 merges them after the if-conversion pass and drops the second compare (a compare in memory,
// so nothing is left of it). The member and value tested there are unknown (the tool and 0 are
// placeholders); testing +0x1CC again keeps its load in a register. The loop body matches (the stamp test
// as two nested ifs, the first bounds test in a BOOL).
// Paints the brush into the picture: for each pixel of the stamp (32 by 32) or of the bitmap of the tool (24 by
// 24) that lies inside the texture at the brush position, writes the colour and the alpha (or clear for the
// eraser, mode 2) into the pixels of the surface.
void CGraffitiMenu::PaintBrush() {
	if (this->strength >= 0xFA) {
		this->pressure = this->strength;
	}
	UINT size;
	if (this->screen == 1) {
		size = 0x20;
	} else if (this->tool == 0) {
		size = 0x18;
	} else {
		size = 0x18;
	}
	if (this->pressure > 0xFE) {
		this->pressure = 0xFE;
	}
	UINT alpha = this->pressure;
	Random();
	Random();
	for (UINT col = 0; col < size; col++) {
		for (UINT row = 0; row < size; row++) {
			BOOL outside = (float)col + this->lineX >= g_pictureFrames[this->sizeIndex * 5 + this->variant].u1;
			if (outside) {
				continue;
			}
			if ((float)row + this->lineY >= g_pictureFrames[this->sizeIndex * 5 + this->variant].v1) {
				continue;
			}
			if (this->screen == 1) {
				if (g_stampPixels[row * 32 + col] == 0) {
					continue;
				}
			} else {
				if (g_brushShapes[row + this->tool * 24][col] == 0) {
					continue;
				}
			}
			UINT i = ((int)this->lineX + (col + ((int)this->lineY + row) * g_pictureFrames[this->sizeIndex * 5 + this->variant].pitch)) * 4;
			if (this->screen == 2) {
				this->pixels[i + 2] = 0;
				this->pixels[i + 1] = 0;
				this->pixels[i] = 0;
				this->pixels[i + 3] = 0;
			} else {
				this->pixels[i + 2] = (BYTE)this->colourR;
				this->pixels[i + 1] = (BYTE)this->colourG;
				this->pixels[i] = (BYTE)this->colourB;
				this->pixels[i + 3] = (BYTE)((alpha + 1) * 0xFF / 0xFF);
			}
		}
	}
}

// Address: 0x001316F0
// Status: matching
// Clears the two picture surfaces, then does what ResetLayer does (a tail call).
void CGraffitiMenu::ClearPictures() {
	this->surfaceA->Fill(0);
	this->surfaceB->Fill(0);
	this->ResetLayer();
}

// Address: 0x00131720
// Status: matching
// Draws the cursor of the editor: the colours of its outline blink every 16 frames; the bitmap of the tool (or,
// with the stamp picker, the stamp) is painted into the 32 by 32 texture with the blinking colour, and a quad of
// that texture is placed at the brush.
// The quad's edges are locals declared at their first store: left and top are doubles, so that each store narrows
// its copy and the two vertices that share a coordinate share the narrowed value; right and bottom are floats.
void CGraffitiMenu::DrawBrushCursor() {
	UINT t = (this->blink + 1) & 0x1F;
	this->blink = t;
	if (t == 0x10) {
		if (this->blinkB == 0) {
			this->blinkR = 0;
			this->blinkG = 0;
			this->blinkB = 0xFF;
		} else {
			this->blinkR = 0xFF;
			this->blinkG = 0xFF;
			this->blinkB = 0;
		}
	}
	BYTE * pixels;
	this->surfaceC->Lock((void **)&pixels, 0, 0);
	this->pixels = pixels;
	if (this->cursorMode == 3) {
		for (UINT y = 0; y < 32; y++) {
			for (UINT x = 0; x < 32; x++) {
				UINT i = (y * 32 + x) * 4;
				if (g_stampCursorShape[y][x] != 0) {
					this->pixels[i + 2] = this->blinkR;
					this->pixels[i + 1] = this->blinkG;
					this->pixels[i] = this->blinkB;
					this->pixels[i + 3] = 0xFF;
				} else {
					this->pixels[i + 2] = 0;
					this->pixels[i + 1] = 0;
					this->pixels[i] = 0;
					this->pixels[i + 3] = 0;
				}
			}
		}
	} else {
		for (UINT y = 0; y < 25; y++) {
			for (UINT x = 0; x < 25; x++) {
				if (x == 24 || y == 24 || g_brushOutlines[y + this->tool * 24][x] == 0) {
					this->pixels[(y * 32 + x) * 4 + 2] = 0;
					this->pixels[(y * 32 + x) * 4 + 1] = 0;
					this->pixels[(y * 32 + x) * 4] = 0;
					this->pixels[(y * 32 + x) * 4 + 3] = 0;
				} else {
					this->pixels[(y * 32 + x) * 4 + 2] = this->blinkR;
					this->pixels[(y * 32 + x) * 4 + 1] = this->blinkG;
					this->pixels[(y * 32 + x) * 4] = this->blinkB;
					this->pixels[(y * 32 + x) * 4 + 3] = 0xFF;
				}
			}
		}
	}
	this->surfaceC->Unlock();
	if (g_brushCursorQuads->BeginBatch() >= 0) {
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->keyC)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->keyC);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->keyC));
		}
		int size = this->sizeIndex;
		float low = g_cursorMinOffset[this->tool] * g_cursorSizeScales[size];
		float reach = g_cursorReach[this->tool] * g_cursorSizeScales[size];
		if (this->cursorMode == 3) {
			low = g_stampCursorMinOffset * g_cursorSizeScales[size];
			reach = g_stampCursorReach * g_cursorSizeScales[size];
		}
		int variant = this->variant;
		int index = size + variant + size * 4;
		if (g_pictureFrames[index].width - reach < this->brushX) {
			this->brushX = g_pictureFrames[index].width - reach;
		}
		if (low > this->brushX) {
			this->brushX = low;
		}
		if (g_pictureFrames[index].height - reach < this->brushY) {
			this->brushY = g_pictureFrames[index].height - reach;
		}
		if (this->brushY < low) {
			this->brushY = low;
		}
		float x = this->brushX;
		float y;
		if (size == 0) {
			y = this->brushY;
		} else if (size == 1) {
			x = x * 0.5f;
			y = this->brushY * 0.5f;
		} else {
			x = x * 0.25f;
			y = this->brushY * 0.25f;
		}
		float side = 24.0f;
		if (this->cursorMode == 3) {
			side = 32.0f;
		}
		this->cursorX = -(g_pictureFrames[variant].width * 0.5f);
		this->cursorY = g_pictureFrames[variant].height * 0.5f;
		float cx = this->cursorX + (x + 20.0f);
		this->cursorX = cx;
		float cy = this->cursorY - (y + 12.0f);
		this->cursorY = cy;
		this->cursorX = cx * g_pictureScales[variant].x;
		this->cursorY = cy * g_pictureScales[variant].y;
		double left = x;
		this->quadB[0].x = left;
		double top = y;
		this->quadB[0].y = top;
		this->quadB[0].colour = 0xFFFFFFFF;
		this->quadB[0].specular_MAYBE = 0;
		this->quadB[0].u = 0;
		this->quadB[0].v = 0;
		float right = side + x;
		this->quadB[1].x = right;
		this->quadB[1].y = top;
		this->quadB[1].colour = 0xFFFFFFFF;
		this->quadB[1].specular_MAYBE = 0;
		this->quadB[1].u = side;
		this->quadB[1].v = 0;
		this->quadB[2].x = left;
		float bottom = side + y;
		this->quadB[2].y = bottom;
		this->quadB[2].colour = 0xFFFFFFFF;
		this->quadB[2].specular_MAYBE = 0;
		this->quadB[2].u = 0;
		this->quadB[2].v = side;
		this->quadB[3].x = right;
		this->quadB[3].y = bottom;
		this->quadB[3].colour = 0xFFFFFFFF;
		this->quadB[3].specular_MAYBE = 0;
		this->quadB[3].u = side;
		this->quadB[3].v = side;
		g_brushCursorQuads->SetScale(5.0f, -0.1f);
		g_brushCursorQuads->WriteQuad(this->quadB, 0);
		g_brushCursorQuads->EndBatch();
	}
	g_brushCursorQuads->DrawQuads(1);
}

// Address: 0x00131F60
// Status: matching
// Draws the picture of the editor: its quad takes the whole texture of the variant. The draw is skipped while
// the quad buffer is not ready, but the two settings after it are always made.
void CGraffitiMenu::DrawEditorPicture() {
	if (g_editorPictureQuads->BeginBatch() >= 0) {
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->keyA)) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->keyA);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->keyA));
		}
		this->quadA[0].x = 0;
		this->quadA[0].y = 0;
		this->quadA[0].specular_MAYBE = 0;
		this->quadA[0].colour = 0xFFFFFFFF;
		this->quadA[0].u = g_pictureFrames[this->variant].u0;
		this->quadA[0].v = g_pictureFrames[this->variant].v0;
		this->quadA[1].x = g_pictureFrames[this->variant].width;
		this->quadA[1].y = 0;
		this->quadA[1].colour = 0xFFFFFFFF;
		this->quadA[1].specular_MAYBE = 0;
		this->quadA[1].u = g_pictureFrames[this->variant].u1;
		this->quadA[1].v = g_pictureFrames[this->variant].v0;
		this->quadA[2].x = 0;
		this->quadA[2].y = g_pictureFrames[this->variant].height;
		this->quadA[2].colour = 0xFFFFFFFF;
		this->quadA[2].specular_MAYBE = 0;
		this->quadA[2].u = g_pictureFrames[this->variant].u0;
		this->quadA[2].v = g_pictureFrames[this->variant].v1;
		this->quadA[3].x = g_pictureFrames[this->variant].width;
		this->quadA[3].y = g_pictureFrames[this->variant].height;
		this->quadA[3].colour = 0xFFFFFFFF;
		this->quadA[3].specular_MAYBE = 0;
		this->quadA[3].u = g_pictureFrames[this->variant].u1;
		this->quadA[3].v = g_pictureFrames[this->variant].v1;
		g_editorPictureQuads->WriteQuad(this->quadA, 0);
		g_editorPictureQuads->EndBatch();
	}
	g_editorPictureQuads->SetScale(14900.0f, -0.1f);
	g_editorPictureQuads->DrawQuads(1);
}

// Address: 0x001320E0
// Status: matching
// Draws the quad of the menu with the texture textures4[0], white, over the whole picture of its variant.
void CGraffitiMenu::DrawMenuQuad() {
	if (g_menuQuads->BeginBatch() >= 0) {
		if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->textures4[0])) {
			g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->textures4[0]);
			g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->textures4[0]));
		}
		this->quad[0].x = 0;
		this->quad[0].y = 0;
		this->quad[0].colour = 0xFFFFFFFF;
		this->quad[0].specular_MAYBE = 0;
		this->quad[0].u = g_menuQuadUVs[this->variant].u0;
		this->quad[0].v = g_menuQuadUVs[this->variant].v0;
		this->quad[1].x = g_pictureSizes[this->variant].width;
		this->quad[1].y = 0;
		this->quad[1].colour = 0xFFFFFFFF;
		this->quad[1].specular_MAYBE = 0;
		this->quad[1].u = g_menuQuadUVs[this->variant].u1;
		this->quad[1].v = g_menuQuadUVs[this->variant].v0;
		this->quad[2].x = 0;
		this->quad[2].y = g_pictureSizes[this->variant].height;
		this->quad[2].colour = 0xFFFFFFFF;
		this->quad[2].specular_MAYBE = 0;
		this->quad[2].u = g_menuQuadUVs[this->variant].u0;
		this->quad[2].v = g_menuQuadUVs[this->variant].v1;
		this->quad[3].x = g_pictureSizes[this->variant].width;
		this->quad[3].y = g_pictureSizes[this->variant].height;
		this->quad[3].colour = 0xFFFFFFFF;
		this->quad[3].specular_MAYBE = 0;
		this->quad[3].u = g_menuQuadUVs[this->variant].u1;
		this->quad[3].v = g_menuQuadUVs[this->variant].v1;
		g_menuQuads->WriteQuad(this->quad, 0);
		g_menuQuads->EndBatch();
	}
	g_menuQuads->SetScale(15000.0f, -0.1f);
	g_menuQuads->DrawQuads(1);
}

// Address: 0x00132290
// Status: matching
// Draws the quad of size index `index`: the texture is textures4[1] for the first size, textures4[2] for
// the second and textures4[0] for the others. The vertices are written vertex by vertex in natural order.
// 
void CGraffitiMenu::DrawSizeQuad(int index) {
	if (g_sizeQuads[index]->BeginBatch() >= 0) {
		float x = g_picturePositions[index].x;
		float y = g_picturePositions[index].y;
		if (index == 0) {
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->textures4[1])) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->textures4[1]);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->textures4[1]));
			}
		} else if (index == 1) {
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->textures4[2])) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->textures4[2]);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->textures4[2]));
			}
		} else {
			if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(this->textures4[0])) {
				g_texIndexPerStage[0] = g_textureSlots.getTexIndex(this->textures4[0]);
				g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(this->textures4[0]));
			}
		}
		g_sizeQuadVertices[index][0].x = x;
		g_sizeQuadVertices[index][0].y = y;
		g_sizeQuadVertices[index][0].colour = 0xFFFFFFFF;
		g_sizeQuadVertices[index][0].specular_MAYBE = 0;
		g_sizeQuadVertices[index][0].u = g_sizeQuadUVs[index].c[0];
		g_sizeQuadVertices[index][0].v = g_sizeQuadUVs[index].c[1];
		g_sizeQuadVertices[index][1].x = x + g_pictureSizes[index].width;
		g_sizeQuadVertices[index][1].y = y;
		g_sizeQuadVertices[index][1].colour = 0xFFFFFFFF;
		g_sizeQuadVertices[index][1].specular_MAYBE = 0;
		g_sizeQuadVertices[index][1].u = g_sizeQuadUVs[index].c[4];
		g_sizeQuadVertices[index][1].v = g_sizeQuadUVs[index].c[5];
		g_sizeQuadVertices[index][2].x = x;
		g_sizeQuadVertices[index][2].y = y + g_pictureSizes[index].height;
		g_sizeQuadVertices[index][2].colour = 0xFFFFFFFF;
		g_sizeQuadVertices[index][2].specular_MAYBE = 0;
		g_sizeQuadVertices[index][2].u = g_sizeQuadUVs[index].c[2];
		g_sizeQuadVertices[index][2].v = g_sizeQuadUVs[index].c[3];
		g_sizeQuadVertices[index][3].x = x + g_pictureSizes[index].width;
		g_sizeQuadVertices[index][3].y = y + g_pictureSizes[index].height;
		g_sizeQuadVertices[index][3].colour = 0xFFFFFFFF;
		g_sizeQuadVertices[index][3].specular_MAYBE = 0;
		g_sizeQuadVertices[index][3].u = g_sizeQuadUVs[index].c[6];
		g_sizeQuadVertices[index][3].v = g_sizeQuadUVs[index].c[7];
		g_sizeQuads[index]->WriteQuad(g_sizeQuadVertices[index], 0);
		g_sizeQuads[index]->EndBatch();
	}
	g_sizeQuads[index]->SetScale(this->rangeSize_MAYBE + 15000.0f, -0.1f);
	g_sizeQuads[index]->DrawQuads(1);
}

// Address: 0x00132550
// Status: matching
// Makes the five quad buffers g_sizeQuads.
void CGraffitiMenu::CreateSizeQuads() {
	CQuadBatch ** out = g_sizeQuads;
	do {
		g_drawFactory->createChild(1, 0, (CQuadBatch * *)out);
		out++;
	} while ((int)out < (int)(g_sizeQuads + 5));
}

// Address: 0x00132580
// Status: matching
// Releases them.
void CGraffitiMenu::ReleaseSizeQuads() {
	CQuadBatch ** p = g_sizeQuads;
	do {
		if (*p != NULL) {
			(*p)->Release();
			*p = NULL;
		}
		p++;
	} while ((int)p < (int)(g_sizeQuads + 5));
}

// Address: 0x001325B0
// Status: matching
// Counts down the delays of the 16 slots: a used slot waits `wait` frames, then `life` times calls
// PaintGrain (one a frame) and is free when that is 0.
void CGraffitiMenu::TickSlots() {
	for (int i = 0; i < 16; i++) {
		if (this->grains[i].active != 0) {
			if (this->grains[i].wait == 0) {
				if (this->grains[i].life == 0) {
					this->grains[i].active = 0;
				} else {
					this->grains[i].life--;
					this->PaintGrain(i);
				}
			} else {
				this->grains[i].wait--;
			}
		}
	}
}

// Address: 0x00132600
// Status: matching
// The stack slots follow from the variables: the start y is its own variable (cy), not dy reused, and the step
// counter i is declared in each of the three branches; then VC7 shares cy's slot with dy, the slot of dy
// (dead in the first branch) with that branch's int-to-float temporary, and tx's slot with stepY.
// Draws a line from (lastBrushX, lastBrushY) to (brushX, brushY), in the picture shrunk by the factor of
// sizeIndex, one pixel at a time with PaintBrush (a DDA that steps along the longer axis), then makes
// the end of the line the start of the next one.
void CGraffitiMenu::PaintLine() {
	float dx, err, dy, stepX, stepY, tx, ty, cx, cy;
	BYTE * locked;
	this->surfaceA->Lock((void **)&locked, 0, 0);
	this->pixels = locked;
	tx = this->brushX;
	err = 0.0f;
	if (this->sizeIndex == 0) {
		ty = this->brushY;
		cx = this->lastBrushX;
		cy = this->lastBrushY;
	} else if (this->sizeIndex == 1) {
		tx = tx * 0.5f;
		ty = this->brushY * 0.5f;
		cx = this->lastBrushX * 0.5f;
		cy = this->lastBrushY * 0.5f;
	} else {
		tx = tx * 0.25f;
		ty = this->brushY * 0.25f;
		cx = this->lastBrushX * 0.25f;
		cy = this->lastBrushY * 0.25f;
	}
	this->lineX = cx;
	this->lineY = cy;
	dx = tx - cx;
	if (dx < 0.0f) {
		stepX = -1.0f;
		dx = -dx;
	} else {
		stepX = 1.0f;
	}
	dy = ty - cy;
	if (dy < 0.0f) {
		stepY = -1.0f;
		dy = -dy;
	} else {
		stepY = 1.0f;
	}
	if (dx == dy) {
		int i = 0;
		if (0.0f < dx) {
			do {
				this->PaintBrush();
				i++;
				this->lineX = stepX + this->lineX;
				this->lineY = stepY + this->lineY;
			} while ((float)i < dx);
		}
		if (dx == 0.0f) {
			this->pressure = this->strength;
			this->sprayDelay++;
			this->PaintBrush();
		}
	} else if (dx > dy) {
		int i = 0;
		if (0.0f < dx) {
			do {
				this->PaintBrush();
				err = dy + err;
				if (err >= dx) {
					err = err - dx;
					this->lineY = stepY + this->lineY;
				}
				i++;
				this->lineX = stepX + this->lineX;
			} while ((float)i < dx);
		}
	} else {
		int i = 0;
		if (0.0f < dy) {
			do {
				this->PaintBrush();
				err = dx + err;
				if (err >= dy) {
					err = err - dy;
					this->lineX = stepX + this->lineX;
				}
				i++;
				this->lineY = stepY + this->lineY;
			} while ((float)i < dy);
		}
	}
	this->framesSinceDraw = 0;
	this->lastBrushX = this->brushX;
	this->lastBrushY = this->brushY;
	this->surfaceA->Unlock();
}

// Address: 0x001328D0
// Status: matching
// Same as PaintLine with the steps k = 24 on screen 1 and 1 otherwise: the line is walked in units of k.
// The same variables give the original slots (cy apart from dy, i declared in each branch).
// Draws a line from (lastBrushX, lastBrushY) to (brushX, brushY), in the picture shrunk by the factor of
// sizeIndex, one pixel at a time with PaintBrush (a DDA that steps along the longer axis), then makes
// the end of the line the start of the next one.
void CGraffitiMenu::PaintSpacedLine() {
	float k, dx, err, dy, stepX, stepY, tx, ty, cx, cy;
	BYTE * locked;
	this->surfaceA->Lock((void **)&locked, 0, 0);
	this->pixels = locked;
	if (this->screen == 1) {
		k = 24.0f;
	} else {
		k = 1.0f;
	}
	tx = this->brushX;
	err = 0.0f;
	if (this->sizeIndex == 0) {
		ty = this->brushY;
		cx = this->lastBrushX;
		cy = this->lastBrushY;
	} else if (this->sizeIndex == 1) {
		tx = tx * 0.5f;
		ty = this->brushY * 0.5f;
		cx = this->lastBrushX * 0.5f;
		cy = this->lastBrushY * 0.5f;
	} else {
		tx = tx * 0.25f;
		ty = this->brushY * 0.25f;
		cx = this->lastBrushX * 0.25f;
		cy = this->lastBrushY * 0.25f;
	}
	this->lineX = cx;
	this->lineY = cy;
	dx = (tx - cx) * (1.0f / k);
	if (dx < 0.0f) {
		stepX = -k;
		dx = -dx;
	} else {
		stepX = k;
	}
	dy = (ty - cy) * (1.0f / k);
	if (dy < 0.0f) {
		stepY = -k;
		dy = -dy;
	} else {
		stepY = k;
	}
	if (dx == dy) {
		int i = 0;
		if (0.0f < dx) {
			do {
				this->PaintBrush();
				i++;
				this->lineX = stepX + this->lineX;
				this->lineY = stepY + this->lineY;
			} while ((float)i < dx);
		}
		if (dx == 0.0f) {
			this->pressure = this->strength;
			this->sprayDelay++;
			this->PaintBrush();
		}
	} else if (dx > dy) {
		int i = 0;
		if (0.0f < dx) {
			do {
				this->PaintBrush();
				err = dy + err;
				if (err >= dx) {
					err = err - dx;
					this->lineY = stepY + this->lineY;
				}
				i++;
				this->lineX = stepX + this->lineX;
			} while ((float)i < dx);
		}
	} else {
		int i = 0;
		if (0.0f < dy) {
			do {
				this->PaintBrush();
				err = dx + err;
				if (err >= dy) {
					err = err - dy;
					this->lineX = stepX + this->lineX;
				}
				i++;
				this->lineY = stepY + this->lineY;
			} while ((float)i < dy);
		}
	}
	this->framesSinceDraw = 0;
	this->lastBrushX = this->brushX;
	this->lastBrushY = this->brushY;
	this->surfaceA->Unlock();
}

// Address: 0x00132BC0
// Status: matching
// The call of StartGrain without reloading ecx after MoveBrush is the evidence that 0x001308D0 is in this
// object. The released test is kept in a bool: written straight into the if, VC7 lays the "pressed" block out
// first. Both brush coordinates are computed before the copies, which then reload them as integers.
// Steps the pen of the editor: state 0 and 1 set the pen to the middle of the picture; state 2 moves it
// and, while the right trigger is held, draws a line to it (the pressure is the trigger, 0 to 255).
void CGraffitiMenu::StepEditor() {
	this->framesSinceDraw++;
	switch (this->mode) {
	case 2: {
		int screen = this->screen;
		if (screen == 1 || screen == 2 || screen == 0) {
			this->MoveBrush();
			if (this->screen == 0) {
				this->StartGrain();
				this->TickSlots();
			}
			float trigger = g_activeControllerInput_MAYBE.rTrigger;
			bool released = trigger < 0.3f || trigger == 0.0f;
			if (released) {
				this->lastBrushX = this->brushX;
				this->lastBrushY = this->brushY;
				this->pressure = 0;
				this->strength = 0;
				if (this->sprayDelay > 1) {
					this->sprayDelay -= 2;
				}
			} else {
				this->hasPainted_MAYBE = 1;
				UINT pressure = (UINT)(trigger * 255.0f);
				this->pressure = pressure;
				if (this->strength < pressure) {
					this->strength = pressure;
				}
				if (this->screen == 1) {
					if (this->framesSinceDraw > 4) {
						this->PaintSpacedLine();
						return;
					}
				} else if (this->framesSinceDraw > 0) {
					this->PaintLine();
					return;
				}
			}
		}
		return;
	}
	case 0:
		this->CreateEditor();
	case 1:
		break;
	default:
		return;
	}
	this->mode = 2;
	this->sizeIndex = 0;
	this->brushX = g_pictureSizes[this->variant].width * 0.5f;
	this->brushY = g_pictureSizes[this->variant].height * 0.5f;
	this->lastBrushX = this->brushX;
	this->scrollY = 0;
	this->scrollX = 0;
	this->lastBrushY = this->brushY;
	this->framesSinceDraw = 0;
	this->CreateColourPicker();
	this->UnpackStamp();
}

// The five brushes filled, then outlined, 24 by 24 each (PaintBrush, and the colour picker's texture). The
// filled ones open this object's .data: in the image they lie behind the statics of DrawTagList's object.
// Address: 0x002286A8
BYTE g_brushShapes[120][24] = { { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0 }, { 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0 }, { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 }, { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 }, { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 }, { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }, { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }, { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }, { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }, { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }, { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }, { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 }, { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 }, { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 }, { 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0 }, { 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0 }, { 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };

// Address: 0x002291E8
BYTE g_brushOutlines[120][24] = { { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 }, { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 }, { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 }, { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 }, { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 }, { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 }, { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 }, { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 } };

// Address: 0x00229D28
BYTE g_stampCursorShape[32][32] = { { 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1 } };

// Address: 0x0022A128
UINT g_stampBitmaps[64][32] = {
	{ 0, 0, 0, 0, 0x00070000, 0x00020000, 0x00070000, 0x06020300, 0x068a8b00, 0x01272c00, 0x07a22e00, 0x004fb000, 0x01f27c00, 0x00304000, 0x00c00a00, 0x42421490, 0x6fe73fb0, 0x0b4716a0, 0x12c40a40, 0x00707000, 0x00326000, 0x00e73800, 0x00ca9800, 0x03022c00, 0x0f0fa380, 0x06020b00, 0x0a070000, 0x00088000, 0x00020000, 0x00020000, 0, 0 },
	{ 0, 0, 0, 0, 0x000ff000, 0x0007e000, 0x00818100, 0x00818100, 0x00c18300, 0x07c187e0, 0x01e18780, 0x00718e00, 0x00199800, 0x18099018, 0x1805a018, 0x1c03c038, 0x1ffffff8, 0x1ffffff8, 0x1807c018, 0x1809b018, 0x00199800, 0x00718c00, 0x00e18700, 0x07c187c0, 0x00c18300, 0x00818300, 0x00818100, 0x0003c000, 0x000ff000, 0x00018000, 0, 0 },
	{ 0, 0x0001c000, 0x00063000, 0x00000800, 0x0000c000, 0x03b1c2c0, 0x0609c820, 0x0409c810, 0x08e5c390, 0x08e4d380, 0x04f28790, 0x043aae20, 0x198fe8c4, 0x20663302, 0x220c1830, 0x07e48bf1, 0x07f88ff1, 0x230c1871, 0x20361602, 0x108ff884, 0x021aac30, 0x04728710, 0x04f09390, 0x04e4d380, 0x0404c810, 0x0209c830, 0x0319c660, 0x00c8c980, 0x00040800, 0x00061000, 0x0001e000, 0 },
	{ 0, 0, 0x00030000, 0x00030000, 0x00030000, 0x00333000, 0x011b6200, 0x0107c200, 0x01030200, 0x39830670, 0x0f8306e0, 0x07830780, 0x01c30f00, 0x07f33dc0, 0x1c3ff060, 0x000fc000, 0x00078000, 0x100fe000, 0x1c3b70e0, 0x03e31f80, 0x03c30700, 0x07830780, 0x1c8304e0, 0x19830630, 0x01038200, 0x010fc200, 0x001b6000, 0x00331000, 0x00030000, 0x00030000, 0x00030000, 0 },
	{ 0, 0, 0, 0, 0x00038000, 0x00010000, 0x00038000, 0x03010180, 0x03454580, 0x00939600, 0x03d11700, 0x0027d800, 0x00f93e00, 0x00182000, 0x00600500, 0x21210a48, 0x37f39fd8, 0x05a38b50, 0x09620520, 0x00383800, 0x00193000, 0x00739c00, 0x00654c00, 0x01811600, 0x0787d1c0, 0x03010580, 0x05038000, 0x00044000, 0x00010000, 0x00010000, 0, 0 },
	{ 0, 0, 0x3000000e, 0x3800800e, 0x3c01801c, 0x1e018038, 0x0705b070, 0x0385b0e0, 0x0186a1c0, 0x00c6e380, 0x0063c700, 0x0033cc00, 0x001bd800, 0x038ff1e0, 0x01f677c0, 0x0c7c3e38, 0x1ffc3ffc, 0x007c3e00, 0x03e7e7e0, 0x038fd0e0, 0x001bcc00, 0x0033ce00, 0x0063e700, 0x01c76380, 0x0385e1c0, 0x0705b0e0, 0x0e05b070, 0x1e018038, 0x3c01801c, 0x7800000e, 0x30000006, 0 },
	{ 0, 0x3000000c, 0x7800001e, 0x7800001e, 0x3003c00c, 0x0307e0c0, 0x0707e0e0, 0x0307e0c0, 0x0047c200, 0x0063c600, 0x00738e00, 0x003b9800, 0x0019b000, 0x078521e0, 0x0fe047f0, 0x0ff81ff0, 0x0ff81ff0, 0x0fe047f0, 0x078521e0, 0x0019b000, 0x00339800, 0x00738c00, 0x0063c600, 0x0007c000, 0x0607e0c0, 0x0707e0e0, 0x0607c0c0, 0x2003800c, 0x7000001e, 0x7000001e, 0x7000000c, 0 },
	{ 0, 0x00020000, 0x00030000, 0x00030000, 0x00008000, 0x00004000, 0x00001010, 0x00022070, 0x00424120, 0x01e20220, 0x1e228420, 0x18210820, 0x04111000, 0x031019c0, 0x00e82000, 0x000e0000, 0, 0x02001f00, 0x01ce08c0, 0x00044410, 0x0208c208, 0x0210a21c, 0x022022c0, 0x02412100, 0x07022000, 0x04060000, 0x00010000, 0x00008000, 0x00006000, 0x00002000, 0x00002000, 0 },
	{ 0, 0, 0, 0x000fe000, 0x007ffc00, 0x00fffe00, 0x03ffff80, 0x07ffffc0, 0x07ffffc0, 0x0fff1fe0, 0x1f3c07f0, 0x1e1c07f0, 0x161803f0, 0x3f3803f8, 0x3bf803f8, 0x2ffc07f8, 0x1bfc07f8, 0x37ff1fe8, 0x2dfffff8, 0x17ffffd0, 0x0abffea0, 0x17f5f7d0, 0x0abffea0, 0x05d55540, 0x02bffa80, 0x05555540, 0x02aaaa80, 0x00555400, 0x002aa800, 0x00054000, 0, 0 },
	{ 0, 0, 0, 0x7000001c, 0x7000001c, 0x7000001c, 0x0e0000e0, 0x0e0000e0, 0x0e0000e0, 0x01c00700, 0x01c00700, 0x01c00700, 0x1fffffe0, 0x1fffffe0, 0x1fffffe0, 0x1f8fc7e0, 0x1f8fc7e0, 0x1f8fc7e0, 0x007ff800, 0x007ff800, 0x007ff800, 0x039ce700, 0x039ce700, 0x039ce700, 0, 0, 0x039ce700, 0x039ce700, 0x039ce700, 0, 0, 0 },
	{ 0, 0, 0, 0x07e00fc0, 0x07e00fc0, 0x07e00fc0, 0x07e00fc0, 0x07e00fc0, 0x07e00fc0, 0x07e00fc0, 0x07e00fc0, 0x07e00fc0, 0x3ffffff8, 0x3ffffff8, 0x3ffffff8, 0x381ff038, 0x381ff038, 0x381ff038, 0x381ff038, 0x381ff038, 0x381ff038, 0x07ffffc0, 0x07ffffc0, 0x07ffffc0, 0x00fffe00, 0x00fffe00, 0x00fffe00, 0x001c7000, 0x001c7000, 0x001c7000, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0x03c3c3c0, 0x03c3c3c0, 0x03c3c3c0, 0x03c3c3c0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x03c3c3c0, 0x03c3c3c0, 0x03c3c3c0, 0x03c3c3c0, 0, 0, 0 },
	{ 0, 0, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x3ffffffc, 0x3ffffffc, 0x3ffffffc, 0x3ffffffc, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0, 0 },
	{ 0, 0, 0x00018000, 0x0003c000, 0x0007e000, 0x000ff000, 0x001ff800, 0x003ffc00, 0x007ffe00, 0x00ffff00, 0x01ffff80, 0x03fbdfc0, 0x07f3cfe0, 0x0fe3c7f0, 0x0fc3c3f0, 0x0f83c1f0, 0x0f03c0f0, 0x0e03c070, 0x0c03c030, 0x0803c010, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0, 0 },
	{ 0, 0, 0, 0, 0x000fe000, 0x0007f000, 0x0003f800, 0x0001fc00, 0x0000fe00, 0x00007f00, 0x00003f80, 0x00001fc0, 0x00000fe0, 0x000007f0, 0x3ffffff8, 0x3ffffffc, 0x3ffffffc, 0x3ffffff8, 0x000007f0, 0x00000fe0, 0x00001fc0, 0x00003f80, 0x00007f00, 0x0000fe00, 0x0001fc00, 0x0003f800, 0x0007f000, 0x000fe000, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0x0007f000, 0x000fe000, 0x001fc000, 0x003f8000, 0x007f0000, 0x00fe0000, 0x01fc0000, 0x03f80000, 0x07f00000, 0x0fe00000, 0x1ffffffc, 0x3ffffffc, 0x3ffffffc, 0x1ffffffc, 0x0fe00000, 0x07f00000, 0x03f80000, 0x01fc0000, 0x00fe0000, 0x007f0000, 0x003f8000, 0x001fc000, 0x000fe000, 0x0007f000, 0, 0, 0, 0 },
	{ 0, 0, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0003c000, 0x0803c010, 0x0c03c030, 0x0e03c070, 0x0f03c0f0, 0x0f83c1f0, 0x0fc3c3f0, 0x0fe3c7f0, 0x07f3cfe0, 0x03fbdfc0, 0x01ffff80, 0x00ffff00, 0x007ffe00, 0x003ffc00, 0x001ff800, 0x000ff000, 0x0007e000, 0x0003c000, 0x00018000, 0, 0 },
	{ 0, 0, 0, 0x02000060, 0x070000f0, 0x0f8001f8, 0x0fc003f0, 0x07e007e0, 0x03f00fc0, 0x01f81f80, 0x00fc3f00, 0x007e7e00, 0x003ffc00, 0x001ff800, 0x000ff000, 0x0007f000, 0x000ff000, 0x001ff800, 0x003ffc00, 0x007e7e00, 0x00fc3f00, 0x01f81f80, 0x03f00fc0, 0x07e007e0, 0x0fc003f0, 0x0f8001f8, 0x0f0000f0, 0x06000060, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0x00200000, 0x00400000, 0x01c00000, 0x03800000, 0x03800000, 0x07000000, 0x07000000, 0x0f000000, 0x0f000000, 0x0f000000, 0x0f000000, 0x0f800000, 0x0f800000, 0x0fc00000, 0x0fc00000, 0x07e00000, 0x07f00020, 0x03fc00c0, 0x03ff0380, 0x01ffff80, 0x00ffff00, 0x003ffc00, 0x000ff000, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xffffffff, 0xffffffff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x00000003, 0x00000007, 0x0000000e, 0x0000001c, 0x00000038, 0x00000070, 0x000000e0, 0x000001c0, 0x00000380, 0x00000700, 0x00000e00, 0x00001c00, 0x00003800, 0x00007000, 0x0000e000, 0x0001c000, 0x00038000, 0x00070000, 0x000e0000, 0x001c0000, 0x00380000, 0x00700000, 0x00e00000, 0x01c00000, 0x03800000, 0x07000000, 0x0e000000, 0x1c000000, 0x38000000, 0x70000000, 0xe0000000, 0xc0000000 },
	{ 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000 },
	{ 0, 0x000ff000, 0x007ffe00, 0x00ffff00, 0x03ffffc0, 0x07ffffe0, 0x0ffffff0, 0x0ffffff0, 0x1ffffff8, 0x3ffffffc, 0x3ffffffc, 0x3ffffffc, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x3ffffffc, 0x3ffffffc, 0x3ffffffc, 0x1ffffff8, 0x0ffffff0, 0x0ffffff0, 0x07ffffe0, 0x03ffffc0, 0x00ffff00, 0x007ffe00, 0x000ff000, 0 },
	{ 0, 0, 0x39ce739c, 0x39ce739c, 0x39ce739c, 0, 0, 0x39ce739c, 0x39ce739c, 0x39ce739c, 0, 0, 0x39ce739c, 0x39ce739c, 0x39ce739c, 0, 0, 0x39ce739c, 0x39ce739c, 0x39ce739c, 0, 0, 0x39ce739c, 0x39ce739c, 0x39ce739c, 0, 0, 0x39ce739c, 0x39ce739c, 0x39ce739c, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x18181818, 0x3c3c3c3c, 0x3c3c3c3c, 0x18181818, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x60606060, 0xf0f0f0f0, 0xf0f0f0f0, 0x60606060, 0x06060606, 0x0f0f0f0f, 0x0f0f0f0f, 0x06060606, 0x60606060, 0xf0f0f0f0, 0xf0f0f0f0, 0x60606060, 0x06060606, 0x0f0f0f0f, 0x0f0f0f0f, 0x06060606, 0x60606060, 0xf0f0f0f0, 0xf0f0f0f0, 0x60606060, 0x06060606, 0x0f0f0f0f, 0x0f0f0f0f, 0x06060606, 0x60606060, 0xf0f0f0f0, 0xf0f0f0f0, 0x60606060, 0x06060606, 0x0f0f0f0f, 0x0f0f0f0f, 0x06060606 },
	{ 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0, 0x07ffffe0, 0x1ffffff8, 0x3ffffffc, 0x3ffffffc, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x3ffffffc, 0x3ffffffc, 0x1ffffff8, 0x07ffffe0, 0 },
	{ 0, 0, 0, 0x01ffff80, 0x01ffff80, 0x03ffffc0, 0x03ffffc0, 0x07ffffe0, 0x07ffffe0, 0x0ffffff0, 0x1ffffff8, 0x1ffffff8, 0x3ffffffc, 0x3ffffffc, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x3ffffffc, 0x3ffffffc, 0x1ffffff8, 0x1ffffff8, 0x0ffffff0, 0x07ffffe0, 0x07ffffe0, 0x03ffffc0, 0x03ffffc0, 0x01ffff80, 0x01ffff80, 0, 0, 0 },
	{ 0, 0x00010000, 0x00030000, 0x00030000, 0x00078000, 0x00078000, 0x00078000, 0x000fc000, 0x000fc000, 0x000fc000, 0x001fe000, 0x001fe000, 0x1fffffe0, 0xfffffffe, 0x7ffffff8, 0x3ffffff0, 0x1fffffe0, 0x07ffff80, 0x03ffff00, 0x01fffe00, 0x00fffc00, 0x00fffc00, 0x00fffc00, 0x01fffe00, 0x01fffe00, 0x01fffe00, 0x03f87f00, 0x03f03f00, 0x03c00f00, 0x03800700, 0x07000380, 0 },
	{ 0, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x7ffffffe, 0x7ffffffe, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0x00018000, 0 },
	{ 0, 0, 0, 0x00008000, 0x00008000, 0x00008000, 0x00008000, 0x0001c000, 0x0001c000, 0x0601c030, 0x01c1c1c0, 0x00fbef80, 0x007fff00, 0x001ffc00, 0x000ff800, 0x000ff800, 0x001ffc00, 0x003ffe00, 0x007fff00, 0x01f1c7c0, 0x0381c0e0, 0x0401c010, 0x0001c000, 0x0001c000, 0x00008000, 0x00008000, 0x00008000, 0x00008000, 0, 0, 0, 0 },
	{ 0, 0, 0, 0x00010000, 0x00010000, 0x00010000, 0x00010000, 0x00038000, 0x00038000, 0x0007c000, 0x0007c000, 0x000fe000, 0x001ff000, 0x003ff800, 0x007ffc00, 0x007ffc00, 0x00fffe00, 0x00fffe00, 0x01ffff00, 0x01ffff00, 0x01ffff00, 0x01ffff00, 0x01ffff00, 0x00fffe00, 0x00fffe00, 0x007ffc00, 0x003ff800, 0x001ff000, 0x0007c000, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0x07f81ff0, 0x1ffc3ff8, 0x1ffe7ffc, 0x3ffffffc, 0x3ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7ffffffe, 0x3ffffffe, 0x3ffffffc, 0x1ffffffc, 0x0ffffff8, 0x07ffffe0, 0x01ffff80, 0x007ffe00, 0x003ffc00, 0x000ff800, 0x0007f000, 0x0003e000, 0x0001c000, 0x00018000, 0x00008000, 0x00008000, 0, 0, 0 },
	{ 0x003fe000, 0x00fff000, 0x01fff800, 0x03e0fc00, 0x03c03e00, 0x07001e00, 0x0f000f00, 0x0e000700, 0x0c000780, 0x1c000380, 0x187e0380, 0x19ff01c0, 0x1bff81c4, 0x13ff81cc, 0x17f9c1fc, 0x17f0c1f8, 0x17e061f8, 0x1fe061e0, 0x1fe061c0, 0x1fe061c0, 0x1fe061c0, 0x1ff0e180, 0x1ff9e380, 0x0fffe380, 0x0fffc300, 0x0fffc700, 0x07ffc600, 0x03ff8e00, 0x03ff1c00, 0x01fe3800, 0x00f0f000, 0x003fe000 },
	{ 0, 0, 0, 0x00008000, 0x00008000, 0x00008000, 0x00008000, 0x00808080, 0x00408100, 0x00208200, 0x00108400, 0x00088800, 0x00049000, 0x0002a000, 0x0001c000, 0x0ffffff8, 0x0001c000, 0x0002a000, 0x00049000, 0x00088800, 0x00108400, 0x00208200, 0x00408100, 0x00808080, 0x00008000, 0x00008000, 0x00008000, 0x00008000, 0, 0, 0, 0 },
	{ 0, 0, 0x0003f000, 0x0003f000, 0x0007e000, 0x0007c000, 0x000fc000, 0x000f8000, 0x000f0000, 0x001f0000, 0x001e0000, 0x003ffe00, 0x003ffe00, 0x007ffc00, 0x007ff800, 0x00fff000, 0x0001f000, 0x0003e000, 0x0003c000, 0x00078000, 0x00070000, 0x000f0000, 0x000e0000, 0x001c0000, 0x00180000, 0x00300000, 0x00300000, 0x00600000, 0x00400000, 0, 0, 0 },
	{ 0, 0x00000800, 0x00001800, 0x00003800, 0x00007800, 0x0000f800, 0x0001f800, 0x0003f800, 0x0007f800, 0x000ff800, 0x001ff800, 0x003ff800, 0x007ff800, 0x00fff800, 0x01fff800, 0x03fff800, 0x03fff800, 0x01fff800, 0x00fff800, 0x007ff800, 0x003ff800, 0x001ff800, 0x000ff800, 0x0007f800, 0x0003f800, 0x0001f800, 0x0000f800, 0x00007800, 0x00003800, 0x00001800, 0x00000800, 0 },
	{ 0, 0x55555555, 0, 0xaaaaaaaa, 0, 0x55555555, 0, 0xaaaaaaaa, 0, 0x55555555, 0, 0xaaaaaaaa, 0, 0x55555555, 0, 0xaaaaaaaa, 0, 0x55555555, 0, 0xaaaaaaaa, 0, 0x55555555, 0, 0xaaaaaaaa, 0, 0x55555555, 0, 0xaaaaaaaa, 0, 0x55555555, 0, 0xaaaaaaaa },
	{ 0x88888888, 0x50505050, 0x20202020, 0x50505050, 0x88888888, 0, 0, 0, 0x88888888, 0x05050505, 0x02020202, 0x05050505, 0x88888888, 0, 0, 0, 0x88888888, 0x50505050, 0x20202020, 0x50505050, 0x88888888, 0, 0, 0, 0x88888888, 0x05050505, 0x02020202, 0x05050505, 0x88888888, 0, 0, 0 },
	{ 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555, 0x55555555 },
	{ 0, 0, 0, 0x0007e000, 0x001ff800, 0x001ff800, 0x001ff800, 0x003ffc00, 0x003ffc00, 0x07ffffe0, 0x0ffffff0, 0x1ffffff8, 0x1ffe7ff8, 0x1ff81ff8, 0x1ff81ff8, 0x1ff00ff8, 0x1ff00ff8, 0x1ff81ff8, 0x0ff81ff0, 0x03fe7fc0, 0x03ffffc0, 0x03ffffc0, 0x07ffffe0, 0x07ffffe0, 0x07ffffe0, 0x03ffffc0, 0x03ffffc0, 0x03ffffc0, 0x01fc3f00, 0, 0, 0 },
	{ 0, 0, 0, 0x0007f000, 0x000c1800, 0x00180c00, 0x00100400, 0x00100400, 0x00100400, 0x03f007e0, 0x0e180c38, 0x0801c008, 0x1807f00c, 0x100ff804, 0x100ff804, 0x100ff804, 0x180ff80c, 0x080ff808, 0x0e0ff838, 0x03c7f1e0, 0x0183e0c0, 0x03000060, 0x02000020, 0x02000020, 0x02008020, 0x02008020, 0x0301c060, 0x018360c0, 0x00ee3b80, 0x00380e00, 0, 0 },
	{ 0, 0, 0, 0, 0x00038000, 0x0007c000, 0x000fe000, 0x000fe000, 0x0007c000, 0x03038180, 0x0f8103e0, 0x0fc107e0, 0x0fc107e0, 0x07e10fc0, 0x03193180, 0x0007c000, 0x00038000, 0x000fe000, 0x03393980, 0x07e10fc0, 0x0fc107e0, 0x0fc107e0, 0x0f8103e0, 0x03038180, 0x0007c000, 0x000fe000, 0x000fe000, 0x0007c000, 0x00038000, 0, 0, 0 },
	{ 0, 0, 0, 0, 0x0003e000, 0x0003e000, 0x0003e000, 0x0003e000, 0x0183e0c0, 0x03c3e1e0, 0x03f3e7e0, 0x07fffff0, 0x07fffff0, 0x01ffffc0, 0x007fff00, 0x001ffc00, 0x001ffc00, 0x007fff00, 0x00ffff80, 0x03ffffe0, 0x07fffff0, 0x07fbeff0, 0x03e3e3e0, 0x03c3e1c0, 0x0103e040, 0x0003e000, 0x0003e000, 0x0003e000, 0x0003e000, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0x07ffffe0, 0x18000018, 0x10000008, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x20000004, 0x10000008, 0x18000018, 0x07ffffe0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0x00100000, 0x00180000, 0x00080000, 0x00080000, 0x00080000, 0x00080000, 0x00080000, 0x00080000, 0x00180000, 0x00184000, 0x00104000, 0x00104000, 0x00106000, 0x00302000, 0x00202000, 0x00202000, 0x00603000, 0x00603000, 0x00603000, 0x00607000, 0x00606000, 0x0038e000, 0x001fc000, 0x00038000, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0x00180000, 0x00180000, 0x00180380, 0x00180300, 0x00380700, 0x00280a00, 0x002c1a00, 0x00243200, 0x10246400, 0x1c62c400, 0x1b428438, 0x09e38df8, 0x04610f10, 0x04000020, 0x020000e0, 0x00000080, 0x00000380, 0x00000200, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0x000ff000, 0x003f0c00, 0x00ff0300, 0x01ff0080, 0x03ff0040, 0x07ff0020, 0x0fff0010, 0x0fff0010, 0x1fff0008, 0x1fff0008, 0x3fff0004, 0x3fff0004, 0x3fff0004, 0x3fff0004, 0x2000fffc, 0x2000fffc, 0x2000fffc, 0x2000fffc, 0x1000fff8, 0x1000fff8, 0x0800fff0, 0x0800fff0, 0x0400ffe0, 0x0200ffc0, 0x0100ff80, 0x00c0ff00, 0x0030fc00, 0x000ff000, 0, 0 },
	{ 0, 0, 0, 0x000ff000, 0x001ff800, 0x001e7800, 0x001c3800, 0x00181800, 0x001ff800, 0x001ff800, 0x001ff800, 0x0ffffff0, 0x1ffffff8, 0x1f7ffef8, 0x1e7ffe78, 0x1c7ffe38, 0x1c7ffe38, 0x1e7ffe78, 0x1f7ffef8, 0x1ffffff8, 0x0ffffff0, 0x001ff800, 0x001ff800, 0x00181800, 0x001c3800, 0x001e7800, 0x001ff800, 0x001ff800, 0x000ff000, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0x00fe7f80, 0x03ffffe0, 0x07ffffe0, 0x07fffff0, 0x0ffffff0, 0x0ffffff8, 0x1ffffff8, 0x1ffffffc, 0x3ffffffc, 0x3ffffffc, 0x3ffffffe, 0x3ffffffe, 0x7ffffffe, 0x7ffffffe, 0x7fe003fe, 0x7fc001fe, 0x7f8001fe, 0x7f8000fe, 0x7f0000fe, 0x7f00007e, 0x7e00003e, 0x3800001c, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0x0000e000, 0x0000f000, 0x0000f000, 0x00007800, 0x000e7800, 0x000e3c00, 0x000f1c00, 0x000f1e00, 0x00e79e00, 0x00f38e00, 0x00f38e00, 0x00738e00, 0x00738e00, 0x00738e00, 0x00f38e00, 0x00f38e00, 0x00e79e00, 0x00679e00, 0x000f1c00, 0x000f3c00, 0x000e3c00, 0x00047800, 0x0000f800, 0x0000f000, 0x0000e000, 0x00004000, 0, 0 },
	{ 0, 0, 0x30000006, 0x3800000c, 0x1c000018, 0x0e000070, 0x070000e0, 0x03c001c0, 0x01e007c0, 0x01fc3f80, 0x00ffff00, 0x007fff00, 0x007ffe00, 0x007ffe00, 0x003ffe00, 0x003ffe00, 0x003ffc00, 0x003ffe00, 0x007ffe00, 0x007ffe00, 0x007fff00, 0x00ffff00, 0x00ff7f80, 0x01f00f80, 0x03c003c0, 0x078000e0, 0x06000070, 0x0c000038, 0x1800001c, 0x3000000e, 0x20000006, 0 },
	{ 0, 0, 0, 0, 0x00020000, 0x00030000, 0x00038000, 0x0003c000, 0x0003f000, 0x0003f800, 0x00037e00, 0x00033f00, 0x00030f00, 0x00030780, 0x00030380, 0x00030380, 0x00030380, 0x00030300, 0x00030200, 0x00030400, 0x00030800, 0x00031000, 0x00030000, 0x000f0000, 0x003f0000, 0x007f0000, 0x00fe0000, 0x00fe0000, 0x007c0000, 0, 0, 0 },
	{ 0, 0, 0, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x1ffffff8, 0x1ffffff8, 0x1ffffff8, 0x1ffffff8, 0x1ffffff8, 0x1ffffff8, 0x1ffffff8, 0x1ffffff8, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0x000ff000, 0, 0, 0 },
	{ 0, 0, 0, 0x000ff000, 0x003ffc00, 0x00f81f00, 0x01c00380, 0x038001c0, 0x07c000e0, 0x06e00060, 0x0c700030, 0x0c380030, 0x1c1c0038, 0x180e0018, 0x18070018, 0x18038018, 0x1801c018, 0x1800e018, 0x18007018, 0x1c003838, 0x0c001c30, 0x0c000e30, 0x06000760, 0x070003e0, 0x038001c0, 0x01c00380, 0x00f81f00, 0x003ffc00, 0x000ff000, 0, 0, 0 },
	{ 0, 0x000ff000, 0x007ffe00, 0x00f81f00, 0x03c003c0, 0x078001e0, 0x0e000070, 0x0c000030, 0x1c000038, 0x3800001c, 0x3000000c, 0x3000000c, 0x7000000e, 0x60000006, 0x60000006, 0x60000006, 0x60000006, 0x60000006, 0x60000006, 0x7000000e, 0x3000000c, 0x3000000c, 0x3800001c, 0x1c000038, 0x0c000030, 0x0e000070, 0x078001e0, 0x03c003c0, 0x00f81f00, 0x007ffe00, 0x000ff000, 0 },
	{ 0, 0, 0, 0x003ff800, 0x01c00700, 0x01000100, 0x01c00700, 0x013ff900, 0x01800300, 0x00e00e00, 0x00bffa00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00a44a00, 0x00800200, 0x00600c00, 0x001ff000, 0, 0 },
	{ 0, 0, 0x00800100, 0x00800100, 0x00800100, 0x01c00380, 0x01c00380, 0x3ffe7ffc, 0x0ff81ff0, 0x07f00fe0, 0x03e007c0, 0x03e007c0, 0x07700ee0, 0x04100820, 0x08081010, 0, 0, 0x00800100, 0x00800100, 0x00800100, 0x01c00380, 0x01c00380, 0x3ffe7ffc, 0x0ff81ff0, 0x07f00fe0, 0x03e007c0, 0x03e007c0, 0x07700ee0, 0x04100820, 0x08081010, 0, 0 },
	{ 0, 0, 0, 0x00020000, 0x00020000, 0x03030000, 0x01810000, 0x00818000, 0x00808000, 0x0080e060, 0x00c03fc0, 0x00800000, 0x01800000, 0x01000000, 0x07000000, 0x0c000070, 0x000000c0, 0x00000380, 0x00000200, 0x00000600, 0x06000400, 0x0fe00c00, 0x00300800, 0x00180800, 0x00080800, 0x00080800, 0x000c0c00, 0x00040400, 0x00040000, 0, 0, 0 },
	{ 0, 0x00018000, 0x0003c000, 0x0007e000, 0x000ff000, 0x001ff800, 0x003ffc00, 0x007ffe00, 0x00ffff00, 0x01ffff80, 0x03ffffc0, 0x001ff800, 0x003ffc00, 0x007ffe00, 0x00ffff00, 0x01ffff80, 0x03ffffc0, 0x07ffffe0, 0x003ffc00, 0x007ffe00, 0x00ffff00, 0x01ffff80, 0x03ffffc0, 0x07ffffe0, 0x0ffffff0, 0x0007e000, 0x0007e000, 0x0007e000, 0x0007e000, 0x0007e000, 0, 0 },
	{ 0, 0, 0, 0x000ff000, 0x00301c00, 0x00c00300, 0x01000180, 0x020000c0, 0x04000060, 0x04000020, 0x09f00010, 0x0bfc0010, 0x17fe0008, 0x1ffe0008, 0x1f9f0308, 0x1f0f0708, 0x1f0f0708, 0x1f9f0208, 0x1fff0018, 0x1fff8018, 0x0fffc030, 0x0fffe0f0, 0x07ffffe0, 0x07ffffe0, 0x03ffffc0, 0x01ffff80, 0x00ffff00, 0x003ffc00, 0x000ff000, 0, 0, 0 },
	{ 0, 0, 0, 0x0007e000, 0x000ff000, 0x001ff800, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0x003ffc00, 0x00318c00, 0x00118800, 0x00118800, 0x001ff800, 0x001e7000, 0x0007e000, 0x0007e000, 0x0003c000, 0x00c18300, 0x00e00700, 0x00f00f00, 0x019e7b80, 0x0007e000, 0x0003c000, 0x000e7000, 0x001c3800, 0x00f81f00, 0x01f00f80, 0x01e00700, 0x00600600, 0, 0 },
	{ 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000, 0x0007c000 }
};

// Address: 0x0022C128
PictureScale g_pictureScales[5] = {
	{ 0.4f, 0.4f },
	{ 0.4f, 0.4f },
	{ 0.2f, 0.2f },
	{ 0.2f, 0.2f },
	{ 0.2f, 0.2f }
};

// Address: 0x0022C150
PictureFrame g_pictureFrames[15] = {
	{ 128.0f, 128.0f, 0x80, 0.0f, 0.0f, 128.0f, 128.0f, 256.0f, 1.2e+02f, 128.0f, 128.0f },
	{ 128.0f, 128.0f, 0x80, 0.0f, 0.0f, 128.0f, 128.0f, 256.0f, 1.2e+02f, 128.0f, 128.0f },
	{ 384.0f, 256.0f, 0x200, 0.0f, 0.0f, 384.0f, 256.0f, 128.0f, 8e+01f, 384.0f, 256.0f },
	{ 512.0f, 256.0f, 0x200, 0.0f, 0.0f, 512.0f, 256.0f, 64.0f, 8e+01f, 512.0f, 256.0f },
	{ 512.0f, 256.0f, 0x400, 0.0f, 0.0f, 1024.0f, 256.0f, 5e+01f, 8e+01f, 1024.0f, 256.0f },
	{ 256.0f, 256.0f, 0x80, 0.0f, 0.0f, 128.0f, 128.0f, 192.0f, 8e+01f, 256.0f, 256.0f },
	{ 256.0f, 256.0f, 0x80, 0.0f, 0.0f, 128.0f, 128.0f, 192.0f, 8e+01f, 256.0f, 256.0f },
	{ 512.0f, 256.0f, 0x200, 0.0f, 0.0f, 384.0f, 256.0f, -64.0f, -176.0f, 768.0f, 512.0f },
	{ 512.0f, 256.0f, 0x200, 0.0f, 0.0f, 512.0f, 256.0f, 5e+01f, 8e+01f, 1024.0f, 512.0f },
	{ 512.0f, 256.0f, 0x400, 0.0f, 0.0f, 1024.0f, 256.0f, 5e+01f, 8e+01f, 2048.0f, 512.0f },
	{ 512.0f, 256.0f, 0x80, 0.0f, 0.0f, 128.0f, 128.0f, 64.0f, 8e+01f, 512.0f, 512.0f },
	{ 512.0f, 256.0f, 0x80, 0.0f, 0.0f, 128.0f, 128.0f, 64.0f, 8e+01f, 512.0f, 512.0f },
	{ 512.0f, 256.0f, 0x200, 0.0f, 0.0f, 384.0f, 256.0f, -6.4e+02f, -432.0f, 1536.0f, 1024.0f },
	{ 512.0f, 256.0f, 0x200, 0.0f, 0.0f, 512.0f, 256.0f, 5e+01f, 8e+01f, 2048.0f, 1024.0f },
	{ 512.0f, 256.0f, 0x400, 0.0f, 0.0f, 1024.0f, 256.0f, 5e+01f, 8e+01f, 4096.0f, 1024.0f }
};

// Address: 0x0022C3E8
MenuQuadUV g_menuQuadUVs[5] = {
	{ 0.42285156f, 0.04296875f, 0.6201172f, 0.23339844f },
	{ 0.42285156f, 0.04296875f, 0.6201172f, 0.23339844f },
	{ 0.37304688f, 0.04296875f, 0.6689453f, 0.23339844f },
	{ 0.32421875f, 0.04296875f, 0.71875f, 0.23339844f },
	{ 0.12695312f, 0.04296875f, 0.91503906f, 0.23339844f }
};

// Address: 0x0022C438
SizeQuadUV g_sizeQuadUVs[5] = {
	{ { 0.8979752f, 0.1094445f, 0.69639623f, 0.10939455f, 0.8979752f, 0.326813f, 0.6963483f, 0.32676208f } },
	{ { 0.08691005f, 0.5791683f, 0.21905787f, 0.23413362f, 0.48567826f, 0.6935096f, 0.61782604f, 0.34847483f } },
	{ { 0.4942119f, 0.038873482f, 0.4942119f, 0.2116486f, 0.8533728f, 0.038873482f, 0.8533728f, 0.2116486f } },
	{ { 0.07565604f, 0.038865842f, 0.07565604f, 0.21027493f, 0.41446885f, 0.038865842f, 0.41446885f, 0.21027493f } },
	{ { 0.12734552f, 0.041277133f, 0.12734552f, 0.2318968f, 0.9149976f, 0.041277133f, 0.9149976f, 0.2318968f } }
};

// Address: 0x0022C4D8
float g_brushReach[5] = { 14.0f, 16.0f, 18.0f, 20.0f, 24.0f };

// Address: 0x0022C4EC
float g_sizeScales[3] = { 1.0f, 2.0f, 4.0f };

// Address: 0x0022C4F8
float g_brushMinOffset[5] = { -10.0f, -8.0f, -6.0f, -4.0f, 0.0f };

// Address: 0x0022C50C
UINT g_grainDelays[5] = { 0, 2, 7, 0xa, 0x14 };

// Address: 0x0022C520
float g_grainSpeeds[5] = { 0.03f, 0.04f, 0.05f, 0.06f, 0.08f };

// Address: 0x0022C538
float g_grainScatterEven[16] = { -1.0f, 1.0f, -2.0f, 3.0f, -4.0f, 4.0f, -6.0f, 6.0f, 5.0f, -7.0f, 2.0f, -4.0f, 7.0f, -5.0f, -6.0f, -10.0f };

// Address: 0x0022C578
float g_grainScatterOdd[16] = { 1.0f, -1.0f, 3.0f, -3.0f, 5.0f, -5.0f, 7.0f, -7.0f, 9.0f, -9.0f, 10.0f, -10.0f, 4.0f, -2.0f, 5.0f, -8.0f };

// Address: 0x0022C5B8
UINT g_grainScatterMasks[5] = { 1, 3, 3, 7, 0xf };

// Address: 0x0022C5CC
float g_cursorReach[5] = { 14.0f, 16.0f, 18.0f, 20.0f, 24.0f };

// Address: 0x0022C5E0
float g_stampCursorReach = 32.0f;

// Address: 0x0022C5E4
float g_cursorSizeScales[3] = { 1.0f, 2.0f, 4.0f };

// Address: 0x0022C5F0
float g_cursorMinOffset[5] = { -10.0f, -8.0f, -6.0f, -4.0f, 0.0f };

// Address: 0x0022C604
float g_stampCursorMinOffset = 4.0f;

// Address: 0x0025B120
UINT g_stampPixels[1024] = { 0 };

// Address: 0x0025C120
GraffitiVertex g_sizeQuadVertices[5][4] = { 0 };

// Address: 0x0025C300
CQuadBatch * g_sizeQuads[5] = { 0 };

// Address: 0x0025C314
CQuadBatch * g_editorPictureQuads = 0;

// Address: 0x0025C318
CQuadBatch * g_spareQuads_MAYBE = 0;

// Address: 0x0025C31C
CQuadBatch * g_brushCursorQuads = 0;

// Address: 0x0025C320
CQuadBatch * g_menuQuads = 0;
