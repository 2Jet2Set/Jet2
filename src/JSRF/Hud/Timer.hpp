/* JSRF Decompilation: JSRF/Hud/Timer.hpp
Types of the object at 0x0006E910-0x0006F9DF: Timer (g_timer), helpers that relocate loaded files and
manage CMGameGL texture handles, CMessageBox (the message box) with
ShowMessage and its callers, and CSysPortalManager (CSysPortalManager.hpp).
*/

#ifndef TIMER_HPP
#define TIMER_HPP

#include "../Event/Action.hpp"
#include "../Mission/RacePathManager.hpp" // SegmentRecord, TrianglePlane, ioMessages, g_activeController_MAYBE
#include "../Menu/CUncoveredPauseMenu.hpp" // Progress, drawTextEx, TextStringWidth
#include "../../MUSASHI/MMatrix.hpp"
#include <xtl.h>
#include "../Actor/CSysPortalManager.hpp"

// Timer (data type CTimer, vtable 0x001CC620, global g_timer
// 0x0020CC48): the performance counter frequency
struct Timer {
	DWORD         unused_0x04;
	LARGE_INTEGER frequency; // 0x08, set by initPerformanceCounter (0x0018AF70)

	Timer();
	virtual ~Timer();

	void calculateElapsedTime(LARGE_INTEGER * out, LARGE_INTEGER start, LARGE_INTEGER end);
};
extern Timer g_timer;

// Relocation and texture handle helpers (stdcall; RelocateModels and
// RelocateEntries are also declared in RacePathManager.hpp)
int __stdcall CreateGLHandle(void * material);
void __stdcall ReleaseGLHandle(UINT handle);
void  __stdcall RelocateCameraMotion(void * data);
void * __stdcall AllocAligned16(UINT size);
void  __stdcall FreeAligned16(void * block);

#include "../Player/Motion.hpp"
// CMessageBox (vtable 0x001CC660, 0xD0 bytes, action id
// 0x12B0): a message box made by ShowMessage
struct CMessageBox : CDrawBase {
	UINT             flags;      // 0x98
	int              controller; // 0x9C, -1: any controller dismisses
	char *           message;    // 0xA0
	Progress * sprites[3]; // 0xA4, FileGet(eFILETYPE_SPRNORM, 0, 1, 0xFA, 0x69, 0x6A)
	Motion *   anim;       // 0xB0, FileGet(eFILETYPE_SPRNORM, 0, 2, 0x11)
	float            frame;      // 0xB4
	int              timeout;    // 0xB8, frames, -1: none
	D3DVECTOR        position;   // 0xBC
	int              state;      // 0xC8
	int              timer;      // 0xCC

	CMessageBox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, char * message, int timeout, UINT flags, int controller);
	virtual ~CMessageBox();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned phase);
	virtual void Exec0Event();                         // inline, folded into 0x000AECC0
	virtual void DrawListEvent(unsigned phase);        // inline, folded into 0x000B3DE0
	virtual void Exec0CoveredPause();                  // inline, folded into 0x000AECC0
	virtual void DrawListCoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
	virtual void Exec0FreezeCam();                     // inline, folded into 0x000AECC0
	virtual void DrawListFreezeCam(unsigned phase);    // inline, folded into 0x000B3DE0
	virtual void Exec0UncoveredPause();                // inline, folded into 0x000AECC0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0

	void CheckAnyPadInput();
	void CheckOwnerPadInput();
	void setMessage(char * msg, int timeout, UINT flags, int controller);
};

BOOL IsMessageBoxAbsent();
void ShowMessage(char * msg, int timeout, DWORD flags, int controller);
void showInsufficientMemory(int controller);
void showUnableToLoadGraffiti(int controller);
void showReconnectNMessage(UINT controllerId);
void showReconnectNAndStartMessage1(UINT controllerId);
void showReconnectNAndStartMessage2(UINT controllerId);
void showReconnectControllerMessage();
void showCharacterJoinMessage(int character, int controller);
void ShowProblemWithDisc();

// A portal (0x74 bytes): two planes and the position it leads to
struct Portal {
	TrianglePlane   a;           // 0x00
	TrianglePlane   b;           // 0x30
	D3DVECTOR       destination; // 0x60
	Portal * *  prevNext;    // 0x6C
	Portal *    next;        // 0x70
};

#include "../Actor/PortalMember.hpp"
extern CSysPortalManager g_PortalManager;

// Dot product (fastcall)
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);

// Character names and the "has joined you" format per language
extern char ** charNames[5];
extern char *  hasJoinedYou[5];

#endif
