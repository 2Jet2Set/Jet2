/* JSRF Decompilation: JSRF/CProgressObject.cpp
Object 0x000663E0-0x0006691D: CProgress (vtable 0x001CB0A8), see
CProgressObject.hpp.

Edges. The part in front is CSysRouteSectionManager (CSysRouteSectionManager.cpp), whose last
function is its scalar deleting destructor 0x663C0 (vtable 0x001CB0A0). This
object starts with a destructor that carries an EH handler (the handler at 0x00187538, also
the constructor's), which no function of the neighbours has. The part behind
starts at 0x66920 (FRNG): CProgress's scalar deleting destructor 0x66900
ends at 0x6691D and FRNG's constructor has no EH. The vtable 0x001CB0A8 is
followed in .rdata by the float 0.2 (0x001CB0E8, first used here), then by
FRNG's constant (0x001CB0EC).
*/

#include <string.h>
#include "CProgressObject.hpp"
#include "CFadeManager.hpp"
#include "Files.hpp"
#include "KeyframeAnimation.hpp"
#include "TrtSoundXbox.hpp"

// The translation of the progress screen in front of the camera (the same
// vector twice; each draw function has its own)
D3DVECTOR g_progressOffset = { -32.0f, 24.0f, 1200.0f };
D3DVECTOR g_progressOffsetUncovered = { -32.0f, 24.0f, 1200.0f };

// Address: 0x00066870
// Status: matching
CProgress::CProgress(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CDrawBase(lpParent, ActID, ActFlag) {
	this->active = 0;
	this->flags = 0;
	this->sound = -1;
	this->file = (ProgressFile *)FileGet(eFILETYPE_PROGRESS, 0, 0, 0);
	Motion * frames = this->file->frames;
	this->frame = 0.0f;
	this->frames = frames;
}

// Address: 0x000663E0
// Status: matching
CProgress::~CProgress() {
	FileFree(eFILETYPE_PROGRESS, 0);
	g_lpProgress = NULL;
}

// Address: 0x00066440
// Status: matching
// Steps the animation by a fifth of a frame; every fifth frame it keeps the
// game from drawing (the screen is drawn by DrawListDefault only) and, after
// 15 seconds, checks whether the disc is readable.
void CProgress::Exec0Default() {
	if (this->active == 1) {
		this->fiveFrameTimer = (this->fiveFrameTimer + 1) % 5;
		this->frame = this->frame + 0.2f;
		if (this->frame > (float)this->frames->frames - 1.0f) {
			this->frame = 0.0f;
		}
		if (this->fiveFrameTimer == 0) {
			if ((this->flags & PROGRESS_DISC_CHECK) != 0) {
				if (GetReadAttempts() >= 2) {
					ShowProblemWithDisc();
					g_lpActMan->SetDrawMode(eDRAWMODE_YES);
					return;
				}
			} else {
				LARGE_INTEGER timer;
				QueryPerformanceCounter(&timer);
				g_timer.calculateElapsedTime(&timer, this->startTime, timer);
				if (timer.u.HighPart >= 0 && (timer.u.HighPart > 0 || timer.u.LowPart >= 15000000)) {
					this->flags |= PROGRESS_DISC_CHECK;
				}
			}
			g_lpActMan->SetDrawMode(eDRAWMODE_YES);
			return;
		}
		g_lpActMan->SetDrawMode((eDRAWMODE)2);
	}
}

// Address: 0x00066550
// Status: matching
void CProgress::DrawListDefault(unsigned phase) {
	if (this->active == 1 && (this->flags & PROGRESS_NO_DRAW) == 0) {
		g_pMGameGLInterface->SetDepthBias(-22.5f);
		IdentityMatrix();
		g_pMGameGLInterface->SetProjection(0x222, 1000.0f, 1300.0f);
		SetTranslateTransformedCoord((float *)&g_progressOffset);
		this->file->sprite0->Draw(this->frames, this->frame);
		this->file->sprite1->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetDepthBias(0.0f);
	}
}

// Address: 0x000665F0
// Status: matching
void CProgress::Exec0UncoveredPause() {
	if ((this->flags & PROGRESS_UNCOVERED) != 0) {
		if (g_lpActMan->GetAction((eACTID)0x12B0) != NULL) {
			addModOrClamp(this->frames, &this->frame, 0.5f, FALSE);
			return;
		}
		this->flags &= ~PROGRESS_UNCOVERED;
		g_lpActMan->setUncoveredPauseNextFrame(FALSE);
		SetFadeStartColour(0xFF000000);
		SetFadeEndColour(0, 0.016666668f);
	}
}

// Address: 0x00066660
// Status: matching
void CProgress::DrawListUncoveredPause(UINT phase) {
	if ((this->flags & PROGRESS_UNCOVERED) != 0 && (this->flags & PROGRESS_NO_DRAW) == 0) {
		g_pMGameGLInterface->SetDepthBias(-22.5f);
		IdentityMatrix();
		g_pMGameGLInterface->SetProjection(0x222, 1000.0f, 1300.0f);
		SetTranslateTransformedCoord((float *)&g_progressOffsetUncovered);
		this->file->sprite0->Draw(this->frames, this->frame);
		this->file->sprite1->Draw(NULL, 0.0f);
		g_pMGameGLInterface->SetDepthBias(0.0f);
	}
}

// Address: 0x000666F0
// Status: matching
// Shows the screen; pauseMusic also pauses the music and plays a sound,
// noDraw draws no animation and starts the fade from black.
void CProgress::Show(BOOL noDraw, BOOL pauseMusic) {
	if (this->active == 0) {
		this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 4);
		this->active = 1;
		this->fiveFrameTimer = 0;
		this->frame = 0.0f;
		StopAllSounds();
		if (pauseMusic != 0) {
			pauseMusicVoiceStreams(TRUE);
			D3DVECTOR soundPos;
			soundPos.x = 0.0f;
			memset(&soundPos.y, 0, 8);
			this->sound = playSound(eSFXFILE_SYS, 9, &soundPos);
			this->flags |= PROGRESS_PAUSED;
		}
		if (noDraw == 0) {
			SetFadeStartColour(0);
			this->flags &= ~PROGRESS_NO_DRAW;
		} else {
			SetFadeStartColour(0xFF000000);
			this->flags |= PROGRESS_NO_DRAW;
		}
		this->flags &= ~PROGRESS_DISC_CHECK;
		QueryPerformanceCounter(&this->startTime);
	}
}

// Address: 0x000667D0
// Status: matching
void CProgress::Hide() {
	if (this->active != 0) {
		UINT flags = this->flags;
		this->m_ActFlag = (eACTFLAG)(this->m_ActFlag & ~4);
		this->active = 0;
		if ((flags & PROGRESS_PAUSED) != 0) {
			pauseMusicVoiceStreams(FALSE);
			StopSound(this->sound);
		}
		g_lpActMan->SetDrawMode(eDRAWMODE_YES);
		this->flags &= ~PROGRESS_PAUSED;
		if (g_lpActMan->GetAction((eACTID)0x12B0) == NULL) {
			SetFadeStartColour(0xFF000000);
			SetFadeEndColour(0, 0.016666668f);
			return;
		}
		this->flags |= PROGRESS_UNCOVERED;
		g_lpActMan->setUncoveredPauseNextFrame(TRUE);
	}
}

// Address: 0x00066900
// Status: matching
// CProgress::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00251F24
CProgress * g_lpProgress;
