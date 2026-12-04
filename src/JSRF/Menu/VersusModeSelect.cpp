/* JSRF Decompilation: JSRF/Menu/VersusModeSelect.cpp
Object 0x001379E0-0x00139B4F: the action CVersusModeSelect (vtable 0x001DEA60, made by the
versus menu as action 0x1DE9), the page on which the players pick the kind of game of a versus game:
the destructor, CVersusModeSelect::MergePadButtons (which merges the buttons of the four pads), the members 0x00138070-
0x001395F0, then the constructor 0x00139970, which comes after the methods (its handler 0x0018A368
and the scalar deleting destructor 0x00139B30 follow).
*/

#include "VersusModeSelect.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../Input/PadHost.hpp"

// Address: 0x00139970
// Status: matching
// Quality: stand-in (the five choices are cleared by indexing past the first of them)
// The five choices (0x4C-0x5C, adjacent words) and the four players are cleared by loops: VC7 unrolls them
// completely, each through a fresh zero register (xor edx,edx / xor eax,eax), where single stores reuse the
// zero kept in edi.
// Sets up the page: the lighting of the 2D pass, the blend (0x302, 0x303), the buttons, the sprite and its
// motion from the garage file (type 0x12).
CVersusModeSelect::CVersusModeSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x200);
	this->state = 0;
	this->mode = 0;
	LightSettings part;
	g_lightStack.CopyDefaultPart(&part);
	part.diffuseVertexData2 = 0xFFFFFF;
	part.diffuseVertexData1 = 0xFFFFFF;
	part.lightDirection1.x = 0.0f;
	part.lightDirection1.y = 0.0f;
	part.lightDirection1.z = 1.0f;
	part.fogEnable = 0;
	part.lightColour = 0xFFFFFF;
	part.ambient = 0;
	g_lightStack.SetPart(&part);
	g_lightStack.ApplyPartLights(0);
	if (g_textureOps[0] != 2) {
		g_textureOps[0] = 2;
		g_pMGameGLInterface->setTextureOps(0, 2);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	this->pulseRate = 1.0f;
	this->pulse = 0.0f;
	this->colour[3] = 100;
	this->colour[2] = 100;
	this->colour[1] = 100;
	this->colour[0] = 100;
	for (int i = 0; i < 5; i++) {
		(&this->kind)[i] = 0;
	}
	this->LayoutButtons();
	this->repeatDelay = 0;
	this->created = 0;
	for (int j = 0; j < 4; j++) {
		this->players[j] = 0;
	}
	this->secondPlayer = this->firstPlayer = -1;
	this->motion = (Motion *)FileGet(eFILETYPE_GARAGE, 1, 3, 0);
	this->progress = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 0xD);
	this->frame = 0.0f;
}

// Address: 0x001379E0
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CVersusModeSelect::~CVersusModeSelect() {
}

// Address: 0x001379F0
// Status: matching
// VC7 unrolls this loop by four and keeps the loop test only because the first test is written as two
// (`& 1 || & 4`, merged later into one test of 5): with a single `& 5` the body is small enough to be
// unrolled completely. The shift is written at each use (`pad * 8`, recomputed by lea in each branch); a
// shift local stays in ecx and makes the mask tests memory operands. The delay test is `> 0` (jbe).
// Merges the pad buttons of the four pads into this->buttons, a byte per pad (bits 0-3 of the byte: 5 and 10
// of the pressed mask, bits 4-7: the directions 0x1000, 0x2000, 0x4000, 0x8000). The directions repeat when
// held: pressing sets the delay repeatDelay to 15 frames, holding sets 10 when it has run out.
void CVersusModeSelect::MergePadButtons() {
	this->buttons = 0;
	for (UINT pad = 0; pad < 4; pad++) {
		if ((g_inputs[pad].pressedButtonMask & 1) || (g_inputs[pad].pressedButtonMask & 4)) {
			this->buttons |= 5 << pad * 8;
		}
		if (g_inputs[pad].pressedButtonMask & 10) {
			this->buttons |= 10 << pad * 8;
		}
		if (g_inputs[pad].pressedButtonMask & 0x1000) {
			this->repeatDelay = 15;
			this->buttons |= 0x10 << pad * 8;
		}
		if (g_inputs[pad].pressedButtonMask & 0x2000) {
			this->repeatDelay = 15;
			this->buttons |= 0x20 << pad * 8;
		}
		if (g_inputs[pad].pressedButtonMask & 0x4000) {
			this->repeatDelay = 15;
			this->buttons |= 0x40 << pad * 8;
		}
		if (g_inputs[pad].pressedButtonMask & 0x8000) {
			this->repeatDelay = 15;
			this->buttons |= 0x80 << pad * 8;
		}
		if ((g_inputs[pad].heldButtonMask & 0x1000) && this->repeatDelay == 0) {
			this->repeatDelay = 10;
			this->buttons |= 0x10 << pad * 8;
		}
		if ((g_inputs[pad].heldButtonMask & 0x2000) && this->repeatDelay == 0) {
			this->repeatDelay = 10;
			this->buttons |= 0x20 << pad * 8;
		}
		if ((g_inputs[pad].heldButtonMask & 0x4000) && this->repeatDelay == 0) {
			this->repeatDelay = 10;
			this->buttons |= 0x40 << pad * 8;
		}
		if ((g_inputs[pad].heldButtonMask & 0x8000) && this->repeatDelay == 0) {
			this->repeatDelay = 10;
			this->buttons |= 0x80 << pad * 8;
		}
	}
	if (this->repeatDelay > 0) {
		this->repeatDelay--;
	}
}

// The graphics interface's vtable is read again at every call.

// Address: 0x00138070
// Status: matching
// Quality: stand-in (the quads are walked with a pointer and a countdown)
// Makes the 0x3A quad objects, once.
void CVersusModeSelect::MakeButtonQuads() {
	if (this->created == 0) {
		CQuadBatch ** out = this->quads;
		for (int i = 0x3A; i != 0; i--) {
			g_drawFactory->createChild(1, 0, (CQuadBatch * *)out);
			out++;
		}
		this->created = 1;
	}
}

// Address: 0x001380C0
// Status: matching
// Quality: stand-in (the quads are walked with a pointer and a countdown)
// Releases them.
void CVersusModeSelect::ReleaseButtonQuads() {
	CQuadBatch ** p = this->quads;
	for (int i = 0x3A; i != 0; i--) {
		if (*p != NULL) {
			(*p)->Release();
			*p = NULL;
		}
		p++;
	}
	this->created = 0;
}

