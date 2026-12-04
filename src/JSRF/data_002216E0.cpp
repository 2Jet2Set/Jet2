/* JSRF Decompilation: JSRF/data_002216E0.cpp
Data only: tables used from several objects, between the data of two others.
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)

#include <xtl.h>
#include "Mission/MissionClock.hpp"


typedef void (CMissionClock::*MissionClockMethod)();
// Address: 0x002216E0
MissionClockMethod g_missionClockMethods[7] = {
	&CMissionClock::SetTimeFromTotal,
	&CMissionClock::SetTimeFromTotal,
	&CMissionClock::SetTimeFromCounter,
	&CMissionClock::SetTimeFromCounter,
	&CMissionClock::SetTimeFromTotal,
	&CMissionClock::SetTimeFromTotal,
	&CMissionClock::SetTimeFromTotal
};
