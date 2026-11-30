/* JSRF Decompilation: JSRF/Actor/TrackCarMethods.hpp
Declarations for the last methods of the action with vtable 0x001CD6E8
(CTrackCar, declared in TrackCarGroup.hpp), 0x000AD7C0-0x000ADE88. They
belong to the object that TrackCarGroup starts (its constructor at 0x000AD4B0
and scalar deleting destructor at 0x000AD7A0 are claimed there); the two files
are to be merged.
*/

#ifndef TRACKCARMETHODS_HPP
#define TRACKCARMETHODS_HPP

#include "TrackCarGroup.hpp" // CTrackCar, CCarGroup
#include "../Effect/CShards.hpp" // PlayObjectSound
#include "../Player/PlayerHelpers.hpp" // vNorm
#include "../../MUSASHI/MMatrix.hpp"

float __fastcall vNormSquared(D3DVECTOR * v);

#endif
