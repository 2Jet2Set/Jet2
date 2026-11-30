/* JSRF Decompilation: JSRF/RoboyMenuFullPause.cpp
Object 0x00074D60-0x000776EF (provisional name): CRoboyMenuFull, the full
garage menu, and the global resetHighScores.

The proposed object (tools/objects.py U039) ran to 0x0007820D. The code at
0x000776F0-0x0007820D belongs to CPauseScreen (0x000776F0 is slot 1 of
its vtable 0x001CCD18, the helpers after it work on its fields and are called
by its constructor), so it is in PauseScreen.cpp. See that file.
*/

#include <string.h>
#include "RoboyMenuFull.hpp"
#include "CFadeManager.hpp"
#include "PadHost.hpp"

// Address: 0x00075D00
// Status: matching
// Matching artefact: the two-element array in case 7 renumbers VC7's
// temporaries so pages[page].parent is read as [edx+eax+0xC] (base and index
// order) as in the original; the plain 1/12.f call gives [eax+edx+0xC].
// Scalar float locals, a one-element array, an array used for one value only
// and a BOOL result local do not. Earlier tries on case 3 itself
//: page/pages/parent locals, a page pointer, unsigned page,
// int-array and byte-offset views, a forceinline accessor. Same family as
// the file record loads of FillStageItems.
void CRoboyMenuFull::Exec0CoveredPause() {
	switch (this->state) {
	case 3:
		if (this->page != 12) {
			if (!g_inputs[g_activeController_MAYBE].connected) {
				showReconnectNMessage(g_activeController_MAYBE);
				this->state = 5;
				return;
			}
			this->PollController();
			return;
		}
		if (g_lpActMan->GetAction(eACTID_SAVEMENU) == NULL) {
			int parent = this->pages[this->page].parent;
			this->page = parent;
			this->SetPageChild(parent, TRUE);
		}
		break;
	case 5:
		if (IsMessageBoxAbsent()) {
			this->state = 3;
			return;
		}
		break;
	case 7:
		if (getSomeUnknownAllocated_0x6Field()) {
			float fade[2]; // frames, rate
			fade[0] = 12.f;
			fade[1] = 1 / fade[0];
			SetFadeEndColour(0, fade[1]);
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			return;
		}
		break;
	}
}
