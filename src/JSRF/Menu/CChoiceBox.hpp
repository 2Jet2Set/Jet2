/* JSRF Decompilation: JSRF/Menu/CChoiceBox.hpp
Declarations for the object at 0x000F98B0 (see CChoiceBox.cpp): the action
CChoiceBox (vtable 0x001D08A0, 0xD8 bytes), a box with two choices (yes/no)
that the message box CTextBox and the menus create. It answers through two
integers of its creator.
*/

#ifndef CCHOICEBOX_HPP
#define CCHOICEBOX_HPP

#include "../Event/Action.hpp"
#include "../Effect/CLensFlare.hpp" // Progress
#include "../Hud/RepeatTimer.hpp" // RepeatTimer, a button that repeats when held
#include "../../MUSASHI/MMatrix.hpp"
BOOL IsMessageBoxAbsent();
void showReconnectNMessage(UINT controllerId);

float TextStringWidth(float scale, char * text);
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);
int rint(float x);
extern char * whichIsChosen[5];
extern D3DVECTOR g_defaultPosition_MAYBE;
extern UINT g_activeController_MAYBE;

struct CChoiceBox : CActBase {
	UINT                colour_MAYBE;       // constructor argument
	Progress *          firstChoice;       // FileGet, the box with the first choice lit
	Progress *          secondChoice;       // the second
	Progress *          frame;       // the frame
	BYTE                pad_0x54[8];
	float               alpha;          // 0x5C, 0 at first; the draw scales it to 0-255
	int *               done;       // set to 1 when the box is closed
	int *               choice;         // 0x64, 0 or 1
	D3DVECTOR           position;       // 0x68, g_defaultPosition_MAYBE
	BYTE                pad_0x74[8];
	int                 state;
	int                 timer_MAYBE;
	char *              message;        // 0x84, copy of the text
	RepeatTimer  repeats[10];    // 0x88

	CChoiceBox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int * answer, int * choice, UINT colour_MAYBE, char * message, int inGarage);   // 0x000F98B0
	virtual ~CChoiceBox();                                       // 0x000F9A80, scalar deleting destructor 0x000FA440
	virtual void Exec0Default();                                   // 0x000FA460
	virtual void DrawListDefault(unsigned phase);                // 0x000F9AE0

	// Inline slots
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListCoveredPause  (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	void ReadChoiceAnyPad();
	void ReadChoiceInput();                                           // 0x000FA070, the same for the active controller
	BOOL ShowMissingPad();                                           // 0x000FA390, a disconnected pad
};

#endif
