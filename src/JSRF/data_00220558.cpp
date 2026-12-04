/* JSRF Decompilation: JSRF/data_00220558.cpp
Data only: tables used from several objects, between the data of two others.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)

#include <xtl.h>
#include "Hud/DigitCounter.hpp"
#include "Hud/CSlotGlyphs_MAYBE.hpp"
#include "Hud/TrickName.hpp"
#include "Hud/CTickGauge.hpp"


// Address: 0x00220498
HudCell g_hudCells[6] = {
	{ 393.0f, 40.0f, { 0.0039f, 0.5898f, 0.0273f, 0.668f }, 6.0f, 20.0f },
	{ 399.0f, 40.0f, { 0.0273f, 0.5898f, 0.043f, 0.668f }, 4.0f, 20.0f },
	{ 583.0f, 40.0f, { 0.043f, 0.5898f, 0.0625f, 0.668f }, 5.0f, 20.0f },
	{ 321.0f, 36.0f, { 0.0039f, 0.5898f, 0.0273f, 0.668f }, 6.0f, 12.0f },
	{ 327.0f, 36.0f, { 0.0273f, 0.5898f, 0.043f, 0.668f }, 4.0f, 12.0f },
	{ 447.0f, 36.0f, { 0.043f, 0.5898f, 0.0625f, 0.668f }, 5.0f, 12.0f }
};

extern float g_playerHudOffsets_MAYBE[20][3];
// Address: 0x00220558
float g_playerHudOffsets_MAYBE[20][3] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -271.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -271.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -160.0f, 228.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -271.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -271.0f, 238.0f, 0.0f }, { 0.0f, 238.0f, 0.0f } };

extern float g_variantWidthScales_MAYBE[24];
// Address: 0x00220648
float g_variantWidthScales_MAYBE[24] = { 0.64f, 0.46f, 0.64f, 0.82f, 0.82f, 0.82f, 0.64f, 0.82f, 0.64f, 0.82f, 0.46f, 0.46f, 0.82f, 0.46f, 0.28f, 1.0f, 0.82f, 0.28f, 0.46f, 0.64f, 1.0f, 0.64f, 1.0f, 1.0f };

extern HudGlyph g_hudDigitGlyphs[10];
// Address: 0x002206A8
HudGlyph g_hudDigitGlyphs[10] = {
	{ 0.0f, 0.1055f, 0.0625f, 0.1797f },
	{ 0.0625f, 0.1055f, 0.125f, 0.1797f },
	{ 0.125f, 0.1055f, 0.1875f, 0.1797f },
	{ 0.1875f, 0.1055f, 0.25f, 0.1797f },
	{ 0.25f, 0.1055f, 0.3125f, 0.1797f },
	{ 0.3125f, 0.1055f, 0.375f, 0.1797f },
	{ 0.375f, 0.1055f, 0.4375f, 0.1797f },
	{ 0.4375f, 0.1055f, 0.5f, 0.1797f },
	{ 0.5f, 0.1055f, 0.5625f, 0.1797f },
	{ 0.5625f, 0.1055f, 0.625f, 0.1797f }
};

extern HudGlyph g_hudSlotGlyphs[11];
// Address: 0x00220748
HudGlyph g_hudSlotGlyphs[11] = {
	{ 0.0f, 0.0f, 0.0977f, 0.1055f },
	{ 0.0977f, 0.0f, 0.1953f, 0.1055f },
	{ 0.1953f, 0.0f, 0.293f, 0.1055f },
	{ 0.293f, 0.0f, 0.3906f, 0.1055f },
	{ 0.3906f, 0.0f, 0.4883f, 0.1055f },
	{ 0.4883f, 0.0f, 0.5859f, 0.1055f },
	{ 0.5859f, 0.0f, 0.6719f, 0.1055f },
	{ 0.6836f, 0.0f, 0.7813f, 0.1055f },
	{ 0.7813f, 0.0f, 0.8789f, 0.1055f },
	{ 0.8789f, 0.0f, 0.9766f, 0.1055f },
	{ 0.0f, 0.1797f, 0.1836f, 0.2734f }
};

extern HudGlyph g_hudFrameGlyph;
// Address: 0x002207F8
HudGlyph g_hudFrameGlyph = { 0.1797f, 0.1797f, 0.5f, 0.25f };