// Address: 0x00138100
// Status: matching
// Quality: stand-in (the rectangles are written through an int pointer to their second word, stepped by five words)
// Lays out the rectangles of the 28 buttons of the page: 2 and 5 across the top, 3 and 3 and 3 on the
// right, 4 and 4 below and 4 along the bottom, each as wide as a step less 0x25 (0x29 and 0x5E steps).
void CVersusModeSelect::LayoutButtons() {
	UINT x;
	int * p;
	x = 0x68;
	p = &this->rects[0].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x25;
		p[0] = 0x4A;
		p[2] = 0x6F;
		x += 0x25;
		p += 5;
	} while (x < 0xB2);
	x = 0x68;
	p = &this->rects[2].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x25;
		p[0] = 0xAF;
		p[2] = 0xD4;
		x += 0x25;
		p += 5;
	} while (x < 0x121);
	x = 0x135;
	p = &this->rects[7].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x25;
		p[0] = 0x108;
		p[2] = 0x12D;
		x += 0x29;
		p += 5;
	} while (x < 0x1B0);
	x = 0x135;
	p = &this->rects[10].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x25;
		p[0] = 0x130;
		p[2] = 0x155;
		x += 0x29;
		p += 5;
	} while (x < 0x1B0);
	x = 0x1AF;
	p = &this->rects[13].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x25;
		p[0] = 0x130;
		p[2] = 0x155;
		x += 0x29;
		p += 5;
	} while (x < 0x22A);
	x = 0x68;
	p = &this->rects[16].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x25;
		p[0] = 0x115;
		p[2] = 0x13A;
		x += 0x25;
		p += 5;
	} while (x < 0xFC);
	x = 0x68;
	p = &this->rects[20].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x25;
		p[0] = 0x115;
		p[2] = 0x13A;
		x += 0x25;
		p += 5;
	} while (x < 0xFC);
	x = 0x99;
	p = &this->rects[24].y0;
	do {
		p[1] = x;
		p[-1] = x - 0x55;
		p[0] = 0x160;
		p[2] = 0x1B2;
		x += 0x5E;
		p += 5;
	} while (x < 0x211);
}

// Address: 0x00138290
// Status: matching
// The mode 3 block tests the same condition as the mode 2 block, so its kind test is repeated (cmp ecx, ecx
// with the 1 in the register). The loops are counted up by an unsigned index with the count in a local
// (test, jbe), and VC7 turns them into the pointer and countdown forms.
// Sets how each button looks for the mode: 0 for the first seven, 3 (greyed) for the others, then what
// the mode lets the players pick: the entries of the stage list that choiceStageMasks allows (4 when not),
// the player buttons by the pads that are connected, the buttons of the choices already made (2) and
// the one under the cursor (1).
void CVersusModeSelect::SetButtonLooks() {
	// Address: 0x0022D78C
	// Symbol: ?choiceStageMasks@?1??SetButtonLooks@CVersusModeSelect@@QAEXXZ@4PAIA
	// The entries of the stage list that each choice of the first row allows (bits 0-8)
	static UINT choiceStageMasks[5] = { 0x78, 0x38, 7, 7, 7 };
	for (int i = 0; i < 7; i++) {
		this->rects[i].look = 0;
	}
	for (int i = 7; i < 28; i++) {
		this->rects[i].look = 3;
	}
	if (this->mode >= 1) {
		this->stageMask = choiceStageMasks[this->choice];
		if (this->stageMask & 0x40) {
			this->stageMask |= 0x1C0;
		}
		for (UINT i = 0; i < 9; i++) {
			if (this->stageMask & (1 << i)) {
				this->rects[7 + i].look = 0;
			} else {
				this->rects[7 + i].look = 4;
			}
		}
	}
	if (this->mode >= 2 && (this->kind != 1 || this->choice == 1)) {
		for (int i = 0; i < 4; i++) {
			if (this->pads[i] != 0) {
				this->rects[16 + i].look = 4;
				this->rects[20 + i].look = 0;
			} else {
				this->rects[16 + i].look = 5;
				this->rects[20 + i].look = 6;
			}
		}
	}
	if (this->mode >= 3 && (this->kind != 1 || this->choice == 1)) {
		if (this->kind == 1) {
			if (this->playerCount == 2) {
				this->rects[24].look = 4;
				this->rects[25].look = 0;
			} else if (this->playerCount == 1) {
				this->rects[24].look = 0;
				this->rects[25].look = 4;
			} else {
				for (int i = 0; i < 2; i++) {
					this->rects[24 + i].look = 4;
				}
			}
		} else if (this->stage >= 6) {
			this->rects[24].look = (1 < this->playerCount) ? 0 : 4;
		} else if (this->playerCount > 2) {
			if (this->choice != 0) {
				UINT n = (this->kind == 0) * 2 + 2;
				for (UINT i = 0; i < n; i++) {
					this->rects[24 + i].look = 0;
				}
			} else {
				UINT n = (this->kind == 0) * 2 + 2;
				for (UINT i = 0; i < n; i++) {
					this->rects[24 + i].look = 4;
				}
			}
		} else {
			UINT n = (this->kind == 0) * 2 + 2;
			for (UINT i = 0; i < n; i++) {
				this->rects[24 + i].look = 4;
			}
		}
	}
	switch (this->mode) {
	case 3:
	case 4:
		this->rects[this->stage + 7].look = 2;
		for (int i = 0; i < 4; i++) {
			if (this->players[i] != 0) {
				this->rects[16 + i].look = 2;
			}
		}
	case 2:
		this->rects[this->choice + 2].look = 2;
	case 1:
		this->rects[this->kind].look = 2;
	}
	switch (this->mode) {
	case 0:
		this->rects[this->kind].look = 1;
		break;
	case 1:
		this->rects[this->choice + 2].look = 1;
		break;
	case 2:
		this->rects[this->stage + 7].look = 1;
		break;
	case 4:
		this->rects[this->cursor + 24].look = 1;
		break;
	}
}

// Address: 0x00138540
// Status: matching
// Steps the frame of the motion (half a frame a call, back to 0 at its end) and draws the sprite in the
// bottom right corner at depth z.
void CVersusModeSelect::DrawMotionSprite(float z) {
	if (this->motion != NULL) {
		this->frame += 0.5f;
		if (this->frame >= (float)this->motion->frames) {
			this->frame = 0.0f;
		}
	}
	if (this->progress != NULL) {
		PushMatrix();
		this->progress->entryList->SetTextureTransformKind(0, 0);
		TranslateX(0.76f);
		TranslateY(-0.88f);
		TranslateZ(z);
		ProportionalScale(0.07f);
		this->progress->drawMode = 0;
		this->progress->flags &= ~1;
		this->progress->Draw(this->motion, this->frame);
		this->progress->entryList->ResetTextureTransform(0);
		PopMatrix();
	}
}

