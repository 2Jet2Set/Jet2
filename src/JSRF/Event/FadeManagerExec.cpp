#include "CEventCamera.hpp"
#include "../Core/TickRate.hpp"

// Address: 0x00024700
// Steps the colour towards the end colour. Steps happen on 60 Hz frames so a fade ends on the same frame at every
// rate (the mission and menus wait for m_bDontFade), and ticks in between show it interpolated.
void CFadeManager::Exec0Default() {
	TICK_EVERY(this);
	float * part = TickRest(this, 0);
	if (!g_frame) {
		*part += g_step;
		if (this->m_bDontFade == 0) {
			D3DVECTOR4 shown = this->m_fStartColour;
			for (int i = 0; i < 4; i++) {
				float * colour = &(&shown.x)[i];
				float end = (&this->m_fEndColour.x)[i];
				if (*colour < end) {
					*colour += this->m_fSpeed * *part;
					if (*colour > end) {
						*colour = end;
					}
				} else if (*colour > end) {
					*colour -= this->m_fSpeed * *part;
					if (*colour < end) {
						*colour = end;
					}
				}
			}
			this->m_dwCurrentColour = this->packVec4(&shown);
		}
		return;
	}
	*part = 0.0f;
	if (this->m_bDontFade == 0) {
		int reached = 0;
		for (int i = 0; i < 4; i++) {
			float * start = &(&this->m_fStartColour.x)[i];
			float * end = &(&this->m_fEndColour.x)[i];
			if (*start == *end) {
				reached++;
			}
			if (*start < *end) {
				*start += this->m_fSpeed;
				if (*start >= *end) {
					*start = *end;
					reached++;
				}
			}
			if (*start > *end) {
				*start -= this->m_fSpeed;
				if (*start <= *end) {
					*start = *end;
					reached++;
				}
			}
		}
		if (reached == 4) {
			this->m_bDontFade = 1;
		}
		this->m_dwCurrentColour = this->packVec4(&this->m_fStartColour);
	}
}
