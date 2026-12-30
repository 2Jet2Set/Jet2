/* CFlameJet's per-tick functions */

#include <string.h>
#include "CFlameJet.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000DB330
void CFlameJet::Exec0Default() {
	TICK_EVERY(this);
	switch (this->state) {
	case STATE_EMIT:
		// one every second frame for 61 frames
		if (g_frame) {
			this->EmitEffect();
			this->emitFrames++;
			if (this->emitFrames > 60) {
				this->state = STATE_DIE_OUT;
				this->UpdateEffects();
				this->QueueEffectQueries();
				return;
			}
		}
		break;
	case STATE_DIE_OUT:
		if (this->flags & FLAG_EFFECTS_OVER) {
			this->state = STATE_DONE;
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	case STATE_DONE:
		return;
	case STATE_STOPPED:
		if (this->flags & FLAG_EFFECTS_OVER) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	}
	this->UpdateEffects();
	this->QueueEffectQueries();
}

// Address: 0x000DB3D0
void CFlameJet::Exec1Default() {
	// a hit drops the oldest effect, one per frame
	if (!g_frame) {
		return;
	}
	if (this->state != STATE_DONE) {
		this->TestJetHit();
	}
}