// Address: 0x00138620
// Status: matching
// Draws the labels of the page at depth z: the name of the kind of game, the choice below it, the stage
// (a little higher and smaller outside Japanese), the line of the players and the one of the buttons.
void CVersusModeSelect::DrawLabels(float z) {
	// Address: 0x0022D8FC
	// Symbol: ?kindLabels@?1??DrawLabels@CVersusModeSelect@@QAEXM@Z@4PAPADA
	// Two per language, by the kind of game
	static char * kindLabels[11] = {
		"\221\316\220\355\202\267\202\351",
		"\227\373\217K\202\267\202\351",
		"Battle mode",
		"Practice mode",
		"Battle mode(Fr)",
		"Plactice mode(Fr)",
		"Battle mode(Gr)",
		"Plactice mode(Gr)",
		"Battle mode(Esp)",
		"Plactice mode(Esp)",
		0
	};
	// Address: 0x0022D898
	// Symbol: ?choiceLabels@?1??DrawLabels@CVersusModeSelect@@QAEXM@Z@4PAPADA
	// Five per language, by the second choice
	static char * choiceLabels[25] = {
		"\203_\203b\203V\203\205",
		"\203f\203X\203{\203E\203\213",
		"\203t\203\211\203b\203O",
		"\203o\203g\203\213\203O\203\211\203t\203B\203e\203B",
		"\203e\203C\203\213\203g\203D\203m\201[\203Y",
		"City Rush",
		"Ball Hog",
		"Flag",
		"Graffiti Wars",
		"Tagger's Tag",
		"City Rush(Fr)",
		"Ball Hog(Fr)",
		"Flag(Fr)",
		"Graffiti Wars(Fr)",
		"Tagger's Tag(Fr)",
		"City Rush(Gr)",
		"Ball Hog(Gr)",
		"Flag(Gr)",
		"Graffiti Wars(Gr)",
		"Tagger's Tag(Gr)",
		"City Rush(Esp)",
		"Ball Hog(Esp)",
		"Flag(Esp)",
		"Graffiti Wars(Esp)",
		"Tagger's Tag(Esp)"
	};
	// Address: 0x0022D7E0
	// Symbol: ?stageLabels@?1??DrawLabels@CVersusModeSelect@@QAEXM@Z@4PAPADA
	// Nine per language, by the entry
	static char * stageLabels[46] = {
		"\203V\203\207\203E\203\217\203p\201[\203N",
		"\203\211\203f\203\223\203p\201[\203N",
		"\203c\203d\203\211\203p\201[\203N",
		"\226\234\224\216\203X\203^\203W\203A\203\200\227\\\222\350\222n",
		"\221\346\202Q\203X\203^\203W\203A\203\200",
		"\203g\201[\203L\203\207\201[\222n\211\272\211\272\220\205\216{\220\335\222\262\220\256\213\346",
		"\203`\203\205\203E\203I\203E\212X",
		"\203g\201[\203L\203\207\201[\222n\211\272\211\272\220\205\216{\220\335\215\305\220[\225\224",
		"\215\221\223\271\203[\203\215\215\206",
		"Showa Park",
		"Raden Park",
		"Tsuzura Park",
		"The future site of$n    Rokkaku Expo Stadium",
		"Secondary Stadium of$n          Rokkaku Expo",
		"Tokyo Underground Sewage$n    Facility Regulatory District",
		"Chuo street",
		"The bottom point of$n         Sewage Facility",
		"Highway Zero",
		"Showa Park",
		"Raden Park",
		"Tsuzura Park",
		"The future site of$n    Rokkaku Expo Stadium",
		"Secondary Stadium of$n          Rokkaku Expo",
		"Tokyo Underground Sewage$n    Facility Regulatory District",
		"Chuo street",
		"The bottom point of$n         Sewage Facility",
		"Highway Zero",
		"Showa Park",
		"Raden Park",
		"Tsuzura Park",
		"The future site of$n    Rokkaku Expo Stadium",
		"Secondary Stadium of$n          Rokkaku Expo",
		"Tokyo Underground Sewage$n    Facility Regulatory District",
		"Chuo street",
		"The bottom point of$n         Sewage Facility",
		"Highway Zero",
		"Showa Park",
		"Raden Park",
		"Tsuzura Park",
		"The future site of$n    Rokkaku Expo Stadium",
		"Secondary Stadium of$n          Rokkaku Expo",
		"Tokyo Underground Sewage$n    Facility Regulatory District",
		"Chuo street",
		"The bottom point of$n         Sewage Facility",
		"Highway Zero",
		0
	};
	// Address: 0x0022D7B4
	// Symbol: ?playerCountLabels@?1??DrawLabels@CVersusModeSelect@@QAEXM@Z@4PAPADA
	// Two per language, the second used
	static char * playerCountLabels[11] = {
		"\202Q\220l\202\334\202\305\221\316\220\355\211\302\224\\",
		"\202Q\220l\221\316\220\355\220\352\227p",
		"One or Two Players",
		"2P Only",
		"One or Two Players(Fr)",
		"2P Only(Fr)",
		"One or Two Players(Gr)",
		"2P Only(Gr)",
		"One or Two Players(Esp)",
		"2P Only(Esp)",
		NULL
	};
	// Address: 0x0022D7A0
	// Symbol: ?backLabels@?1??DrawLabels@CVersusModeSelect@@QAEXM@Z@4PAPADA
	// One per language
	static char * backLabels[5] = {
		"\203\202\203h\203\213",
		"Back",
		"Back(Fr)",
		"Back(Gr)",
		"Back(Esp)"
	};
	drawTextEx(70.0f, 113.0f, z, 0xFFFF0000, 0.8f, 0.8f, kindLabels[this->kind + g_Language.Get() * 2]);
	if (this->mode >= 1) {
		drawTextEx(70.0f, 215.0f, z, 0xFFFF0000, 0.8f, 0.8f, choiceLabels[g_Language.Get() * 5 + this->choice]);
	}
	if (this->mode >= 2) {
		float y = 0.0f;
		float scale = 0.8f;
		if (g_Language.Get() != eLANGUAGE_JA) {
			y = -20.0f;
			scale = 0.7f;
		}
		drawTextEx(292.0f, y + 233.0f, z, 0xFF000000, scale, scale, stageLabels[g_Language.Get() * 9 + this->stage]);
		if (this->kind != 1 && this->stage >= 6) {
			drawTextEx(70.0f, 316.0f, z, 0xFFFFFFFF, 0.8f, 0.8f, playerCountLabels[g_Language.Get() * 2 + 1]);
		}
	}
	drawTextEx(495.0f, 405.0f, z, 0xFFFFFFFF, 1.0f, 1.0f, backLabels[g_Language.Get()]);
}

