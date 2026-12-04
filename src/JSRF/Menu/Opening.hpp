/* JSRF Decompilation: JSRF/Menu/Opening.hpp
Types of the object at 0x0007E2F0-0x0007E824: Opening, the screen that shows the start logos, and the
COM views it needs.
*/

#ifndef OPENING_HPP
#define OPENING_HPP

#include "../Event/Action.hpp"
#include "../Files/Language.hpp"
#include "../../MUSASHI/CDrawFactory.hpp"
#include "../Files/CFileLoader.hpp"

#include "../../MUSASHI/CQuadBatch.hpp"

struct CDrawFactory;
extern CDrawFactory * g_drawFactory;

// The folded body LTCG::GetFirstDWORDMember (0x000149D0, mov eax,
// [ecx]) called on g_Language (Language::Get is another copy of it)
// Layout: stand-in (a class made up to call the folded getter on g_Language under another name)
struct LanguageGetter {
	DWORD GetFirstDWORDMember();
};

// The start logos (size 0xBC)
struct Opening : CDrawBase {
	UINT                 logoDisplayState;         // 0x98, logo = state / 3, step = state % 3
	UINT                 logoSustainedFramecount;  // 0x9C
	BOOL                 skipAttempted;            // 0xA0
	BOOL                 cacheCounterSet;          // 0xA4
	int                  creditsTexKey;            // 0xA8
	int                  legalTexKey;              // 0xAC
	eLANGUAGE           language;                 // 0xB0
	UINT                 adxLogoBufIndex;          // 0xB4
	CQuadBatch * quads;

	Opening(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~Opening();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	virtual void DrawListFreezeCam(unsigned); // inline, folded into 0x00011C80
};

void StartLogos(struct CActSequence* lpSeq);

#endif
