/* A vertex of the screen rectangles drawn through g_quadBatch (0x18 bytes): the screen position, the colour
and the texture coordinates. The event and screen fades draw rectangles of two, ShadowVolumes's volumes darken the
screen with four. */
#ifndef SCREENVERTEX_HPP
#define SCREENVERTEX_HPP

#include <xtl.h>

struct ScreenVertex {
	float    x;
	float    y;
	D3DCOLOR colour;     // 0x08
	float    depth_MAYBE;   // 0
	float    u;          // 0x10
	float    v;          // 0x14
};

#endif
