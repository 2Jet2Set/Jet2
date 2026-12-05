/* JSRF Decompilation: JSRF/Hud/CMessageWindow.hpp
Declarations for the object at 0x000FD870 (see CMessageWindow.cpp): the action
CMessageWindow (vtable 0x001D1BA8, 17 slots, 0x90 bytes), the part of a
transmission window that the windows of CFramedTransmission and CUnframedTransmission share.
It keeps a copy of a text and a sprite, and while it runs it makes a message
box (CTextBox) of the kind given in row and waits for its flags.
*/

#ifndef CMESSAGEWINDOW_HPP
#define CMESSAGEWINDOW_HPP

#include "../Event/Action.hpp"
#include "../Menu/CUncoveredPauseMenu.hpp" // Progress, g_defaultPosition_MAYBE
#include "CTextBox.hpp" // CTextBox, printableStrLen
#include "CMessageWindowManager.hpp" // CMessageWindowManager
#include "../Menu/CCharacterIcon.hpp" // CCharacterIcon, made by the constructor for the type 0
#include "../../MUSASHI/MMatrix.hpp"

struct CMessageWindow : CActBase {
	char *            text;         // 0x44, copy of the text, made with printableStrLen
	Progress *  sprite;       // 0x48, FileGet(eFILETYPE_SPRNORM, 0, 1, 0 or 1)
	D3DVECTOR         position;     // 0x4C, g_defaultPosition_MAYBE
	BYTE              pad_0x58[0x64 - 0x58];
	UINT              state;        // 0x64
	UINT              counter;      // 0x68
	UINT              charDelay;    // 0x6C, constructor argument 6
	UINT              canSkip;      // 0x70, constructor argument 8
	int *             choices;      // 0x74, constructor argument 9, the choices of the text box
	UINT              spriteChild;  // 0x78, id of the action that SetSpriteChild made
	int               row;          // 0 to 5 the kind of the message box; the windows use it as the row
	UINT              flags;        // 0x80
	UINT              unused_0x84;
	eACTID            messageBox;   // 0x88, id of the message box
	int               iconCharacter; // constructor argument 5, the character of the icon

	CMessageWindow(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, int iconCharacter, UINT charDelay, char * str, BOOL canSkip, int * choices);   // 0x000FD870
	virtual ~CMessageWindow();                                       // 0x000FD9B0, scalar deleting destructor 0x000FDF10
	virtual void Exec0Default();                                   // 0x000FDA20
	virtual void DrawListDefault(unsigned phase);                // 0x000FDCD0
	virtual void RequestEnd();                                   // slot 16

	// Inline slots
	void Exec0Event()          { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void RequestNextLine();
	void SetSpriteChild(int enabled);
};

#endif
