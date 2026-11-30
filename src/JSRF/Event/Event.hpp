/* JSRF Decompilation: JSRF/Event/Event.hpp
The event that plays a cut scene (0x64 bytes, CEventCamera, beside its children CEventCamera and CEventPlayer); the
mission makes it for its event commands. */

#ifndef EVENT_HPP
#define EVENT_HPP

#include "Action.hpp"

// Starts the event: CEventCamera first, then CEventPlayer when the event id is
// not negative (id 0x1DDC and 0x1DDD)
struct Event : CActBase {
	DWORD reserved_MAYBE;
	int   eventId;     // 0x48
	DWORD pad_0x4C[6];

	Event(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int eventId);   // 0x00024240
	virtual ~Event();                                                          // 0x00024330, scalar deleting destructor 0x000243D0
};

#endif
