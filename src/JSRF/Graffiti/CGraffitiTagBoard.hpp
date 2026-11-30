/* JSRF Decompilation: JSRF/Graffiti/CGraffitiTagBoard.hpp
A small action of the graffiti menu (vtable 0x001D9118, 0xEC bytes, GraffitiMenuPictures and CGraffitiTagBoard; the action
0x1DE5 that CGraffitiMenu::Exec0Default makes): it prepares the textures of the menu when it is made and releases
them when it is deleted, and keeps the selected tags of the four players meanwhile. */

#ifndef CGRAFFITITAGBOARD_HPP
#define CGRAFFITITAGBOARD_HPP

#include "../Event/Action.hpp"
#include "Graffiti.hpp"

struct CGraffitiTagBoard : CActBase {
	UINT             state;    // 0x44, 0 to 12 (Exec0Default)
	DWORD            unused_0x48;
	GraffitiTags tags[4];  // 0x4C, the menu's: the constructor keeps the selected ones, the destructor puts them back

	CGraffitiTagBoard(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x001216F0
	virtual ~CGraffitiTagBoard();                                              // 0x001217D0, scalar deleting destructor 0x00121960
	virtual void Exec0Default();                                          // 0x00121980
	virtual void DrawListDefault(unsigned phase);                       // 0x00121F10

	void DrawStateHint();
};

#endif
