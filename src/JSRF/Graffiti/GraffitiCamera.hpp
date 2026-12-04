/* JSRF Decompilation: JSRF/Graffiti/GraffitiCamera.hpp
Declarations for the object at 0x00120170 (see GraffitiCamera.cpp): the action CGraffitiCamera (vtable
0x001D90D0, 0x138 bytes), a camera and lights for the scene of the graffiti menu: it looks along
the z axis at the objects that are its children and draws them.
*/

#ifndef GRAFFITICAMERA_HPP
#define GRAFFITICAMERA_HPP

#include "../Event/Action.hpp"
#include "../Effect/CLensFlare.hpp" // LightStack
#include "../../MUSASHI/MMatrix.hpp"

// The graffiti menu (eACTID_GRAFFITIMENU, class CGraffitiMenu at 0x00127590), as far as this object
// uses it
// Layout: stand-in (a second declaration of CGraffitiMenu, padding up to the one member read)
struct CGraffitiMenuView : CActBase {
	BYTE pad_0x44[0x1C0 - 0x44];
	UINT state;                   // 0x1C0, 4 and 8 use the nearer view
};

#include "CGraffitiCamera.hpp"

#endif
