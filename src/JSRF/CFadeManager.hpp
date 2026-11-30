/* The screen fade CFadeManager (action id 6, vtable 0x001C4D10, 0xC4 bytes, CFadeManager and
FadeManagerExec): fades the screen from one colour to another. */
#ifndef CFADEMANAGER_HPP
#define CFADEMANAGER_HPP

#include "Action.hpp"
#include "../MUSASHI/MMatrix.hpp"

struct CFadeManager : CDrawBase {
	D3DVECTOR4 m_fStartColour;     // 0x98, (a, r, g, b)
	D3DVECTOR4 m_fEndColour;       // 0xA8
	float      m_fSpeed;           // 0xB8
	DWORD      m_dwCurrentColour;  // 0xBC
	BOOL       m_bDontFade;        // 0xC0, the colour is set, not fading

	virtual ~CFadeManager();                          // 0x000243F0, scalar deleting destructor 0x000246E0
	void SetStartColour(DWORD packed);
	void SetEndColour(DWORD packed, float fSpeed);
	DWORD packVec4(D3DVECTOR4 * v);                 // folded into PlayerCamera::packVec4 (0x000A4CF0)

	void Exec0Default();
	void DrawListDefault(unsigned);

	// execute in Event/CoveredPause/FreezeCam/UncoveredPause states as normal
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	// draw in Event/CoveredPause states as normal
	void DrawListEvent         (unsigned unknown) { DrawListDefault(unknown); }
	void DrawListCoveredPause  (unsigned unknown) { DrawListDefault(unknown); }

	CFadeManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

void SetFadeStartColour(DWORD packed);
void SetFadeEndColour(DWORD packed, float fSpeed);

#endif
