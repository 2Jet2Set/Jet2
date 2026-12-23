/* Moves the in-game HUD to the window's edges on windows wider than 4:3.

The 640x480 picture sits in the middle of the window, and x below 0 or above 640 draws beside it. Each HUD part
adds HudDx of its side to its original x. The left side has the score and tricks, the right side the health, cans,
counters, lap and place.

HudDx also brings parts HUD_NEARER closer to the edge than the original's TV margin, but never by more than the
extra width on that side. Menus and splitscreen don't move. */
#ifndef HUDEDGE_HPP
#define HUDEDGE_HPP

#include "../Menu/CharacterGridMenu.hpp"   // MenuVertex, CQuadBatch
#include "../../MUSASHI/MMatrix.hpp"
#include "../../MUSASHI/MGameGL.hpp"

static const float HUD_NEARER = 24.0f;

// How far to move a part on a side (-1 left, 1 right), in 640x480 pixels
float HudDx(int side);   // Event/HostGlue.cpp
// The same for the port's own HUD (chat, race clock, gang shares, skip prompt), which keeps its distance from the
// edge. Also works in event scenes.
float HudWindowDx(int side);   // Event/HostGlue.cpp
// For parts that can be on either side: picks the side from x
inline float HudDxAt(float x) { return HudDx(x < 320.0f ? -1 : 1); }

// Writes a quad moved by dx. mode is CQuadBatch::WriteQuad's: 0 four corners, 1 two, 2 three.
inline HRESULT HudWriteQuad(CQuadBatch * quad, const MenuVertex * source, UINT mode, float dx) {
	MenuVertex moved[4];
	int count = mode == 0 ? 4 : mode == 1 ? 2 : 3;
	for (int i = 0; i < count; i++) {
		moved[i] = source[i];
		moved[i].x += dx;
	}
	return quad->WriteQuad(moved, mode);
}

// Moves a 3D part (the can, the pictures beside it) at depth z by dx pixels
inline void HudTranslate(float dx, float z) {
	if (dx != 0.0f) TranslateX(dx * z * g_projectionBuffer.m[2][3] / 320.0f);
}

#endif
