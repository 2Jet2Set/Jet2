/* JSRF Decompilation: JSRF/Menu/SaveConfirmMenu.hpp
Declarations for the object at 0x0011E8E0 (see SaveConfirmMenu.cpp): the page CSaveConfirmMenu
(vtable 0x001D8EC8, 0x84 bytes), a child action of the save menu (CSaveMenu::children[2], made by
CSaveMenu::ShowMenu). It draws the two buttons of the last menu of the save screen (the
one under the cursor lit and pulsing) and the message that CSaveMenu::ConfirmItem sets with
SetMessage. The class is in CSaveConfirmMenu.hpp.
*/

#ifndef SAVECONFIRMMENU_HPP
#define SAVECONFIRMMENU_HPP

#include "CCharacterGridTypes.hpp"   // CharacterGridMenu.hpp (Language)
#include "../Effect/CLensFlare.hpp"   // Progress, LightStack
#include "../Hud/CTextBox.hpp"   // drawText, rint
#include "../../MUSASHI/MMatrix.hpp"

#include "CSaveMenu.hpp"

// Messages of the save screen by language (char **[5])
extern char ** saveScreenMessages[5];

#include "CSaveConfirmMenu.hpp"

#endif
