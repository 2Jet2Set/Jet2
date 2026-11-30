/* The records of the table at 0x0021C270, which the 0x1167 object (PauseScreen) and the state machines of
HoverMember_MAYBE and HoverAnimations_MAYBE read. */
#ifndef SPECIALFLAGRECORD_HPP
#define SPECIALFLAGRECORD_HPP

#include <xtl.h>

// Record of the table at 0x0021C270 (23 records, 0x14 bytes): special flag
// numbers read by the constructor and FillStageItems
struct SpecialFlagRecord {
	DWORD presentFlag;  // flag tested by the constructor
	DWORD enableFlag;  // flag that enables the item
	DWORD bit31Flag;  // flag for bit 31 of the value, or -1
	DWORD bit25Flag;  // flag for bit 25
	DWORD bit30Flag;  // first of five flags for bits 30-26
};

#endif
