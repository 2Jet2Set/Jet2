/* JSRF Decompilation: JSRF/CPausePage.cpp
Object 0x00114FD0-0x0011576D: the action CPausePage (vtable 0x001D2B68, 16 slots), a page of
the pause menu.

Evidence for the edges. The previous object is CPauseMap (PauseMap), whose last function
is DrawListCoveredPause (0x00114A80-0x00114F86, jump tables at 0x00114F90-0x00114FCF).
0x00114FD0 stores the vtable 0x001D2B68 and jumps to ~CActBase: the destructor of this class. The
class then has two slots of its own, Exec0CoveredPause (slot 7, 0x00114FE0) and
DrawListCoveredPause (slot 9, 0x00115030, jump table at 0x001154F0), its constructor
0x00115510 (handler 0x00189EC3) and the scalar deleting destructor 0x00115750 (slot 0). The
class has no Exec0Default (slot 1 is the base no-op 0x00011C90). 0x00115770 is a constructor that
stores the vtable 0x001D2BB0 (CharacterPortraits).
The unit is reported as disordered for the reason given in PauseMap.cpp (the layout of the
first destructor of a compiled unit).
*/

#include <string.h>
#include "CPausePage.hpp"
#include "Files.hpp"
#include "Language.hpp"

// Address: 0x00115510
// Status: matching
// Looks up the 0x1167 object (the page deletes itself without it), takes its page number and
// flags, loads the sprites of the page (two of them with the flag bit set) and starts the effect
// CEffectModel of the page.
CPausePage::CPausePage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int page, DWORD flags) :
	CDrawBase(lpParent, ActID, ActFlag) {
	CActBase * owner = g_lpActMan->GetAction(eACTID_UNKNOWN_0x1167);
	if (owner == NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	}
	this->page = page;
	this->flags = flags;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->spare2_MAYBE = 0;
	this->spare3_MAYBE = 0;
	this->background = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 4);
	this->titleBar_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x9F);
	this->linesFrame_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xA0);
	this->title = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xA1);
	for (int i = 0; i < 5; i++) {
		this->lines[i] = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xA2 + i);
	}
	this->pageBorder_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x9E);
	if (this->pageBorder_MAYBE != NULL) {
		this->pageBorder_MAYBE->flags &= ~1;
		this->pageBorder_MAYBE->flags |= 1;
	}
	this->mark = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0xFF);
	if (this->mark != NULL) {
		this->mark->flags &= ~1;
		this->mark->flags |= 1;
	}
	this->iconSprite_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x6B);
	this->anim = (Motion *)FileGet(eFILETYPE_SPRNORM, 0, 2, 0x12);
	this->frame = 0.0f;
	this->backdrop_MAYBE = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0x80);
	this->spare1_MAYBE = 0;
	this->fadeMax_MAYBE = 1.0f;
	this->fadeMin_MAYBE = 0.5f;
	new CEffectModel(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, this->page + 0xF, NULL, 0x80000000, -1);
}

// 0x00115750 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x00114FD0
// Status: matching
CPausePage::~CPausePage() {
}

// Address: 0x00114FE0
// Status: matching
// Steps the animation frame and wraps it before the last frame.
void CPausePage::Exec0CoveredPause() {
	this->frame += 1.0f;
	if (this->frame >= (float)this->anim->frames - 1.0f) {
		this->frame = 0.0f;
	}
}

// 0x00115750 is the scalar deleting destructor (slot 0), generated with the destructor.

