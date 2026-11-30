/* JSRF Decompilation: JSRF/Menu/GridLabel.hpp
Declarations for the object at 0x00119F70 (see GridLabel.cpp): the label object of the
CCharacterGrid menu, CGridLabel (vtable 0x001D7BA0, 0x68 bytes). One exists per
player; it draws the marker of the player's cursor over the player's cell and the player's tag. The class is in CGridLabel.hpp.
*/

#ifndef GRIDLABEL_HPP
#define GRIDLABEL_HPP

#include "GridCursor.hpp"   // CGridCursor (the cursor), CCharacterGridTypes.hpp

// Three positions (12 bytes each) of the tags of the four players, at 0x00224FF8
extern D3DVECTOR g_playerTagPositions[];

#include "CGridLabel.hpp"

#endif
