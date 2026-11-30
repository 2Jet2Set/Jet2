/* JSRF Decompilation: JSRF/Mission/Countdown.hpp
Declarations for the object at 0x0010E120 (see Countdown.cpp): the action CCountdown
(vtable 0x001D23B0, 16 slots), the "3, 2, 1, go" of a mission: four sprites that appear one
after the other, shrink while they fade in and are tinted by their alpha. It only runs in the Default
and UncoveredPause states.
*/

#ifndef COUNTDOWN_HPP
#define COUNTDOWN_HPP

#include "../Hud/CTickGauge.hpp"   // the HUD cells and the sprite types
#include "CMissionWindow.hpp"   // CMissionWindow (the creator of the mission manager parts)

// Voice queries also declared by CFramedTransmission.hpp; including that header here
// would redeclare a mission-manager stub reached through the resource headers.
UINT GetVoiceLine1State();
void playVoiceLine(UINT voiceLineId);

struct CCountdown : CActBase {
	int                flags;          // 0x44, constructor argument 5: bit 31 tells the parent when it ends
	DWORD              reserved_MAYBE;       // 0
	D3DVECTOR          position;       // 0x4C, g_defaultPosition_MAYBE
	UINT               mode;           // 0x58, constructor argument 4: 0 the countdown of the mission, 1 and 2 shorter versions
	Progress *   sprites[4];     // 0x5C, FileGet(eFILETYPE_SPRNORM, 0, 1, ...): 3, 2, 1, go (mode 0), the one word of mode 1 and 2
	Motion *   animations[4];  // 0x6C, FileGet(eFILETYPE_SPRNORM, 0, 2, ...)
	DWORD              frames_MAYBE[4];
	float              alpha[4];       // 0x8C, how visible each sprite is
	float              size[4];        // 0x9C, 1 at first; the sprite is drawn at size * 3 + 1.5 while it fades in
	int                index;          // 0xAC, the sprite that is shown
	int                state;          // 0xB0, 0 starts, 1 waits for the voice line, 2 shows, 3 waits, 4 fades out, 5 ends
	UINT               counter;        // 0xB4

	CCountdown(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, int mode, UINT flags);   // 0x0010E120
	virtual ~CCountdown();                                         // 0x0010E2C0, scalar deleting destructor 0x0010E8D0
	virtual void Exec0Default();                                   // 0x0010E2D0
	virtual void DrawListDefault(unsigned phase);                // 0x0010E750

	// Inline slots (the other states do nothing, except that the uncovered pause runs the default ones)
	void Exec0UncoveredPause();
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