// Address: 0x00115030
// Status: matching
// The grey test of a line is a flag set in a switch on the line number: each case's
// `if (flags & mask)` becomes a test of the flags in memory with one shared je (a mask
// variable or a bool expression tests once). The y of the text is a float local, which
// puts its fadd after the constant pushes.
// Draws the page (phases 0 and 8): the sprites of the page, its title and, when the top bit of
// the flags is clear, its five lines. A title or a line is drawn on a sprite; when its text is
// empty, or the flags grey it, the sprite is tinted. Phase 7 sets the draw order key.
void CPausePage::DrawListCoveredPause(unsigned phase) {
	g_lpActMan->GetAction(eACTID_UNKNOWN_0x1167);
	switch (phase) {
	case 0:
	case 8: {
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		LightSettings light = *g_lightStack.ptrIntoArray1;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		light.fogEnable = FALSE;
		light.lightColour = 0xFFFFFF;
		light.ambient = 0;
		g_lightStack.PushPart();
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		if (this->backdrop_MAYBE != NULL) this->backdrop_MAYBE->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		if (this->iconSprite_MAYBE != NULL) this->iconSprite_MAYBE->Draw(this->anim, this->frame);
		if (this->background != NULL) this->background->Draw(NULL, 0.0f);
		if (this->titleBar_MAYBE != NULL) this->titleBar_MAYBE->Draw(NULL, 0.0f);
		if (this->pageBorder_MAYBE != NULL) this->pageBorder_MAYBE->Draw(NULL, 0.0f);
		if (this->title != NULL) {
			unsigned length = strlen((*g_pauseStrings[g_Language.Get()])[this->page * 6]);
			if (length != 0) {
				if (this->flags & 0x2000000) {
					((Progress *)this->title)->SetPartColour(0xFF646464);
					this->title->Draw(NULL, 0.0f);
					((Progress *)this->title)->SetPartColour(-1);
					if (this->mark != NULL) {
						PushMatrix();
						SetTranslateTransformedCoord(&g_pausePositions[g_Language.Get()][5].x);
						this->mark->Draw(NULL, 0.0f);
						PopMatrix();
					}
				} else {
					this->title->Draw(NULL, 0.0f);
				}
				drawText(90.0f, 170.0f, 1.265f, 0xFF005064, 0.8f, 0.8f, (*g_pauseStrings[g_Language.Get()])[this->page * 6]);
			} else {
				((Progress *)this->title)->SetPartColour(0xFF646464);
				this->title->Draw(NULL, 0.0f);
				((Progress *)this->title)->SetPartColour(-1);
			}
		}
		if (this->flags & 0x80000000) {
			if (this->linesFrame_MAYBE != NULL) this->linesFrame_MAYBE->Draw(NULL, 0.0f);
			for (int i = 0; i < 5; i++) {
				if (this->lines[i] != NULL) {
					unsigned length = strlen((*g_pauseStrings[g_Language.Get()])[i + this->page * 6 + 1]);
					if (length != 0) {
						BOOL grey = FALSE;
						switch (i) {
						case 0: if (this->flags & 0x40000000) grey = TRUE; break;
						case 1: if (this->flags & 0x20000000) grey = TRUE; break;
						case 2: if (this->flags & 0x10000000) grey = TRUE; break;
						case 3: if (this->flags & 0x8000000) grey = TRUE; break;
						case 4: if (this->flags & 0x4000000) grey = TRUE; break;
						}
						if (grey) {
							((Progress *)this->lines[i])->SetPartColour(0xFF646464);
							this->lines[i]->Draw(NULL, 0.0f);
							((Progress *)this->lines[i])->SetPartColour(-1);
							if (this->mark != NULL) {
								PushMatrix();
								SetTranslateTransformedCoord(&g_pausePositions[g_Language.Get()][i].x);
								this->mark->Draw(NULL, 0.0f);
								PopMatrix();
							}
						} else {
							this->lines[i]->Draw(NULL, 0.0f);
						}
						float y = (float)i * 29.0f;
						drawText(90.0f, y + 260.0f, 1.265f, 0xFF005064, 0.8f, 0.8f, (*g_pauseStrings[g_Language.Get()])[i + this->page * 6 + 1]);
					} else {
						((Progress *)this->lines[i])->SetPartColour(0xFF646464);
						this->lines[i]->Draw(NULL, 0.0f);
						((Progress *)this->lines[i])->SetPartColour(-1);
					}
				}
			}
		}
		g_lightStack.PopPart();
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		float width = TextStringWidth(0.7f, g_backLineTexts[g_Language.Get()]);
		drawText(576.0f - width, 410.0f, 1.1f, 0xFFFFFFFF, 0.7f, 0.7f, g_backLineTexts[g_Language.Get()]);
		break;
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x00115750
// Status: matching
// CPausePage::`scalar_deleting_destructor', generated with the vtable.
