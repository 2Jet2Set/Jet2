/* JSRF Decompilation: JSRF/Actor/CCarGroup.hpp
Declarations for the object at 0x000B3E10 (the action with vtable 0x001CD8C8,
CCarGroup, declared in TrackCarGroup.hpp with the cars it makes): the
helpers that find a place on a track, the constructor, destructor and scalar
deleting destructor, and the methods the cars call.
*/

#ifndef CCARGROUP_HPP
#define CCARGROUP_HPP

#include "TrackCarGroup.hpp" // CCarGroup, CTrackCar
#include "../Stage/CSysTagManager.hpp" // CStageObjectManager
#include "../../MUSASHI/MMatrix.hpp"

int rint(float x);

void * __stdcall AllocAligned16(UINT size);
void   __stdcall FreeAligned16(void * block);

// Makes a curve of count points of stride bytes (three floats each)

#endif
