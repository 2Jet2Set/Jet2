/* JSRF Decompilation: JSRF/ScreenBars.cpp
Object 0x000F74E0-0x000F7AED: the action CScreenBars (vtable 0x001CF338,
16 slots, 0x130 bytes; the exception handler 0x00189488 serves its
constructor and destructor), the bars that slide in from the top and the bottom
of the screen (a cut-scene border) and the functions that set it by its action
id 0x1164.

Evidence for the edges. The previous object, AnimatedSprite, ends with the
scalar deleting destructor 0x000F74C0 (0x000F74DD). 0x000F74E0 is the
destructor of the vtable 0x001CF338 (it stores the vtable, releases the COM
child and jumps to the base destructor), followed by Exec0Default (slot 1,
0x000F7540, jump table 0x000F7708), DrawListDefault (slot 3, 0x000F7720), the
helper 0x000F77F0 that places the bars, the four setters of the action
0x1164 (0x000F78C0-0x000F7920), the constructor 0x000F7990, the scalar deleting
destructor (slot 0, 0x000F7AD0, a COMDAT: it follows the code of the object,
which is how the compiler places it in the units where its position is known).
The next function, 0x000F7AF0, is regular code again: it makes the action
(exception handler 0x001894AB) and starts the next object (CSpriteChild). The
vtable is 0x001CF338-0x001CF377;
the constant 480.0f of the bars follows it at 0x001CF378. The slots 4 to 15
are the inline copies of the event passes (0x000AECC0, 0x000B3DE0) and the
base bodies (0x00011C90).
*/

#include "ScreenBars.hpp"

// Address: 0x000F7990
// Status: matching
CScreenBars::CScreenBars(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int target, float scale, UINT closeFlags) :
	CActBase(lpParent, ActID, ActFlag) {
	this->closeFlags = closeFlags;
	this->target = target;
	this->lastTarget = target;
	this->moveFrames = 1.0f;
	this->scale = scale;
	this->state = 0;
	this->spare_MAYBE = 0;
	this->child = NULL;
	this->alpha = 1.0f;
	if (((QuadBatchMaker *)g_drawFactory)->CreateChild(2, 0, &this->child) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->child = NULL;
	} else {
		for (int i = 0; i < 4; i++) {
			this->top[i].diffuse = 0xFF000000;
			this->top[i].specular = 0xFFFFFF;
			this->bottom[i].diffuse = 0xFF000000;
			this->bottom[i].specular = 0xFFFFFF;
		}
		this->SetBarVertices();
		if (this->child->BeginBatch() >= 0) {
			this->child->WriteQuad(&this->top[0], 0);
			this->child->WriteQuad(&this->bottom[0], 0);
			this->child->EndBatch();
		}
	}
}

// 0x000F7AD0 is the scalar deleting destructor (slot 0), a COMDAT that follows
// the object's code.

// Address: 0x000F74E0
// Status: matching
CScreenBars::~CScreenBars() {
	if (this->child != NULL) {
		this->child->Release();
		this->child = NULL;
	}
}

// Address: 0x000F7540
// Status: matching
// The bars slide: the state 0 starts, the state 1 waits for a new place
// (target) and works out the step, the state 2 moves the four inner
// vertices until they arrive, the state 3 deletes the action. The arrival
// test is the original's: the two skips (the step is negative and the bar is
// not yet at the limit, or the step is not and it is past it) jump over the
// arrival block, which the goto reproduces; a nested if with the block
// written twice is not merged by VC7.
void CScreenBars::Exec0Default() {
	switch (this->state) {
	case 0:
		this->state = 1;
		break;
	case 1:
		if (this->target != this->lastTarget) {
			this->state = 2;
			switch (this->target) {
			case 0:
				this->moveEnd = 0.0f;
				this->step = this->top[2].y / this->moveFrames;
				break;
			case 1:
				this->moveEnd = 100.0f;
				this->step = (this->top[2].y - 100.0f) / this->moveFrames;
				break;
			case 2:
				this->moveEnd = 240.0f;
				this->step = (this->top[2].y - 240.0f) / this->moveFrames;
				break;
			default:
				this->state = 1;
				this->lastTarget = this->target;
				break;
			}
		}
		break;
	case 2:
		this->top[2].y = this->top[2].y - this->step;
		this->top[3].y = this->top[3].y - this->step;
		this->bottom[0].y = this->step + this->bottom[0].y;
		this->bottom[1].y = this->step + this->bottom[1].y;
		if (this->step < 0.0f) {
			if (!(this->top[2].y >= this->moveEnd)) {
				goto moving;
			}
		} else if (!(this->top[2].y <= this->moveEnd)) {
			goto moving;
		}
		this->top[2].y = this->moveEnd;
		this->top[3].y = this->moveEnd;
		this->bottom[0].y = 480.0f - this->moveEnd;
		this->bottom[1].y = 480.0f - this->moveEnd;
		this->state = (this->closeFlags | 0x40000000) >> 30;
		this->lastTarget = this->target;
	moving:
		{
			DWORD alpha = (DWORD)rint(this->alpha * 255.0f) << 24;
			for (int i = 0; i < 4; i++) {
				this->top[i].diffuse = alpha;
				this->bottom[i].diffuse = alpha;
			}
		}
		break;
	case 3:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x000F7720
// Status: matching
void CScreenBars::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
	case 8:
		if (g_texIndexPerStage[1] != -1) {
			g_texIndexPerStage[1] = -1;
			g_pMGameGLInterface->setTextureByIndex(1, -1);
		}
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		this->child->SetScale(this->scale, 0);
		if (this->child->BeginBatch() >= 0) {
			this->child->WriteQuad(&this->top[0], 0);
			this->child->WriteQuad(&this->bottom[0], 0);
			this->child->EndBatch();
			this->child->DrawQuads(2);
		}
		break;
	case 7:
		this->m_fZ = this->scale;
		break;
	}
}

