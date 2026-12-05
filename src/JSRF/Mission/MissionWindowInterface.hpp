/* JSRF Decompilation: JSRF/Mission/MissionWindowInterface.hpp
Declarations for the functions at 0x00106B90-0x00107480 (see MissionWindowInterface.cpp): the
interface to the windows of the mission manager (the actions 0x115E-0x1162, one for each
player and the shared one; class CMissionWindow, vtable 0x001D2020, the next object). Each
function takes the id of a window, checks it against the range and calls a method of the
window.
*/

#ifndef MISSIONWINDOWINTERFACE_HPP
#define MISSIONWINDOWINTERFACE_HPP

#include "CMissionWindow.hpp"   // CMissionWindow, eCLEARTYPE
#include "CMission.hpp"   // CMission, MissionStats, CmdArg

void __cdecl SetWindowPartFlags(UINT ActID, UINT mask, int on);
void __cdecl SetWindowParts(UINT ActID, UINT mask, int make);
void __cdecl SetWindowEffectState(UINT ActID, UINT entry, D3DVECTOR * point, int on);
void __cdecl SetWindowEffectPart(UINT ActID, D3DVECTOR * point, int on);
void __cdecl MakeWindowCounter(UINT ActID, int part, int count, int total, int extra_MAYBE);
void __cdecl SetWindowMissionFigures(UINT ActID, UINT mode);
void __cdecl SetWindowValues_MAYBE(UINT ActID, UINT type, int first, int second, int third);
void __cdecl Clear(UINT ActID, eCLEARTYPE Type);
void __cdecl ShowWindowMenu(UINT ActID, int kind);
int  __cdecl IsWindowClearScreenGone(UINT ActID);
int  __cdecl MenuSelection_MAYBE(UINT textOverlayID_MAYBE);
void __cdecl UpdatePlayerWindowSprite(UINT playerId, UINT key, UINT operation);
void __cdecl UpdateWindowSprite(UINT ActID, UINT key, D3DVECTOR * point, UINT operation);
void __cdecl StartWindowCanAnimation(UINT ActID);
void __cdecl UseCanPowerUp(UINT ActID, int count);
void __cdecl MakeWindowThrowOrFall(UINT ActID, int type, int modelKind, float throwAngle);
void __cdecl FadeWindowPictures(UINT ActID, int direction);
BOOL __cdecl IsWindowPictureFadeDone(UINT ActID);

// The mission script commands that go through the windows and the overlays (CmdArg is in
// CMission.hpp; this unit declares its own copy, see the .cpp)
union CmdArg;
void showOverlay1(CmdArg * args);
void __cdecl SetPlayerOverlayFlag(CmdArg * args, int flag);
void showOverlay2(CmdArg * lpArg);
void __cdecl ScriptFade(CmdArg * args, int flag);

#endif