// Address: 0x001387A0
// Status: matching
// Plain unsigned counters and indices: with int counters VC7 replaces the row test by a compare of the point
// pointer, and with walking pointers it hoists a zero into ebp.
// Draws the 4 by 4 outlines of the first kind of game (the stage list, below the sixth entry): one line
// of 28 by 15 from each point of gridCorners, black for a player who joined and teal for one who has not.
void CVersusModeSelect::DrawStageGrid(float z) {
	// Address: 0x0022D928
	// Symbol: ?gridCorners@?1??DrawStageGrid@CVersusModeSelect@@QAEXM@Z@4PAUVsModePoint@@A
	// The corners of the 16 grid cells
	static VsModePoint gridCorners[16] = {
		{ 75.0f, 365.0f },
		{ 169.0f, 365.0f },
		{ 263.0f, 365.0f },
		{ 357.0f, 365.0f },
		{ 116.0f, 365.0f },
		{ 210.0f, 365.0f },
		{ 263.0f, 406.0f },
		{ 357.0f, 406.0f },
		{ 75.0f, 406.0f },
		{ 169.0f, 406.0f },
		{ 304.0f, 365.0f },
		{ 398.0f, 406.0f },
		{ 116.0f, 406.0f },
		{ 210.0f, 406.0f },
		{ 304.0f, 406.0f },
		{ 398.0f, 365.0f }
	};
	if (this->kind == 0 && this->stage < 6) {
		for (UINT row = 0; row < 4; row++) {
			D3DCOLOR colour = 0xFF008080;
			if (this->players[row] != 0) {
				colour = 0xFF000000;
			}
			for (UINT column = 0; column < 4; column++) {
				if (this->quads[8 + row * 4 + column]->BeginBatch() >= 0) {
					if (g_texIndexPerStage[0] != -1) {
						g_texIndexPerStage[0] = -1;
						g_pMGameGLInterface->setTextureByIndex(0, -1);
					}
					MenuVertex v[2];
					v[0].x = gridCorners[row * 4 + column].x;
					v[0].y = gridCorners[row * 4 + column].y;
					v[1].x = gridCorners[row * 4 + column].x + 28.0f;
					v[1].y = gridCorners[row * 4 + column].y + 15.0f;
					v[0].v = v[0].u = 0.0f;
					v[1].v = v[1].u = 0.0f;
					v[0].specular_MAYBE = v[1].specular_MAYBE = 0;
					v[0].colour = v[1].colour = colour;
					this->quads[8 + row * 4 + column]->SetScale(z, -0.1f);
					this->quads[8 + row * 4 + column]->WriteQuad(v, TRUE);
					this->quads[8 + row * 4 + column]->EndBatch();
				}
				this->quads[8 + row * 4 + column]->DrawQuads(1);
			}
		}
	}
}

// Address: 0x001388F0
// Status: matching
// The first index is assigned in both branches; the order of the remaining array stores
// preserves the original register allocation and the shared constant stores.
// Draws the numbers of the players next to their choices (for the stage list from the sixth entry, or
// the other kinds): six little pictures of 29 by 21 taken from the number strip of the garage file
// (1, 1, 2), one for each of the values a[]: the first player's pick, the second's, and four more
// (-1 when not shown) set by the second choice.
void CVersusModeSelect::DrawPlayerNumbers(float z) {
	// Address: 0x0022D9A8
	// Symbol: ?numberPositions@?1??DrawPlayerNumbers@CVersusModeSelect@@QAEXM@Z@4PAUVsModePoint@@A
	// The positions of the six number pictures
	static VsModePoint numberPositions[6] = {
		{ 96.0f, 362.0f },
		{ 96.0f, 403.0f },
		{ 169.0f, 362.0f },
		{ 210.0f, 362.0f },
		{ 169.0f, 403.0f },
		{ 210.0f, 403.0f }
	};
	if (this->kind != 0 || this->stage >= 6) {
		UINT a[6];
		a[5] = a[4] = a[3] = a[2] = -1;
		if (this->choice == 0) {
			a[0] = this->firstPlayer;
			a[1] = this->secondPlayer;
		} else {
			a[0] = this->firstPlayer;
			a[1] = 4;
			a[2] = a[0];
			a[3] = this->secondPlayer;
			a[5] = a[4] = 4;
		}
		for (UINT i = 0; i < 6; i++) {
			UINT number = a[i];
			if (number != -1) {
				if (this->quads[24 + i]->BeginBatch() >= 0) {
					int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 2));
					if (g_texIndexPerStage[0] != texIndex) {
						g_texIndexPerStage[0] = texIndex;
						g_pMGameGLInterface->setTextureByIndex(0, texIndex);
					}
					MenuVertex v[4];
					v[0].x = v[2].x = numberPositions[i].x;
					v[0].y = v[1].y = numberPositions[i].y;
					v[1].x = v[3].x = numberPositions[i].x + 29.0f;
					v[2].y = v[3].y = numberPositions[i].y + 21.0f;
					v[0].u = v[2].u = (float)number * 0.029296875f + 0.626953125f;
					v[0].v = v[1].v = 0.001953125f;
					v[2].v = v[3].v = 0.0234375f;
					v[1].u = v[3].u = (float)number * 0.029296875f + 0.65625f;
					v[0].colour = v[1].colour = v[2].colour = v[3].colour = 0xFFFFFFFF;
					v[0].specular_MAYBE = v[1].specular_MAYBE = v[2].specular_MAYBE = v[3].specular_MAYBE = 0;
					this->quads[24 + i]->SetScale(z, -0.1f);
					this->quads[24 + i]->WriteQuad(v, FALSE);
					this->quads[24 + i]->EndBatch();
				}
				this->quads[24 + i]->DrawQuads(1);
			}
		}
	}
}

