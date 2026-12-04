/* JSRF Decompilation: JSRF/Hud/CTextBox.hpp
Declarations for the object at 0x000F80C0 (see CTextBox.cpp): the action CTextBox (vtable 0x001D07B0, 0x1A4
bytes), a message box. It writes a string of a game text (with the control
codes that begin with '$') into lines of 0x114 bytes, shows them a letter at a
time and waits for the buttons. */

#ifndef CTEXTBOX_HPP
#define CTEXTBOX_HPP

#include <stdlib.h>
#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"

// A line of the message (0x114 bytes), as laid out by LayOutLines
struct TextLine {
	char  text[0x100];
	int   kind;          // 0x100, 0 for a line, 1 a choice, 2 a name, 3 a wait, 4 the end
	int   next;          // 0x104, lines to the next line
	int   nextOther;     // 0x108, lines to the line of the other choice
	DWORD x;
	float y;
};

// The numbers of the characters by the index that a text code gives
extern ePLAYERCHARID someCharIdArray[24];

// Width of the game text, string helpers (cdecl)
UINT printableStrLen(char * text);
float TextStringWidth(float scale, char * text);
int ReadMissionTable(void * object, int index);
void WriteDigits(UINT value, UINT digits, int * out, int fill);
int rint(float x);
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);

struct CChoiceBox;

// What the message box reads of its owner (the action that created it, found by
// getParentAction): a word of flag bits at 0x80, and a function at 0x000FDDF0
// Layout: stand-in (CMessageWindow seen through a pad, its row typed void *)
struct CMessageWindowOwner : CActBase {
	UINT pad_0x44[0x0E];
	void * tableObject_MAYBE;   // 0x7C, the object ReadMissionTable reads a row for
	UINT flags;   // 0x80: 0x20000000 start, 0x10000000 shown, 0x08000000 close, 0x04000000 next, 0x03000000 last
	void SetSpriteChild(int enabled);
};

struct CTextBox : CActBase {
	UINT               flags;       // flag bits: 0x80000000 a line is done
	UINT               style;          // 0x48, constructor argument: 0x80000000 centre, 0x40000000 lines from the bottom
	char *             text;           // 0x4C, copy of the string
	TextLine * lines;          // 0x50, one per '$r'
	char               buffer[0x100];  // 0x54, the letters shown
	UINT               layoutLine;      // line that LayOutLines fills
	UINT               lineCount;      // 0x158
	UINT               line;           // 0x15C, line shown
	UINT               nextLine;       // 0x160, the line after it
	UINT               endLine;      // the line of the end code
	UINT               writePos;       // 0x168, in buffer
	UINT               readPos;        // 0x16C, in the line
	UINT               state;          // 0x170
	UINT               counter;        // 0x174
	UINT               delay;          // 0x178, frames between letters
	UINT               colour;      // colour, constructor argument
	int                done;           // 0x180, set to 1 by the box of two choices
	int                choice;         // 0x184, its answer
	UINT               choiceIndex;      // number of the choice
	int *              choices;        // 0x18C, answers collected, constructor argument
	// Layout: stand-in (the place of the box, floats held as UINT (and as a DWORD in each line) and read back through float casts)
	UINT               x;
	UINT               y;
	UINT               unused_0x198;
	int                fade;           // 0x19C, 255 at first
	UINT               canSkip;        // 0x1A0, constructor argument

	CTextBox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT x, UINT y, UINT colour, char * text, UINT delay, UINT canSkip, int * choices, UINT style);   // 0x000F96A0
	virtual ~CTextBox();                                       // 0x000F80C0, scalar deleting destructor 0x000F8AF0
	virtual void Exec0Default();                                   // 0x000F8B10
	virtual void DrawListDefault(unsigned phase);                // 0x000F8130

	// Inline slots
	void Exec0Event()          { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void DrawListEvent         (unsigned phase) { DrawListDefault(phase); }
	void DrawListFreezeCam     (unsigned phase) { DrawListDefault(phase); }
	void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }

	int CodeKind(char * text);   // 0x000F81B0, the kind of the code at text (0x10 is the end)
	void CopyNextCode();
	void ShowRestOfLine();
	int FindCharacterLine(int line);
	int WriteNumber(int index, char * out);
	int WriteSoulsLeft(char * code, char * out);
	void AdvanceLine();
	void LayOutLines();
};

#endif
