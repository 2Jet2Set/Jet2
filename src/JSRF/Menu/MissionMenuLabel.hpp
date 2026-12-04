/* JSRF Decompilation: JSRF/Menu/MissionMenuLabel.hpp
Declarations for the object at 0x0010F500 (see MissionMenuLabel.cpp): the action
MissionMenuLabel (vtable 0x001D24F0, 16 slots), a line of text with two sprites at the bottom of the
screen, made for a mission-manager window. It keeps a timer and starts it again when the mode
of its parent changes.
*/

#ifndef MISSIONMENULABEL_HPP
#define MISSIONMENULABEL_HPP

#include "../Mission/RacePathManager.hpp"   // Progress (CLensFlare.hpp), Language
#include "../Hud/CTextBox.hpp"   // TextStringWidth, drawText
#include "../../MUSASHI/MMatrix.hpp"

extern D3DVECTOR g_defaultPosition_MAYBE;

// The texts of the modes, by language
extern char * * g_modeTextsByLanguage[];

#include "../Mission/MissionStats.hpp"
void FillPauseSummary(struct MissionStats * out);

// The parent (a window of the mission manager): the mode it is in, at 0xE0
// Layout: stand-in (a view of the parent with one member behind a pad; the parent has a class of its own)
struct MissionMenuView : CActBase {
	BYTE  pad_0x44[0xE0 - 0x44];
	UINT  mode;       // 0xE0, the text and the sprite that show
};

#include "MissionMenuLabels.hpp"

#endif
