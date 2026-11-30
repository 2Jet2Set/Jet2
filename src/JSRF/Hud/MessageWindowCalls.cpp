/* JSRF Decompilation: JSRF/Hud/MessageWindowCalls.cpp
Object 0x000FEA80-0x000FEC5F: eight global functions that find one of the
mission manager's drawing children by its id (0x1165 or 0x1163) and call a
method of it.

*/

#include "MessageWindowCalls.hpp"

// Address: 0x000FEA80
// Status: matching
void setShowText(int kind, int iconCharacter, UINT charDelay, char * str, int canSkip) {
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL) {
		manager->ShowKindMessage(kind, iconCharacter, charDelay, str, canSkip, NULL);
	}
}

// Address: 0x000FEAC0
// Status: matching
void ShowMessageWithResponses(int kind, int iconCharacter, UINT charDelay, char * str, BOOL canSkip, int * choices) {
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL) {
		manager->ShowKindMessage(kind, iconCharacter, charDelay, str, canSkip, choices);
	}
}

// Address: 0x000FEB00
// Status: matching
void SetManagerObjects(int kinds, DWORD unused, int make) {
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		manager->SetObjects(kinds, unused, make);
	}
}

// Address: 0x000FEB30
// Status: matching
void SetManagerKinds(UINT kinds, int on) {
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		manager->SetKinds(kinds, on);
	}
}

// Address: 0x000FEB60
// Status: matching
void ShowOverlay2Sub(eOVERLAY2 Type, UINT unused1, UINT unused2, int unused3) {
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		manager->ShowOverlay2(Type, unused1, unused2, unused3);
	}
}

// Address: 0x000FEB90
// Status: matching
// Makes the action 0x1168 (the pause window) as a child of the drawing child
// 0x1163 and covers the pause for the next frame.
void MakePauseWindow(int kind_MAYBE) {
	CActBase * manager = g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		g_lpActMan->setCoveredPauseNextFrame(TRUE);
		new CPauseWindow(manager, (eACTID)0x1168, (eACTFLAG)0x100, kind_MAYBE, 0);
	}
}

// Address: 0x000FEC10
// Status: matching
DWORD uncoveredPauseClosed_MAYBE() {
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		return manager->pauseWindowClosed;
	}
	return 0;
}

// Address: 0x000FEC30
// Status: matching
void AddManagerPoint(int pointId_MAYBE, D3DVECTOR * position) {
	CMissionOverlay * manager = (CMissionOverlay *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1163);
	if (manager != NULL) {
		manager->AddPoint(pointId_MAYBE, position);
	}
}
