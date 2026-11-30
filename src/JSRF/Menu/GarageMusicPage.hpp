/* JSRF Decompilation: JSRF/Menu/GarageMusicPage.hpp
Declarations for the object at 0x0011F3C0 (see GarageMusicPage.cpp): the page CGarageMusicPage
(vtable 0x001D8F88, 0xA0 bytes), the child of page 5 (the garage music) of the full garage menu
CRoboyMenuFull (children[9], made by CRoboyMenuFull::SetPageChild). It follows the song under the
cursor, plays the animations of the sprites of the page (a change of song runs the closing
animation, starts the song and runs the opening one) and draws the number, the title and the
credit of the song under the cursor and of the song that plays. The class is in CGarageMusicPage.hpp.
*/

#ifndef GARAGEMUSICPAGE_HPP
#define GARAGEMUSICPAGE_HPP

#include "CCharacterGridTypes.hpp"   // CharacterGridMenu.hpp (Progress, Motion, Language)
#include "../Effect/CLensFlare.hpp"   // LightStack
#include "../Hud/CTextBox.hpp"   // drawText, TextStringWidth
#include "../../MUSASHI/MMatrix.hpp"

#include "CRoboyMenuFull.hpp"

void setMusic(int id, UINT mode);

// The titles (0x002254B0) and the credits (0x00225528) of the songs
extern char * g_songTitles[30];
extern char * g_songCredits[30];

#include "CGarageMusicPage.hpp"

#endif
