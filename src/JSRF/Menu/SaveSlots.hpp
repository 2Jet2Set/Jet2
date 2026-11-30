/* JSRF Decompilation: JSRF/Menu/SaveSlots.hpp
Declarations for the object at 0x0011DC20 (see SaveSlots.cpp): the page CSaveSlots
(vtable 0x001D8CD0, 0xA0 bytes), a child action of the save menu (CSaveMenu::children[1], made by
CSaveMenu::ShowMenu). It shows the three save slots (a picture each, the chapter and the play
time of a used slot) and follows the cursor of the menu. Its constructor (0x0011DA60) is in the
object before. The class is in CSaveSlots.hpp.
*/

#ifndef SAVESLOTS_HPP
#define SAVESLOTS_HPP

#include "CCharacterGridTypes.hpp"   // CharacterGridMenu.hpp (Progress, Motion, Language)
#include "../Effect/CLensFlare.hpp"   // Progress, LightStack
#include "../Hud/CTextBox.hpp"   // drawText
#include "../../MUSASHI/MMatrix.hpp"


#include "CSaveMenu.hpp"

// Messages of the save screen by language (char **[5])
extern char ** saveScreenMessages[5];

#include "CSaveSlots.hpp"

#endif
