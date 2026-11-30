/* The overlay with the character portraits of the character page of the mission menu (vtable 0x001D2BB0,
CharacterPortraits). */
#ifndef CCHARACTERPORTRAITS_HPP
#define CCHARACTERPORTRAITS_HPP

#include "../Event/Action.hpp"


// Overlay with the character portraits of the character page (vtable 0x1D2BB0)
struct CCharacterPortraits : CActBase {
	int              cur;          // 0x44, selected item
	int              prev;         // 0x48
	Progress * frames[2];    // 0x4C
	Progress * portraits[24]; // 0x54
	D3DVECTOR        position;     // 0xB4
	BYTE             pad_0xC0[8];
	int              state;        // 0xC8
	DWORD            stateTimer_MAYBE;
	Progress * cursor;       // 0xD0
	Motion * cursorAnim;   // 0xD4
	float            cursorFrame;  // 0xD8
	Progress * background_MAYBE;
	float            blend;        // 0xE0
	float            blendStep;    // 0xE4

	CCharacterPortraits(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CCharacterPortraits();
	virtual void Exec0Default();
	virtual void Exec0CoveredPause();
	virtual void DrawListCoveredPause(unsigned pass);
	void Exec0Event() { Exec0Default(); }
	void Exec0FreezeCam() { Exec0Default(); }
};

#endif
