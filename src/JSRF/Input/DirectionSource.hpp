/* What 0x001F963C (g_lightStack.ptrIntoArray1) points to: the player direction source, as far as the
floats that SetAngleFromDirection and the teleporters read. */
#ifndef DIRECTIONSOURCE_HPP
#define DIRECTIONSOURCE_HPP

#include "../Effect/LightStack.hpp"

#include <xtl.h>

// Layout: stand-in (a padded view cast over a pointer of the light stack)
struct DirectionSource {
	BYTE  pad_0x00[0x20];
	float x;        // 0x20
	BYTE  pad_0x24[4];
	float z;        // 0x28
};
#define g_playerDirection ((DirectionSource *)g_lightStack.ptrIntoArray1)

#endif
