/* JSRF Decompilation: JSRF/Menu/CSaveSettingsPage_MAYBE.hpp
Declarations for the object at 0x0011FC00 (see CSaveSettingsPage_MAYBE.cpp): the members of the action
CSaveSettingsPage_MAYBE (vtable 0x001D9090), a page of the full garage menu (CRoboyMenuFull, page 1) that draws
two sprites, a background and an animated frame.
*/

#ifndef CSAVESETTINGSPAGE_MAYBE_HPP
#define CSAVESETTINGSPAGE_MAYBE_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "CharacterGridMenu.hpp" // Progress, Motion, FileGet, rint
#include "../Effect/CLensFlare.hpp" // Progress, LightStack
#include "../../MUSASHI/MMatrix.hpp"

void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);

#include "CRoboyMenuFull.hpp"

#include "SaveSettingsPage_MAYBE.hpp"

#endif
