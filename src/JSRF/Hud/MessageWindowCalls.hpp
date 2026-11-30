/* JSRF Decompilation: JSRF/Hud/MessageWindowCalls.hpp
Declarations for the object at 0x000FEA80 (see MessageWindowCalls.cpp): the global
functions that find the mission manager's drawing children by id and call a
method of them.
*/

#ifndef MESSAGEWINDOWCALLS_HPP
#define MESSAGEWINDOWCALLS_HPP

#include "CMessageWindowManager.hpp" // CMessageWindowManager
#include "../Mission/MissionOverlay.hpp" // CMissionOverlay, eOVERLAY2
#include "../Menu/PauseWindow.hpp"


// Calls CMessageWindowManager::ShowKindMessage on the action 0x1165
void setShowText(int kind, int iconCharacter, UINT charDelay, char * str, int canSkip);
void ShowMessageWithResponses(int kind, int iconCharacter, UINT charDelay, char * str, BOOL canSkip, int * choices);

// Call methods of the action 0x1163: SetObjects, SetKinds, ShowOverlay2 and AddPoint
void SetManagerObjects(int kinds, DWORD unused, int make);
void SetManagerKinds(UINT kinds, int on);
void ShowOverlay2Sub(eOVERLAY2 Type, UINT unused1, UINT unused2, int unused3);
void MakePauseWindow(int kind_MAYBE);
DWORD uncoveredPauseClosed_MAYBE();
void AddManagerPoint(int pointId_MAYBE, D3DVECTOR * position);

#endif