// Address: 0x00138AF0
// Status: matching
// Draws the backdrop over the whole screen: the picture of the garage file (1, 1, 3) for the stage list
// and (1, 1, 2) for the other pages, the bottom half of it for the first.
void CVersusModeSelect::DrawBackdrop(float z) {
	if (this->quads[0]->BeginBatch() >= 0) {
		int texIndex;
		float range[4];
		if (this->kind == 0 && this->stage < 6) {
			texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));
			range[1] = 0.4658203125f;
			range[3] = 0.9345703125f;
		} else {
			texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 2));
			range[1] = 0.0f;
			range[3] = 0.46875f;
		}
		if (g_texIndexPerStage[0] != texIndex) {
			g_texIndexPerStage[0] = texIndex;
			g_pMGameGLInterface->setTextureByIndex(0, texIndex);
		}
		MenuVertex v[4];
		v[0].x = v[2].x = 0.0f;
		v[0].y = v[1].y = 0.0f;
		v[1].x = v[3].x = 640.0f;
		v[2].y = v[3].y = 480.0f;
		v[0].u = v[2].u = 0.0f;
		v[0].v = v[1].v = range[1];
		v[1].u = v[3].u = 0.625f;
		v[2].v = v[3].v = range[3];
		v[0].colour = v[1].colour = v[2].colour = v[3].colour = 0xFFFFFFFF;
		v[0].specular_MAYBE = v[1].specular_MAYBE = v[2].specular_MAYBE = v[3].specular_MAYBE = 0;
		this->quads[0]->SetScale(z, -0.1f);
		this->quads[0]->WriteQuad(v, FALSE);
		this->quads[0]->EndBatch();
	}
	this->quads[0]->DrawQuads(1);
}

// Address: 0x00138C80
// Status: matching
// Quality: stand-in (the buttons and their quads are walked with two pointers and a countdown, and a goto skips to their step)
// Draws the outline of each of the 28 buttons that is lit (look 1 in the pulse colour, 2 in red, 6 in
// teal): a line from the top left to the bottom right corner, in the quad of the button (30 on).
void CVersusModeSelect::DrawButtonOutlines(float z) {
	CQuadBatch ** quad = &this->quads[30];
	VsModeButton * rect = this->rects;
	for (int i = 0x1C; i != 0; i--) {
		D3DCOLOR colour;
		switch (rect->look) {
		case 6:
			colour = 0xFF006464;
			break;
		case 2:
			colour = 0xFF640000;
			break;
		case 1:
			colour = (((0xFFFFFF00 | this->colour[1]) << 8 | this->colour[2]) << 8) | this->colour[3];
			break;
		default:
			goto next;
		}
		if ((*quad)->BeginBatch() >= 0) {
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			MenuVertex v[2];
			v[0].x = (float)rect->x0;
			v[0].y = (float)rect->y0;
			v[1].x = (float)rect->x1;
			v[1].y = (float)rect->y1;
			v[0].v = v[0].u = 0.0f;
			v[1].v = v[1].u = 0.0f;
			v[0].colour = v[1].colour = colour;
			v[0].specular_MAYBE = v[1].specular_MAYBE = 0;
			(*quad)->SetScale(z, -0.1f);
			(*quad)->WriteQuad(v, TRUE);
			(*quad)->EndBatch();
		}
		(*quad)->DrawQuads(1);
next:
		quad++;
		rect++;
	}
}

// Address: 0x00138DC0
// Status: matching
// Quality: stand-in (the buttons and their quads are walked with two pointers and a countdown, and a goto skips to their step)
// Draws the buttons that are greyed out or shaded (looks 3, 4 and 5): a rectangle taken in by 2 on each
// side for the looks 4 and 5, in teal (3), black with some alpha (4) or teal with some alpha (5).
void CVersusModeSelect::DrawButtonShades(float z) {
	CQuadBatch ** quad = &this->quads[30];
	VsModeButton * rect = this->rects;
	for (int i = 0x1C; i != 0; i--) {
		D3DCOLOR colour;
		float inset;
		switch (rect->look) {
		case 5:
			colour = 0xC0006464;
			inset = 2.0f;
			break;
		case 4:
			colour = 0xA0000000;
			inset = 2.0f;
			break;
		case 3:
			colour = 0xFF006464;
			inset = 0.0f;
			break;
		default:
			goto next;
		}
		if ((*quad)->BeginBatch() >= 0) {
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			MenuVertex v[2];
			v[0].x = (float)rect->x0 + inset;
			v[0].y = (float)rect->y0 + inset;
			v[1].x = (float)rect->x1 - inset;
			v[1].y = (float)rect->y1 - inset;
			v[0].v = v[0].u = 0.0f;
			v[1].v = v[1].u = 0.0f;
			v[0].colour = v[1].colour = colour;
			v[0].specular_MAYBE = v[1].specular_MAYBE = 0;
			(*quad)->SetScale(z, -0.1f);
			(*quad)->WriteQuad(v, TRUE);
			(*quad)->EndBatch();
		}
		(*quad)->DrawQuads(1);
next:
		quad++;
		rect++;
	}
}

// Address: 0x00138F00
// Status: matching
// Draws the picture of the stage under the cursor (the third row) on the right, from the strip of the
// garage file (1, 1, 2): a fade between the entry that was selected (fadeFromStage) and the new one
// (stage) is kept in fadeAlpha (alpha, 8 a frame, up to 0xF8) and fadingOut (1 while fading out).
// Before the third row is reached (mode below 2) the state is reset. The pictures are in a grid of three
// columns; the picture is 14 higher outside Japanese.
void CVersusModeSelect::DrawStagePicture(float z) {
	if (this->mode >= 2) {
		if (this->fadingOut != 0) {
			if (this->fadeAlpha > 8) {
				this->fadeAlpha -= 8;
			} else {
				this->fadingOut = 0;
				this->fadeFromStage = this->stage;
			}
		} else if (this->fadeAlpha < 0xF8) {
			this->fadeAlpha += 8;
		} else {
			this->fadeFromStage = this->stage;
		}
		if (this->lastStage == -1) {
			this->fadeFromStage = this->stage;
		} else if (this->fadingOut == 0 && this->stage != this->lastStage) {
			this->fadingOut = 1;
			this->fadeFromStage = this->lastStage;
		}
		this->lastStage = this->stage;
		if (this->quads[2]->BeginBatch() >= 0) {
			int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 2));
			if (g_texIndexPerStage[0] != texIndex) {
				g_texIndexPerStage[0] = texIndex;
				g_pMGameGLInterface->setTextureByIndex(0, texIndex);
			}
			float shift = 0.0f;
			if (g_Language.Get() != eLANGUAGE_JA) {
				shift = -14.0f;
			}
			MenuVertex v[4];
			v[0].x = v[2].x = 292.0f;
			v[0].y = v[1].y = 70.0f + shift;
			v[1].x = v[3].x = 558.0f;
			v[2].y = v[3].y = shift + 222.0f;
			ldiv_t cell = ldiv(this->fadeFromStage, 3);
			v[0].u = v[2].u = (float)cell.rem * 0.259765625f;
			v[0].colour = v[1].colour = v[2].colour = v[3].colour = (this->fadeAlpha << 24) | 0xFFFFFF;
			v[0].specular_MAYBE = v[1].specular_MAYBE = v[2].specular_MAYBE = v[3].specular_MAYBE = 0;
			v[0].v = v[1].v = (float)cell.quot * 0.1484375f + 0.470703125f;
			v[1].u = v[3].u = (float)cell.rem * 0.259765625f + 0.259765625f;
			v[2].v = v[3].v = (float)cell.quot * 0.1484375f + 0.619140625f;
			this->quads[2]->SetScale(z, -0.1f);
			this->quads[2]->WriteQuad(v, FALSE);
			this->quads[2]->EndBatch();
		}
		this->quads[2]->DrawQuads(1);
	} else {
		this->lastStage = -1;
		this->fadeFromStage = -1;
		this->fadeAlpha = 7;
		this->fadingOut = 0;
	}
}

