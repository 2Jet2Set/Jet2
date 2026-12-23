/* CTrailEffect's per-tick functions */

#include <string.h>
#include "CTrailEffect.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x000DB330
void CTrailEffect::Exec0Default() {
	TICK_EVERY(this);
	switch (this->state) {
	case 0:
		// one every second frame for 61 frames
		if (g_frame) {
			this->EmitEffect();
			this->counter_MAYBE++;
			if (this->counter_MAYBE > 60) {
				this->state = 1;
				this->UpdateEffects();
				this->QueueEffectQueries();
				return;
			}
		}
		break;
	case 1:
		if (this->flags & 1) {
			this->state = 2;
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	case 2:
		return;
	case 3:
		if (this->flags & 1) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
		}
		break;
	}
	this->UpdateEffects();
	this->QueueEffectQueries();
}

// Address: 0x000DB3D0
void CTrailEffect::Exec1Default() {
	// a hit drops the oldest effect, one per frame
	if (!g_frame) {
		return;
	}
	if (this->state != 2) {
		this->TestLastSegment();
	}
}
