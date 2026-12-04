/* JSRF Decompilation: JSRF/data_0022C960.cpp
Data only: tables used from several objects, between the data of two others.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)
#include "Menu/CVersusTagCamera.hpp"


extern VsRect g_vsTagRects[5];

// Address: 0x0022CA00
VsRect g_playerBarRects[3] = {
	{ 133.0f, 95.0f, 216.0f, 123.0f },
	{ 226.0f, 95.0f, 311.0f, 123.0f },
	{ 320.0f, 95.0f, 524.0f, 123.0f }
};

// Address: 0x0022CA30
VsPoint g_tagPagePositions[5] = {
	{ 87.0f, 45.0f },
	{ 167.0f, 45.0f },
	{ 247.0f, 45.0f },
	{ 342.0f, 45.0f },
	{ 453.0f, 45.0f }
};

// Address: 0x0022CA58
VsSize4 g_tagQuadSizes[5] = {
	{ 32.0f, 32.0f, 0.03125f, 0.03125f },
	{ 32.0f, 32.0f, 0.03125f, 0.03125f },
	{ 48.0f, 32.0f, 0.046875f, 0.03125f },
	{ 64.0f, 32.0f, 0.0625f, 0.03125f },
	{ 128.0f, 32.0f, 0.125f, 0.03125f }
};

// Address: 0x0022CAA8
VsPoint g_tagPictureStarts[5] = {
	{ 0.0f, 0.0f },
	{ 0.03125f, 0.0f },
	{ 0.0625f, 0.0f },
	{ 0.125f, 0.0f },
	{ 0.1875f, 0.0f }
};

// Address: 0x0022CAD0
VsPoint g_tagPictureSteps[5] = {
	{ 0.0f, 0.03125f },
	{ 0.0f, 0.03125f },
	{ 0.0f, 0.03125f },
	{ 0.0f, 0.03125f },
	{ 0.0f, 0.03125f }
};
