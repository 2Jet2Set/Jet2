/* JSRF Decompilation: JSRF/Hud/CFramedTransmission.hpp
Declarations for the object at 0x000FA500 (see CFramedTransmission.cpp): the action
CFramedTransmission (vtable 0x001D08E0, 17 slots, 0x100 bytes), a transmission window
that the mission manager child creates. It shows the text of one entry of the
transmission table of the language (DJKTransmissionInfo) in a framed window and
plays its sound or voice line. It derives from the object with the vtable
0x001D1BA8 (CMessageWindow).
*/

#ifndef CFRAMEDTRANSMISSION_HPP
#define CFRAMEDTRANSMISSION_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "../Menu/CUncoveredPauseMenu.hpp" // Progress, drawTextEx, g_defaultPosition_MAYBE
#include "../../MUSASHI/MMatrix.hpp"
#include "../Sound/CharacterSoundTables.hpp"
#include "CMessageWindow.hpp" // CMessageWindow

// One row (0x14 bytes) of the transmission tables (g_djkTransmissionInfo, by language)
struct DJKTransmissionInfo {
	UINT   type;    // 0 nothing, 1 a sound, 2 or 3 a text with a character
	UINT   index;   // sound class or voice line
	DWORD  soundBank;
	UINT   field;
	char * text;
};
extern DJKTransmissionInfo * g_djkTransmissionInfo[5];

extern ePLAYERCHARID someCharIdArray[24];
extern ePLAYERCHARID someCharIdMapping[24];
extern char ** charNames[5];

// The sound queue and voice lines (cdecl)
void StopThirdADXTrack();
void PauseThirdADXTrack(int paused);
UINT GetVoiceLine1State();
BOOL IsSoundOfBankPlaying(UINT id, UINT index);
void playVoiceLine(UINT voiceLineId);

struct CFramedTransmission : CMessageWindow {
	Progress *    sprite;         // 0x90, FileGet(eFILETYPE_SPRNORM, 0, 1, 0xEE)
	UINT                state;          // 0x94
	UINT                unused_0x98;
	D3DVECTOR           position;       // 0x9C, g_defaultPosition_MAYBE
	UINT                count;          // 0xA8, how often t wrapped
	float               x;              // 0xAC
	float               y;              // 0xB0
	UINT                unused_0xB4;
	char *              text;           // 0xB8, copy of the text of the row
	UINT                field;       // 0xBC, field 0xC of the row
	float               offsetY;        // 0xC0
	float               width;          // 0xC4, of the text + 475
	float               rate;           // 0xC8, 1 / FSat(width, 130, 260)
	float               t;              // 0xCC
	D3DRECT             view;           // 0xD0, viewport of the text
	int                 kind;           // 0xE0, 0, 1 or 2 from NamePosition
	ePLAYERCHARID       character;      // 0xE4, someCharIdMapping[...]
	UINT                secondRow;
	int                 nextIndex;      // 0xEC, the row that RequestRow asks for
	UINT                nextField;      // 0xF0
	int                 nextCharacter;  // 0xF4
	UINT                nextSecondRow;        // 0xF8
	UINT                unused_0xFC;       // not used (the creator allocates 0x100 bytes)

	CFramedTransmission(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CActBase ** kind, int row, int characterIndex, UINT secondRow);   // 0x000FAB60
	virtual ~CFramedTransmission();                                       // 0x000FA500, scalar deleting destructor 0x000FAD80
	virtual void Exec0Default();                                   // 0x000FADA0
	virtual void DrawListDefault(unsigned phase);                // 0x000FA580

	// Inline slots
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void RequestRow(int index, int character, UINT secondRow);
	UINT GetField();
	int  NamePosition(int index);
	float RowTextWidth(int characterIndex);
};

#endif
