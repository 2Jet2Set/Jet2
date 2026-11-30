/* JSRF Decompilation: JSRF/Input/PadState.hpp
The state of one pad as CMusashi keeps it (0xB0 bytes, four from CMusashi + 0x14), copied whole from the controller
device and turned into the game's inputs by readInput: the sticks as integers of about +-10000, the buttons as three
words in which bit 7 of a byte means "pressed" (the analog buttons count from 0x80 on) and the hat angle in hundredths
of a degree (-1 when it is centered, and when the controller is not connected). */

#ifndef PADSTATE_HPP
#define PADSTATE_HPP

struct PadState {
	int   lStickX;       // 0x00
	int   lStickY;       // 0x04
	DWORD pad_0x08[4];
	int   rStickX;       // 0x18
	int   rStickY;       // 0x1C
	int   hat;           // 0x20
	DWORD pad_0x24[3];
	int   buttonsA;      // 0x30
	union {
		int  buttonsB;   // 0x34
		BYTE analog[4];  // two are the triggers: [2] left, [3] right
	};
	int   buttonsC;      // 0x38
	DWORD pad_0x3C[0x74 / 4];
};

#endif
