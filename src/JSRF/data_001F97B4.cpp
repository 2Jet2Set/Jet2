/* JSRF Decompilation: JSRF/data_001F97B4.cpp
Data only: the draw function tables of Progress and the vertex shader constants behind them. In the original they
start right behind CXboxSaveManager's global, which the compiler puts last in the .data of its object, so they are
the .data of the object that follows it; the code that reads them is in Progress.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)

#include "Effect/CLensFlare.hpp"

// Address: 0x001F97B4
// Draw functions of Progress slot 5 by +0x10
void (Progress::* g_progressDrawFuncs[7])(Motion * anim, float frame) = {
	&Progress::DrawMode0,
	&Progress::DrawMode1,
	&Progress::DrawMode2,
	&Progress::DrawMode3,
	&Progress::DrawMode3,
	&Progress::DrawMode5,
	&Progress::DrawMode6,
};

// Address: 0x001F97D0
// Draw functions of Progress slot 6 by +0x10
void (Progress::* g_progressDrawAtFuncs[6])(Progress * other) = {
	&Progress::DrawAtMode0,
	&Progress::DrawAtMode1,
	&Progress::DrawAtMode2,
	&Progress::DrawAtMode3,
	&Progress::DrawAtMode3,
	&Progress::DrawAtMode5,
};

// Vertex shader constants: (1024, 1, 0, 0.5)
// Address: 0x001F97E8
float g_secondBufferConstants[4] = { 1024.0f, 1.0f, 0.0f, 0.5f };

// Address: 0x001F97F8
// Vertex shader constants: (1024, 1, 0, 0.5), as g_secondBufferConstants
float g_colourShaderConstants[4] = { 1024.0f, 1.0f, 0.0f, 0.5f };
