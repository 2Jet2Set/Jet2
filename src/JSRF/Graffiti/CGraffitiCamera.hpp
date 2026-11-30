/* The camera and lights of the scene of the graffiti menu (vtable 0x001D90D0, 0x138 bytes, GraffitiCamera): it
looks along the z axis at its children and draws them. */
#ifndef CGRAFFITICAMERA_HPP
#define CGRAFFITICAMERA_HPP

#include "../Event/Action.hpp"

struct CGraffitiCamera : CDrawBase {
	BYTE      pad_0x98[0xEC - 0x98];
	D3DVECTOR eye;                // 0xEC
	D3DVECTOR target;             // 0xF8
	D3DVECTOR farEye_MAYBE;
	D3DVECTOR farTarget_MAYBE;
	BYTE      pad_0x11C[0x138 - 0x11C]; // the graffiti menu allocates 0x138 bytes

	CGraffitiCamera(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x00120370
	virtual ~CGraffitiCamera();                                              // 0x00120170, scalar deleting destructor 0x00120400
	virtual void DrawListDefault(unsigned phase);                       // 0x00120180

	void SetFarViewCamera();
};

#endif