// Address: 0x00139150
// Status: matching
// Draws the five rules below the rows that have not been reached yet (from the one of the current mode
// on, none in mode 4): a line from (x0, y0) to (x1, y1) of ruleLines, in grey with some alpha.
void CVersusModeSelect::DrawRules(float z) {
	// Address: 0x0022D9D8
	// Symbol: ?ruleLines@?1??DrawRules@CVersusModeSelect@@QAEXM@Z@4PAUVsModeLine@@A
	// The rules below the rows
	static VsModeLine ruleLines[5] = {
		{ 62.0f, 149.0f, 256.0f, 241.0f },
		{ 266.0f, 48.0f, 582.0f, 343.0f },
		{ 62.0f, 251.0f, 256.0f, 343.0f },
		{ 62.0f, 353.0f, 438.0f, 434.0f },
		{ 438.0f, 353.0f, 582.0f, 395.0f }
	};
	if (this->mode != 4) {
		for (UINT i = 0; i < 5; i++) {
			if (i >= this->mode) {
				if (this->quads[3 + i]->BeginBatch() >= 0) {
					if (g_texIndexPerStage[0] != -1) {
						g_texIndexPerStage[0] = -1;
						g_pMGameGLInterface->setTextureByIndex(0, -1);
					}
					MenuVertex v[2];
					v[0].x = ruleLines[i].x0;
					v[0].y = ruleLines[i].y0;
					v[1].x = ruleLines[i].x1;
					v[1].y = ruleLines[i].y1;
					v[0].v = v[0].u = 0.0f;
					v[1].v = v[1].u = 0.0f;
					v[0].specular_MAYBE = v[1].specular_MAYBE = 0;
					v[0].colour = v[1].colour = 0x96000000;
					this->quads[3 + i]->WriteQuad(v, TRUE);
					this->quads[3 + i]->EndBatch();
				}
				this->quads[3 + i]->SetScale(z, -0.1f);
				this->quads[3 + i]->DrawQuads(1);
			}
		}
	}
}

// Address: 0x00139260
// Status: matching
// Draws the notice of state 10 (a pad was taken out): the frame (the same picture and place as the Roboy
// menu's) and the lines of noticeLines that belong to the current language, 24 apart.
void CVersusModeSelect::DrawPadNotice(float z) {
	// Address: 0x0022DA28
	// Symbol: ?noticeLines@?1??DrawPadNotice@CVersusModeSelect@@QAEXM@Z@4PAUVsModeLabel@@A
	// The lines of the notice, each with its language; ends with -1
	static VsModeLabel noticeLines[9] = {
		{ 0, "\203R\203\223\203g\203\215\201[\203\211\202\360\220\332\221\261\202\265\222\274\202\265\202\304\202\255\202\276\202\263\202\242\201B" },
		{ 1, "Please reconnect the controller." },
		{ 2, "No Pad Connect.(Fr)" },
		{ 2, "Connect Pad.(Fr)" },
		{ 3, "No Pad Connect.(Gr)" },
		{ 3, "Connect Pad.(Gr)" },
		{ 4, "No Pad Connect.(Esp)" },
		{ 4, "Connect Pad.(Esp)" },
		{ -1, 0 }
	};
	if (this->state == 10) {
		if (this->quads[1]->BeginBatch() >= 0) {
			int texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_GARAGE, 1, 1, 3));
			if (g_texIndexPerStage[0] != texIndex) {
				g_texIndexPerStage[0] = texIndex;
				g_pMGameGLInterface->setTextureByIndex(0, texIndex);
			}
			MenuVertex v[4];
			v[0].x = v[2].x = 145.0f;
			v[0].y = v[1].y = 140.0f;
			v[1].x = v[3].x = 495.0f;
			v[2].y = v[3].y = 340.0f;
			v[0].u = v[2].u = 0.642578125f;
			v[0].v = v[1].v = 0.015625f;
			v[1].u = v[3].u = 0.9853515625f;
			v[2].v = v[3].v = 0.2119140625f;
			v[0].colour = v[1].colour = v[2].colour = v[3].colour = 0xFFFFFFFF;
			v[0].specular_MAYBE = v[1].specular_MAYBE = v[2].specular_MAYBE = v[3].specular_MAYBE = 0;
			this->quads[1]->SetScale(z, -0.1f);
			this->quads[1]->WriteQuad(v, FALSE);
			this->quads[1]->EndBatch();
		}
		this->quads[1]->DrawQuads(1);
		UINT row = 0;
		for (int i = 0; noticeLines[i].language != -1; i++) {
			if (noticeLines[i].language == g_Language.Get()) {
				drawTextEx(160.0f, (float)row + 155.0f, z, 0xFF000000, 0.7f, 0.8f, noticeLines[i].text);
				row += 0x18;
			}
		}
	}
}

// Address: 0x00139430
// Status: matching
// The four connection flags are a loop (VC7 unrolls it completely); written out as four statements the
// store of the last flag moves first.
// Reads which of the four pads are connected and how many (padCount). Returns 1 when there are fewer
// than at the last call (the count is kept in g_lastPadCount), after sending the page to state 10 (a
// pad is missing) when none is left.
int CVersusModeSelect::ReadPads() {
	int result = 0;
	DWORD * pad = this->pads;
	DWORD devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
	for (int i = 0; i < 4; i++) {
		pad[i] = devices & (1 << i);
	}
	this->padCount = 0;
	if (pad[0] != 0) {
		this->padCount = 1;
	}
	if (pad[1] != 0) {
		this->padCount++;
	}
	if (pad[2] != 0) {
		this->padCount++;
	}
	if (pad[3] != 0) {
		this->padCount++;
	}
	UINT count = this->padCount;
	if (count < g_lastPadCount) {
		if (count == 0) {
			this->state = 10;
			this->padWaitKind_MAYBE = 0;
		}
		result = 1;
	}
	g_lastPadCount = count;
	return result;
}

