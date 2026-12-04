/* JSRF Decompilation: JSRF/Event/FadeManagerExec.cpp
Object 0x00024700-0x0002496F: CFadeManager::Exec0Default (slot 1 of the vtable
0x001C4D10). The constructor and the scalar deleting destructor of the class end
the previous object (CFadeManager) at 0x000246FB and this method follows
them directly: with the method in that unit VC7 emits the constructor after it,
so the method is in a separate object, which may be the one with
CSysDeathWarpManager (CSysDeathWarpManager, 0x00024970) that follows; that unit cannot
include Action.hpp (see its header).
*/

// Layout: stand-in (one method of CFadeManager in a file of its own so that the constructor is emitted ahead of it; which object holds it is not known)
#include "CEventCamera.hpp"

// Address: 0x00024700
// Status: matching
// Quality: stand-in (each channel reached through pointer locals into (&colour.x)[i], a vector indexed as an array)
// Moves the start colour towards the end colour by the speed each frame and
// keeps the packed colour for DrawListDefault; m_bDontFade is set once all
// four channels have arrived.
void CFadeManager::Exec0Default() {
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
