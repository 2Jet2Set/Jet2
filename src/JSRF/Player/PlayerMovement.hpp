/* JSRF Decompilation: JSRF/Player/PlayerMovement.hpp
Declarations for the CPlayer methods 0x0008E130-0x0009063F.
*/

#ifndef PLAYERMOVEMENT_HPP
#define PLAYERMOVEMENT_HPP

#include "PlayerMethodsTwo.hpp"

#include "PlayerEffects.hpp" // CPickupEffect

extern GraffitiSoulList g_graffitiSoulList;

void createMysteryTapeCollectView(DWORD dwTapeID);
void createGraffitiSoulCollectView(CActBase * lpParent, DWORD dwSoulID);
void SetWindowValues_MAYBE(UINT ActID, UINT type, int first, int second, int third);
void MakeWindowThrowOrFall(UINT ActID, int type, int modelKind, float throwAngle);
BOOL GiveActiveFlag(UINT controllerIndex, int team, UINT flagIndex);

extern D3DVECTOR g_bodyPoint6Offset_MAYBE;

#endif
