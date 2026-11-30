/* JSRF Decompilation: JSRF/Hud/CUnframedTransmission.hpp
Declarations for the object at 0x000FB300 (see CUnframedTransmission.cpp): the action
CUnframedTransmission (vtable 0x001D1B20, 17 slots, 0xE4 bytes), a transmission window
that shows no frame: it says the text of one entry of the transmission table of
the language (DJKTransmissionInfo) in a message box (CTextBox) and plays its
sound or voice line. It derives from CMessageWindow (CMessageWindow), like the
window of CFramedTransmission, and the mission manager child makes it where that
one is not wanted.
*/

#ifndef CUNFRAMEDTRANSMISSION_HPP
#define CUNFRAMEDTRANSMISSION_HPP

#include "CFramedTransmission.hpp" // DJKTransmissionInfo, the sound queue, CMessageWindow
#include "../Sound/CharacterSoundTables.hpp"

// More of the sound queue (cdecl)
BOOL StopSoundOfBank(UINT id, UINT index);
BOOL IsSoundPlaying(int handle);

struct CUnframedTransmission : CMessageWindow {
	Progress *    sprite;         // 0x90, FileGet(eFILETYPE_SPRNORM, 0, 1, 0)
	UINT                state;          // 0x94
	UINT                unused_0x98;
	D3DVECTOR           position;       // 0x9C, g_defaultPosition_MAYBE
	UINT                pad_0xA8[3];
	char *              text;           // 0xB4, copy of the text of the row
	UINT                priority;       // 0xB8, field 0xC of the row
	UINT                namePosition;   // 0xBC, 0 to 2 from NamePosition
	ePLAYERCHARID       character;      // 0xC0, someCharIdMapping[...]
	UINT                secondRow;      // 0xC4, constructor argument 7
	UINT                counter;        // 0xC8
	eACTID              messageBox;     // 0xCC, the message box that shows the text
	int                 nextIndex;      // 0xD0, the row that RequestRow asks for
	UINT                nextPriority;   // 0xD4
	int                 nextCharacter;  // 0xD8
	UINT                nextSecondRow;  // 0xDC
	int                 sound;          // 0xE0, the sound queued by playSound

	CUnframedTransmission(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CActBase ** kind, int row, int characterIndex, UINT secondRow);   // 0x000FB870
	virtual ~CUnframedTransmission();                                       // 0x000FB300, scalar deleting destructor 0x000FB9D0
	virtual void Exec0Default();                                   // 0x000FB9F0
	virtual void DrawListDefault(unsigned phase);                // 0x000FB380
	virtual void RequestEnd();                                   // slot 16, 0x000FB530

	// Inline slots
	void Exec0Event()          { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void RequestRow(int index, int character, UINT secondRow);
	UINT GetField();
	int  NamePosition(int index);
	void CopyRowText(int characterIndex);
};

#endif
