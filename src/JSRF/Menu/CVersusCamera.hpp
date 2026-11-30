/* JSRF Decompilation: JSRF/Menu/CVersusCamera.hpp
Declarations for the object at 0x00137390 (see CVersusCamera.cpp): the action CVersusCamera
(vtable 0x001DE9E0), a drawing action that the versus menu makes as action 0x1DEC. It sets the
viewport and the camera of the menu and draws its children.
*/

#ifndef CVERSUSCAMERA_HPP
#define CVERSUSCAMERA_HPP

#include "../Event/Action.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>

extern D3DRECT g_menuViewport;   // the viewport of the menu

struct CVersusCamera : CDrawBase {
	float  from[3];   // 0x98, the eye of the camera
	float  to[3];     // 0xA4, the point it looks at

	CVersusCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x001374F0, size 0xB0
	virtual ~CVersusCamera();                                             // 0x00137390, scalar deleting destructor 0x00137550
	virtual void DrawListDefault(unsigned drawPass_MAYBE);                  // 0x001373A0
	void ResetView();
};

#endif
