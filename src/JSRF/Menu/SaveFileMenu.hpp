/* JSRF Decompilation: JSRF/Menu/SaveFileMenu.hpp
Declarations for the object at 0x0011E100 (see SaveFileMenu.cpp): the page CSaveFileMenu
(vtable 0x001D8E88, 0xD8 bytes), a child action of the save menu (CSaveMenu::children[0], made by
CSaveMenu::ShowMenu). It draws the nine items of the first menu of the save screen (a picture
per item, the one under the cursor pulsing), four decorations, the title of the screen and the
name of the item or of the save under the cursor. The class is in CSaveFileMenu.hpp.
*/

#ifndef SAVEFILEMENU_HPP
#define SAVEFILEMENU_HPP

#include "CCharacterGridTypes.hpp"   // CharacterGridMenu.hpp (Progress, Motion, Language)
#include "../Effect/CLensFlare.hpp"   // Progress, LightStack
#include "../Hud/CTextBox.hpp"   // drawText
#include "../../MUSASHI/MMatrix.hpp"

#include "CSaveMenu.hpp"

// Title of each save screen by language, indexed by the mode (0x002259D8), the text of the screen
// by language (0x001F9754), and the 13 places of the items and decorations (0x002259F0)
extern char ** g_saveScreenTitles[5];
extern char ** g_saveFileItemNames[5];
extern D3DVECTOR g_saveFileMenuPlaces[13];

#include "CSaveFileMenu.hpp"

#endif
