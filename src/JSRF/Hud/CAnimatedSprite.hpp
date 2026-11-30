/* An animated sprite the 0x1163 object makes for the mission (vtable 0x001CF2F8, 0x5C bytes, AnimatedSprite). */
#ifndef CANIMATEDSPRITE_HPP
#define CANIMATEDSPRITE_HPP

#include "../Event/Action.hpp"
#include "../Mission/Progress.hpp"


struct CAnimatedSprite : CActBase {
	Progress * sprite;      // 0x44, FileGet(eFILETYPE_SPRNORM, 0, 1, 0x103)
	Motion * animation;   // 0x48, FileGet(eFILETYPE_SPRNORM, 0, 2, 0x30)
	float            frame;       // 0x4C
	D3DVECTOR        position;    // 0x50, set by g_CarriedBall

	CAnimatedSprite(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x000F7280
	virtual ~CAnimatedSprite();                                            // 0x000F7320, scalar deleting destructor 0x000F74C0
	virtual void Exec0Default();                                        // 0x000F7390
	virtual void DrawListDefault(unsigned phase);                     // 0x000F73D0
};

#endif