// Address: 0x001394F0
// Status: matching
// Advances the pulse (0..1, bounces at both ends) and derives the highlight colour bytes from it
// (the same as AdvancePulse of the Roboy menu).
void CVersusModeSelect::StepModePulse() {
	this->pulse += this->pulseRate * (1.0f / 30.0f);
	if (this->pulseRate > 0.0f) {
		if (this->pulse >= 1.0f) {
			this->pulse = 1.0f;
			this->pulseRate = this->pulseRate * -1.0f;
		}
	} else if (this->pulse <= 0.0f) {
		this->pulse = 0.0f;
		this->pulseRate = this->pulseRate * -1.0f;
	}
	this->colour[1] = (BYTE)(rint(this->pulse * 110.0f) + 50.0f);
	this->colour[2] = (BYTE)(rint(this->pulse * -50.0f) + 50.0f);
	this->colour[3] = (BYTE)(rint(this->pulse * -50.0f) + 50.0f);
}

// Address: 0x001395F0
// Status: matching
// Quality: stand-in (the four start globals are set again in a default case that returns, for the registers)
// Hands the choices to the versus game through the globals: 0x1B6 the entry of choiceGlobals for the
// choice 0x50, 0x1B5 the kind, 0x1B9 the number of players (kind 1: 2 or 3, else the count 0x58), 0x1B7
// the row of g_vsModeGames that holds these choices (from 1), 0x1B8 the count, 0x1BA the set of
// cursorSets (by the kind and 0x5C). The player slots of the four pads go to 0x1BC-0x1BF (-1 for a
// pad that did not join, else 1, 2, ... in order; kind 1 gives the first free pads 0), the chapter flags
// of the pads that did join are written (the first of the pad's 9, and the one padFlagOffsets gives for
// the set) and the pads that start in the game go to 0x1C0-0x1C3.
// A team setting outside the four known ones hands the empty starts over from the switch itself and returns:
// the compiler joins that copy of the calls with the one behind the if, but it counts as written, which is what
// keeps all four starts in registers through the loops.
void CVersusModeSelect::SetGameGlobals() {
	// Address: 0x0022DAF8
	// Symbol: ?choiceGlobals@?1??SetGameGlobals@CVersusModeSelect@@QAEXXZ@4PAKA
	// By the choice 0x50
	// Layout: stand-in (the table runs on over the words of the string "MARK:adxt_obj" that follows it)
	static DWORD choiceGlobals[10] = { 0, 1, 2, 3, 4, 1, 0x4b52414d, 0x7864613a, 0x626f5f74, 0x6a };
	// Address: 0x0022DAE0
	// Symbol: ?cursorSets@?1??SetGameGlobals@CVersusModeSelect@@QAEXXZ@4PAKA
	// By the kind * 4 + 0x5C
	static DWORD cursorSets[6] = { 0, 1, 2, 3, 5, 6 };
	// Address: 0x0022DA70
	// Symbol: ?padFlagOffsets@?1??SetGameGlobals@CVersusModeSelect@@QAEXXZ@4PAKA
	// By the pad + set * 4
	static DWORD padFlagOffsets[28] = { 0, 1, 2, 3, 0, 0, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	g_lpActMan->SetGlobal((eGLOBAL)0x1B6, choiceGlobals[this->choice]);
	g_lpActMan->SetGlobal((eGLOBAL)0x1B5, this->kind);
	int row = 0;
	DWORD count;
	if (this->kind == 1) {
		int number = 1;
		if (this->choice == 1 && this->cursor == 1) {
			number = 2;
		}
		count = number + 1;
	} else {
		count = this->playerCount;
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1B9, count);
	while (g_vsModeGames[row].choice != this->choice || g_vsModeGames[row].kind != this->kind ||
		g_vsModeGames[row].stage != this->stage || g_vsModeGames[row].count != this->playerCount) {
		row++;
		if (row == 0x6F) {
			row = 0xD;
		}
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1B7, row + 1);
	g_lpActMan->SetGlobal((eGLOBAL)0x1B8, this->playerCount);
	DWORD set = cursorSets[this->cursor + this->kind * 4];
	g_lpActMan->SetGlobal((eGLOBAL)0x1BA, set);
	int slots[4];
	DWORD next = 1;
	for (UINT i = 0; i < 4; i++) {
		if (this->players[i] == 0) {
			slots[i] = -1;
		} else {
			slots[i] = next;
			next++;
		}
	}
	if (this->kind == 1) {
		UINT wanted = 1;
		if (this->choice == 1 && this->cursor == 1) {
			wanted = 2;
		}
		UINT given = 0;
		for (UINT i = 0; i < 4; i++) {
			if (given < wanted && slots[i] == -1) {
				slots[i] = 0;
				given++;
			}
		}
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1BC, slots[0]);
	g_lpActMan->SetGlobal((eGLOBAL)0x1BD, slots[1]);
	g_lpActMan->SetGlobal((eGLOBAL)0x1BE, slots[2]);
	g_lpActMan->SetGlobal((eGLOBAL)0x1BF, slots[3]);
	for (int i = 0, base = 0; base < 0x24; i++) {
		for (int j = 0; j < 4; j++) {
			g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_CHAPTER, j + i * 8, 0);
			g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_CHAPTER, j + 4 + i * 8, 0);
		}
		if (slots[i] > 0) {
			g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_CHAPTER, base, 1);
			g_SaveData.WriteStateFlagUnpacked(eFLAGLIST_CHAPTER, padFlagOffsets[i + set * 4] + 4 + i * 8, 1);
		}
		base += 9;
	}
	DWORD start[4];
	memset(start, 0, sizeof(start));
	if (this->kind == 0) {
		switch (this->cursor) {
		case 0:
			for (UINT i = 0; i < 4; i++) {
				if (slots[i] != -1) {
					start[i] = 1;
				}
			}
			break;
		case 1:
			if (slots[0] == -1) {
				start[1] = 1;
				start[2] = 1;
			} else {
				start[0] = 1;
				if (slots[2] == -1) {
					start[3] = 1;
				} else {
					start[2] = 1;
				}
			}
			break;
		case 2:
			if (slots[0] == -1) {
				start[1] = 1;
				start[2] = 1;
			} else {
				start[0] = 1;
				if (slots[1] == -1) {
					start[3] = 1;
				} else {
					start[1] = 1;
				}
			}
			break;
		case 3:
			if (slots[0] == -1) {
				start[1] = 1;
				start[3] = 1;
			} else {
				start[0] = 1;
				if (slots[1] == -1) {
					start[2] = 1;
				} else {
					start[1] = 1;
				}
			}
			break;
		default:
			g_lpActMan->SetGlobal((eGLOBAL)0x1C0, start[0]);
			g_lpActMan->SetGlobal((eGLOBAL)0x1C1, start[1]);
			g_lpActMan->SetGlobal((eGLOBAL)0x1C2, start[2]);
			g_lpActMan->SetGlobal((eGLOBAL)0x1C3, start[3]);
			return;
		}
	} else {
		for (UINT i = 0; i < 4; i++) {
			if (slots[i] == 1) {
				start[i] = 1;
			}
		}
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1C0, start[0]);
	g_lpActMan->SetGlobal((eGLOBAL)0x1C1, start[1]);
	g_lpActMan->SetGlobal((eGLOBAL)0x1C2, start[2]);
	g_lpActMan->SetGlobal((eGLOBAL)0x1C3, start[3]);
}

