/* JSRF Decompilation: JSRF/CGizaProgress_MAYBE.hpp
Classes of the object at 0x0003D790 (provisional name until evidence names the
object): CGizaProgress_MAYBE, a Progress with a lit, camera-faded look (the big
graffiti models the Misc file loader makes), and CLightingAction, the
lighting action of the mission manager (id 0x00E7), which sets the light
direction and the MUSASHI light vectors.
*/

#ifndef CGIZAPROGRESS_MAYBE_HPP
#define CGIZAPROGRESS_MAYBE_HPP

#include "RacePathManager.hpp" // Progress, GraphicsSettings
#include <xtl.h>

// A Progress with a larger body (vtable 0x001CA490, 0xA0 bytes); the Misc
// loader makes one. It draws with the vertex shader contexts of the rows at
// CMusashi 0x378, scaled by the distance from the camera and a flicker.
struct CGizaProgress_MAYBE : Progress {
	float baseAlpha_MAYBE;   // 0.94
	float fogFade_MAYBE;   // 0.6
	float scale;      // 0x7C, 20.0, multiplied by the flicker
	float meshScale_MAYBE;   // 1.0
	D3DVECTOR tint; // 0x84, (0, 0, -1), vertex shader constant 5
	DWORD unused_0x90;   // not set by the constructor
	float meshBlend_MAYBE;   // 1.0
	float flicker;    // 0x98, from g_fRng every third draw
	UINT  frame;      // 0x9C, draws since the flicker changed

	CGizaProgress_MAYBE();

	virtual void Create(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes);
	virtual void DrawAt(Progress * other);

	void DrawPartsByMaterial(Progress * other);
	void MakeWholeBuffer(ProgressNode * node, ProgressMesh * mesh);
};

#include "CLightingAction.hpp"

#endif
