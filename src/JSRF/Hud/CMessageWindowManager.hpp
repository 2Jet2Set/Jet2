/* JSRF Decompilation: JSRF/Hud/CMessageWindowManager.hpp
Declarations for the object at 0x000FDF30 (see CMessageWindowManager.cpp): the action
CMessageWindowManager (vtable 0x001D1BF0, id 0x1165), which keeps the
transmission windows (id 6) and the message windows of the mission manager (ids 0
to 5) and the functions the missions call to show them.
*/

#ifndef CMESSAGEWINDOWMANAGER_HPP
#define CMESSAGEWINDOWMANAGER_HPP

#include "../Event/Action.hpp"
#include "../../MUSASHI/MMatrix.hpp"

// What a message window (CMessageWindow) is asked to say while the previous one still ends
struct PendingMessage {
	int         iconCharacter;    // 0xDC, constructor argument 5 of the window
	UINT        charDelay;   // 0xE0
	char *      text;        // 0xE4, copy of the string
	BOOL        canSkip;    // 0xE8
	int *       choices;    // 0xEC
	UINT        unused_0x14;
};

struct CMessageWindowManager : CDrawBase {
	UINT                              counter_MAYBE;
	UINT                              flags_MAYBE;
	UINT                              mode_MAYBE;
	eACTID                            windows[7];     // 0xA4, the window of each kind (6: the transmission window)
	int                               pending[7];     // 0xC0, the kind whose entry waits, or -1
	PendingMessage   entries[7];     // 0xDC
	int                               missionTable[5][16];   // 0x184, read by ReadMissionTable
	BYTE                              pad_0x2C4[0x344 - 0x2C4]; // CMissionManager allocates 0x344 bytes

	CMessageWindowManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x000FE740
	virtual ~CMessageWindowManager();                         // 0x000FDF30, scalar deleting destructor 0x000FE880
	virtual void DrawListDefault(unsigned phase);                // slot 3, the body of 0x000FEDC0 (see MissionOverlay.cpp)

	// Inline slots
	void Exec0Event()          { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListCoveredPause  (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase);
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void ShowTransmission(int row, int character, UINT secondRow, BOOL notInStory);
	void EndWindowOfKind(int kind);
	void DeleteWindows();
	void UpdateFirstWindow(int iconCharacter);
	void WindowEnded(int kind);
	UINT WindowState(int kind);
	void ShowKindMessage(int kind, int iconCharacter, UINT charDelay, char * str, BOOL canSkip, int * choices);
};

// Global functions of the same object (cdecl)
void playProfKClip(UINT clipID, UINT charID_MAYBE, UINT secondRow);
void EndWindow(int kind);
void ClearWindows();
void ReleaseSpeakerWindow(int iconCharacter);
void TurnPage(int kind);
int  GetWindowState(int kind);
UINT printableStrLen(char * text);
void MakeChoiceBox(int * answer, int * choice);

#endif
