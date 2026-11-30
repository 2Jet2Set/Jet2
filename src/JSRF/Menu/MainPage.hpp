/* JSRF Decompilation: JSRF/Menu/MainPage.hpp
Declarations for the object at 0x0011BAD0 (see MainPage.cpp): the action CMainPage
(vtable 0x001D8638, 0xAC bytes), a page of the full garage menu (CRoboyMenuFull) that
draws a row of six sprites and a frame. Its constructor is the part of the class that this
unit holds; the other methods (destructor 0x0011BCA0, Exec0Default 0x0011BCB0, scalar
deleting destructor 0x0011C050 and DrawListDefault 0x0011C070) follow the constructor.
*/

#ifndef MAINPAGE_HPP
#define MAINPAGE_HPP

#include "../Event/Action.hpp"
#include "CharacterGridMenu.hpp" // Progress, Motion, FileGet, rint
#include "../Effect/CLensFlare.hpp" // Progress, LightStack
#include "../../MUSASHI/MMatrix.hpp"

void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);

#include "CRoboyMenuFull.hpp"

#include "CMainPage.hpp"

#endif