// Address: 0x000F77F0
// Status: matching
// Every case writes its own x stores: VC7 counts the uses of 640.0f before it merges the copies, so 640.0f takes edx and
// the place esi.
// Places the outer vertices and the inner ones for the place target
// (0: the bars are closed, 1 and 2: partly open; see Exec0Default).
void CScreenBars::SetBarVertices() {
	int place = this->target;
	this->top[0].x = 0.0f;
	this->top[0].y = 0.0f;
	this->top[1].x = 640.0f;
	this->top[1].y = 0.0f;
	this->bottom[2].x = 0.0f;
	this->bottom[2].y = 480.0f;
	this->bottom[3].x = 640.0f;
	this->bottom[3].y = 480.0f;
	switch (place) {
	case 2:
		this->top[2].y = 240.0f;
		this->top[3].y = 240.0f;
		this->bottom[0].y = 240.0f;
		this->bottom[1].y = 240.0f;
		this->top[2].x = 0.0f;
		this->bottom[0].x = 0.0f;
		this->top[3].x = 640.0f;
		this->bottom[1].x = 640.0f;
		return;
	case 1:
		this->top[2].y = 100.0f;
		this->top[3].y = 100.0f;
		this->top[2].x = 0.0f;
		this->bottom[0].x = 0.0f;
		this->bottom[0].y = 380.0f;
		this->bottom[1].y = 380.0f;
		this->top[3].x = 640.0f;
		this->bottom[1].x = 640.0f;
		return;
	case 0:
		this->top[2].y = 0.0f;
		this->top[3].y = 0.0f;
		this->bottom[0].y = 480.0f;
		this->bottom[1].y = 480.0f;
		this->top[2].x = 0.0f;
		this->bottom[0].x = 0.0f;
		this->top[3].x = 640.0f;
		this->bottom[1].x = 640.0f;
		return;
	default:
		return;
	}
}

#define BARS() ((CScreenBars *)g_lpActMan->GetAction((eACTID)0x1164))

// Address: 0x000F78C0
// Status: matching
// Sets where the bars should go.
void __cdecl SetBarsTarget(int target) {
	CScreenBars * bars = BARS();
	if (bars != NULL) {
		bars->target = target;
	}
}

// Address: 0x000F78E0
// Status: matching
// Sets how many frames the move takes.
void __cdecl SetBarsFrames(float frames) {
	CScreenBars * bars = BARS();
	if (bars != NULL) {
		bars->moveFrames = frames;
	}
}

// Address: 0x000F7900
// Status: matching
// Sets the alpha.
void __cdecl SetBarsAlpha(float alpha) {
	CScreenBars * bars = BARS();
	if (bars != NULL) {
		bars->alpha = alpha;
	}
}

// Address: 0x000F7920
// Status: matching
// Closes the bars in frames and has the action deleted when they are
// closed. The original looks the action up again for each of the three
// stores.
void __cdecl CloseBars(float frames) {
	if (BARS() != NULL) {
		CScreenBars * bars = BARS();
		if (bars != NULL) {
			bars->target = 0;
		}
		bars = BARS();
		if (bars != NULL) {
			bars->moveFrames = frames;
		}
		bars = BARS();
		if (bars != NULL) {
			bars->closeFlags |= 0x80000000;
		}
	}
}

// Address: 0x000F7AD0
// Status: matching
// CScreenBars::`scalar_deleting_destructor', generated with the vtable.