// Address: 0x00139B30
// Status: matching
// CVersusModeSelect::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0022CEE0
VsModeGame g_vsModeGames[0x6F] = {
	{ 0, 0, 3, 2, 0 },
	{ 0, 0, 3, 3, 0 },
	{ 0, 0, 3, 4, 0 },
	{ 0, 0, 4, 2, 0 },
	{ 0, 0, 4, 3, 0 },
	{ 0, 0, 4, 4, 0 },
	{ 0, 0, 5, 2, 0 },
	{ 0, 0, 5, 3, 0 },
	{ 0, 0, 5, 4, 0 },
	{ 0, 0, 6, 2, 0 },
	{ 0, 0, 7, 2, 0 },
	{ 0, 0, 8, 2, 0 },
	{ 0, 1, 3, 1, 0 },
	{ 0, 1, 4, 1, 0 },
	{ 0, 1, 5, 1, 0 },
	{ 0, 1, 6, 1, 0 },
	{ 0, 1, 7, 1, 0 },
	{ 0, 1, 8, 1, 0 },
	{ 1, 0, 3, 2, 0 },
	{ 1, 0, 3, 3, 0 },
	{ 1, 0, 3, 3, 1 },
	{ 1, 0, 3, 4, 0 },
	{ 1, 0, 3, 4, 1 },
	{ 1, 0, 4, 2, 0 },
	{ 1, 0, 4, 3, 0 },
	{ 1, 0, 4, 3, 1 },
	{ 1, 0, 4, 4, 0 },
	{ 1, 0, 4, 4, 1 },
	{ 1, 0, 5, 2, 0 },
	{ 1, 0, 5, 3, 0 },
	{ 1, 0, 5, 3, 1 },
	{ 1, 0, 5, 4, 0 },
	{ 1, 0, 5, 4, 1 },
	{ 1, 1, 3, 1, 0 },
	{ 1, 1, 3, 2, 0 },
	{ 1, 1, 4, 1, 0 },
	{ 1, 1, 4, 2, 0 },
	{ 1, 1, 5, 1, 0 },
	{ 1, 1, 5, 2, 0 },
	{ 2, 0, 0, 2, 0 },
	{ 2, 0, 0, 3, 0 },
	{ 2, 0, 0, 3, 1 },
	{ 2, 0, 0, 4, 0 },
	{ 2, 0, 0, 4, 1 },
	{ 2, 0, 1, 2, 0 },
	{ 2, 0, 1, 3, 0 },
	{ 2, 0, 1, 3, 1 },
	{ 2, 0, 1, 4, 0 },
	{ 2, 0, 1, 4, 1 },
	{ 2, 0, 2, 2, 0 },
	{ 2, 0, 2, 3, 0 },
	{ 2, 0, 2, 3, 1 },
	{ 2, 0, 2, 4, 0 },
	{ 2, 0, 2, 4, 1 },
	{ 2, 1, 0, 1, 0 },
	{ 2, 1, 1, 1, 0 },
	{ 2, 1, 2, 1, 0 },
	{ 3, 0, 0, 2, 0 },
	{ 3, 0, 0, 3, 0 },
	{ 3, 0, 0, 3, 1 },
	{ 3, 0, 0, 4, 0 },
	{ 3, 0, 0, 4, 1 },
	{ 3, 0, 1, 2, 0 },
	{ 3, 0, 1, 3, 0 },
	{ 3, 0, 1, 3, 1 },
	{ 3, 0, 1, 4, 0 },
	{ 3, 0, 1, 4, 1 },
	{ 3, 0, 2, 2, 0 },
	{ 3, 0, 2, 3, 0 },
	{ 3, 0, 2, 3, 1 },
	{ 3, 0, 2, 4, 0 },
	{ 3, 0, 2, 4, 1 },
	{ 3, 1, 0, 1, 0 },
	{ 3, 1, 1, 1, 0 },
	{ 3, 1, 2, 1, 0 },
	{ 4, 0, 3, 2, 0 },
	{ 4, 0, 3, 3, 0 },
	{ 4, 0, 3, 3, 1 },
	{ 4, 0, 3, 4, 0 },
	{ 4, 0, 3, 4, 1 },
	{ 4, 0, 4, 2, 0 },
	{ 4, 0, 4, 3, 0 },
	{ 4, 0, 4, 3, 1 },
	{ 4, 0, 4, 4, 0 },
	{ 4, 0, 4, 4, 1 },
	{ 4, 0, 5, 2, 0 },
	{ 4, 0, 5, 3, 0 },
	{ 4, 0, 5, 3, 1 },
	{ 4, 0, 5, 4, 0 },
	{ 4, 0, 5, 4, 1 },
	{ 4, 0, 0, 2, 0 },
	{ 4, 0, 0, 3, 0 },
	{ 4, 0, 0, 3, 1 },
	{ 4, 0, 0, 4, 0 },
	{ 4, 0, 0, 4, 1 },
	{ 4, 0, 1, 2, 0 },
	{ 4, 0, 1, 3, 0 },
	{ 4, 0, 1, 3, 1 },
	{ 4, 0, 1, 4, 0 },
	{ 4, 0, 1, 4, 1 },
	{ 4, 0, 2, 2, 0 },
	{ 4, 0, 2, 3, 0 },
	{ 4, 0, 2, 3, 1 },
	{ 4, 0, 2, 4, 0 },
	{ 4, 0, 2, 4, 1 },
	{ 4, 1, 3, 1, 0 },
	{ 4, 1, 4, 1, 0 },
	{ 4, 1, 5, 1, 0 },
	{ 4, 1, 0, 1, 0 },
	{ 4, 1, 1, 1, 0 },
	{ 4, 1, 2, 1, 0 }
};

// Address: 0x0025ED2C
UINT g_lastPadCount;

