/* Places the in-game HUD: towards the window's edges on windows wider than 4:3, then by HUD Width and HUD Height.

The 640x480 picture sits in the middle of the window, and x below 0 or above 640 draws beside it. Each HUD part adds
HudDx of its side and HudDy of its end to its original place. The left side has the score and tricks, the right side
the health, cans, counters, lap and place. Splitscreen doesn't move. */
#ifndef HUDEDGE_HPP
#define HUDEDGE_HPP

#include "../Menu/CharacterGridMenu.hpp"   // MenuVertex, CQuadBatch
#include "../../MUSASHI/MMatrix.hpp"
#include "../../MUSASHI/MGameGL.hpp"

// How far to move a part on a side (-1 left, 1 right), in 640x480 pixels
float HudDx(int side);   // Event/HostGlue.cpp
// and at an end (-1 top, 1 bottom)
float HudDy(int end);
// HudDx for the port's own HUD at the window's edge (chat, race clock, skip prompt). Also works in event scenes.
float HudWindowDx(int side);   // Event/HostGlue.cpp
// For parts at the bottom right: HudDx or HudWindowDx of that side, or left of the touch controls' buttons
float HudClearOfTouch(float dx);   // Event/HostGlue.cpp
// How far down the score goes, to be under the touch controls' top row
float HudUnderTouch();   // Event/HostGlue.cpp
// For parts that can be on either side: picks the side from x
inline float HudDxAt(float x) { return HudDx(x < 320.0f ? -1 : 1); }
inline float HudDyAt(float y) { return HudDy(y < 240.0f ? -1 : 1); }

// Writes a quad moved by dx, and by HudDy of the end it is at. mode is CQuadBatch::WriteQuad's: 0 four corners, 1 two,
// 2 three.
inline HRESULT HudWriteQuad(CQuadBatch * quad, const MenuVertex * source, UINT mode, float dx, float down = 0.0f) {
	MenuVertex moved[4];
	int count = mode == 0 ? 4 : mode == 1 ? 2 : 3;
	float dy = HudDyAt(source[0].y) + down;
	for (int i = 0; i < count; i++) {
		moved[i] = source[i];
		moved[i].x += dx;
		moved[i].y += dy;
	}
	return quad->WriteQuad(moved, mode);
}

// Moves a 3D part at the top (the can, the pictures beside it) at depth z by dx pixels
inline void HudTranslate(float dx, float z) {
	float dy = HudDy(-1), unit = z * g_projectionBuffer.m[2][3] / 320.0f;
	if (dx != 0.0f) TranslateX(dx * unit);
	if (dy != 0.0f) TranslateY(-dy * unit);
}

#endif
