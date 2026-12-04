/* JSRF Decompilation: JSRF/data_00222688.cpp
Data only: tables used from several objects, between the data of two others.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)
#include "Menu/CPausePage.hpp"


// Address: 0x00222520
D3DVECTOR g_pausePositionsJapanese[6] = {
	{ 32.0f, -26.652645f, -8.860849f },
	{ 32.0f, -29.552643f, -8.860849f },
	{ 32.0f, -32.45268f, -8.860849f },
	{ 32.0f, -35.352684f, -8.860849f },
	{ 32.0f, -38.25265f, -8.860849f },
	{ 32.0f, -18.5526f, -8.860849f }
};

// Address: 0x00222568
D3DVECTOR g_pausePositionsEnglish[6] = {
	{ 32.0f, -27.071745f, -8.860849f },
	{ 32.0f, -29.971756f, -8.860849f },
	{ 32.0f, -32.87175f, -8.860849f },
	{ 32.0f, -35.771736f, -8.860849f },
	{ 32.0f, -38.671726f, -8.860849f },
	{ 32.0f, -19.37172f, -8.860849f }
};

// Address: 0x002225B0
D3DVECTOR g_pausePositionsFrench[6] = {
	{ 32.0f, -27.071745f, -8.860849f },
	{ 32.0f, -29.971756f, -8.860849f },
	{ 32.0f, -32.87175f, -8.860849f },
	{ 32.0f, -35.771736f, -8.860849f },
	{ 32.0f, -38.671726f, -8.860849f },
	{ 32.0f, -19.37172f, -8.860849f }
};

// Address: 0x002225F8
D3DVECTOR g_pausePositionsGerman[6] = {
	{ 32.0f, -27.071745f, -8.860849f },
	{ 32.0f, -29.971756f, -8.860849f },
	{ 32.0f, -32.87175f, -8.860849f },
	{ 32.0f, -35.771736f, -8.860849f },
	{ 32.0f, -38.671726f, -8.860849f },
	{ 32.0f, -19.37172f, -8.860849f }
};

// Address: 0x00222640
D3DVECTOR g_pausePositionsSpanish[6] = {
	{ 32.0f, -27.071745f, -8.860849f },
	{ 32.0f, -29.971756f, -8.860849f },
	{ 32.0f, -32.87175f, -8.860849f },
	{ 32.0f, -35.771736f, -8.860849f },
	{ 32.0f, -38.671726f, -8.860849f },
	{ 32.0f, -19.37172f, -8.860849f }
};

// Layout: stand-in (externs of the five tables behind their definitions)
extern D3DVECTOR g_pausePositionsJapanese[6];
extern D3DVECTOR g_pausePositionsEnglish[6];
extern D3DVECTOR g_pausePositionsFrench[6];
extern D3DVECTOR g_pausePositionsGerman[6];
extern D3DVECTOR g_pausePositionsSpanish[6];
// Address: 0x00222688
D3DVECTOR * g_pausePositions[5] = {
	g_pausePositionsJapanese,
	g_pausePositionsEnglish,
	g_pausePositionsFrench,
	g_pausePositionsGerman,
	g_pausePositionsSpanish
};
