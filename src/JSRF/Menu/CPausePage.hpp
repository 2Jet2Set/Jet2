/* JSRF Decompilation: JSRF/Menu/CPausePage.hpp
Declarations for the object at 0x00114FD0 (see CPausePage.cpp): the action CPausePage
(vtable 0x001D2B68, 16 slots, 0x100 bytes), one page of the pause menu of a mission: a
background of sprites, the title of the page and up to five lines of text, each drawn on a
sprite that is greyed when the page does not offer it. It is created by the 0x1167 object
(CPauseScreen, PauseScreen) with the page number and a word of flags, and deletes
itself when that object is gone.
*/

#ifndef CPAUSEPAGE_HPP
#define CPAUSEPAGE_HPP

#include "../Effect/EffectModel.hpp"   // CEffectModel, Progress, Motion, Progress, FileGet
#include "CUncoveredPauseMenu.hpp"   // g_defaultPosition_MAYBE, g_Language, TextStringWidth
#include "../../MUSASHI/MMatrix.hpp"

#ifndef JSRF_EACTID_UNKNOWN_0x1167
#define JSRF_EACTID_UNKNOWN_0x1167
const eACTID eACTID_UNKNOWN_0x1167 = eACTID_PAUSESCREEN;   // the 0x1167 object (CPauseScreen)
#endif

// The texts of the pause menu by language: six strings per page (the title, then five lines)
extern char * (* g_pauseStrings[5])[84];
// By language: the positions of the grey marks of the lines (12 bytes each, the first is the title's),
// and the hint at the foot of the screen
extern D3DVECTOR * g_pausePositions[5];
extern char * g_backLineTexts[5];

void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);

struct CPausePage : CDrawBase {
	Progress *  background;     // 0x98, FileGet(eFILETYPE_SPRNORM, 0, 1, 4)
	Progress *  titleBar_MAYBE;       // 0x9C, 0x9F
	Progress *  linesFrame_MAYBE;       // 0xA0, 0xA1... drawn when the lines are
	Progress *  title;          // 0xA4, 0xA1
	Progress *  lines[5];       // 0xA8, 0xA2-0xA6
	Progress *  pageBorder_MAYBE;       // 0xBC, 0x9E
	Progress *  mark;           // 0xC0, 0xFF
	Progress *  iconSprite_MAYBE;       // 0xC4, 0x6B
	Motion *  anim;           // 0xC8, FileGet(eFILETYPE_SPRNORM, 0, 2, 0x12)
	float             frame;          // 0xCC
	Progress *  backdrop_MAYBE;       // 0xD0, 0x80
	DWORD             spare1_MAYBE;
	float             fadeMax_MAYBE;       // 1.0
	float             fadeMin_MAYBE;       // 0.5
	DWORD             unused_0xE0;
	int               page;           // 0xE4, constructor argument 4
	DWORD             flags;          // 0xE8, constructor argument 5: bit 25 greys the title, bits 26-30 the lines
	D3DVECTOR         position;       // 0xEC, g_defaultPosition_MAYBE
	DWORD             spare2_MAYBE;
	DWORD             spare3_MAYBE;

	CPausePage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int page, DWORD flags);   // 0x00115510
	virtual ~CPausePage();                                       // 0x00114FD0, scalar deleting destructor 0x00115750
	virtual void Exec0CoveredPause();                              // 0x00114FE0
	virtual void DrawListCoveredPause(unsigned phase);           // 0x00115030

	// Inline slots (the events and the frozen camera call Exec0Default; the frozen camera draws nothing)
	void Exec0Event()                    { Exec0Default(); }
	void Exec0FreezeCam()                { Exec0Default(); }
	void DrawListFreezeCam(unsigned)     { }
};

#endif
