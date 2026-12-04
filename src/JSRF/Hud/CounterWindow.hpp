/* JSRF Decompilation: JSRF/Hud/CounterWindow.hpp
Declarations for the object at 0x000FFB90 (see CounterWindow.cpp): the action
CCounterWindow (vtable 0x001D1CB0), the counter of collected souls that is shown
beside a window of the mission manager, three groups of digit sprites and a
label.
*/

#ifndef COUNTERWINDOW_HPP
#define COUNTERWINDOW_HPP

#include "../Menu/CClearScreen.hpp"   // CMissionWindow, MenuVertex, and EffectModel.hpp
#include "CTextBox.hpp"   // drawText, WriteDigits, rint

extern BOOL g_alphaBlendEnabled;

#include "HudQuad.hpp"

// A position in the tables of the glyphs: x, and a y that nothing reads
struct GlyphPosition {
	float x;
	float y;
};

#include "HudGlyph.hpp"
// The glyphs at 0x002206A8, the y of the row of the window by its kind (8 bytes each) at 0x00220B1C
extern HudGlyph g_hudDigitGlyphs[];
extern float g_textRowPositions_MAYBE[45][2];
// Layout: stand-in (a macro that views the table shifted by one float and cast to rows, to read its second column)
#define g_textRowYs_MAYBE ((float (*)[2])((float *)g_textRowPositions_MAYBE + 1)) // the second column of the same table

#include "CCounterWindow.hpp"

#endif
