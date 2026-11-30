/* JSRF Decompilation: JSRF/CTextBox.cpp
Object 0x000F80C0-0x000F97CF: the action CTextBox (vtable 0x001D07B0,
16 slots, 0x1A4 bytes), a message box (see CTextBox.hpp for what it does).

Evidence for the edges. 0x000F80A0 is the scalar deleting destructor of the
previous object (vtable 0x001D0770, destructor 0x000F7E80, CSpriteChild),
which ends at 0x000F80BD. 0x000F80C0 stores the vtable 0x001D07B0 (exception
handler 0x00189528): the destructor, the first function of the object. Then
come slot 3 (0x000F8130, draw), the helper that reads a code (0x000F81B0 with
its jump table 0x000F82B4 and byte index 0x000F82FC), the copy of one code
of the text (0x000F8360, jump table 0x000F8654, index 0x000F8680), the loops over
it (0x000F86A0, 0x000F8700), two numbers written as digits (0x000F87D0,
0x000F8890), the step to the next line (0x000F8930, jump table 0x000F8AD4), the
scalar deleting destructor (slot 0, 0x000F8AF0), Exec0Default (slot 1,
0x000F8B10, jump tables 0x000F9050 and 0x000F9074) and the layout of the text
into lines (0x000F9090, jump table 0x000F9658), then the constructor 0x000F96A0
(vtable store, exception handler 0x00189528 again) which ends at 0x000F97CF. The
next object starts at 0x000F97D0. Slots 4, 10 and 6, 12, 15 are the inline
copies of the event passes.

Order. The file is written constructor, destructor, Exec0Default, the layout,
the draw function, then the helpers. The helpers and what uses nothing behind
it come out first; Exec0Default and the layout call helpers defined further
down and wait, and the constructor waits for the layout, one pass more.
*/

#include <string.h>
#include "CTextBox.hpp"
#include "CChoiceBox.hpp"
#include "SaveData.hpp"
#include "Language.hpp"
#include "PadHost.hpp"

// Address: 0x000F96A0
// Status: matching
// Needs the rows of the destructor 0x000F80C0 and slot 3 0x000F8130 (other part of the object) for the vtable.
CTextBox::CTextBox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT x, UINT y, UINT colour, char * text, UINT delay, UINT canSkip, int * choices, UINT style)
	: CActBase(lpParent, ActID, ActFlag) {
	this->style = style;
	UINT length = printableStrLen(text);
	if (length <= 0 || text == NULL) {
		SetDelete(this);
		SetDeleteChild(this->m_lpChild);
	}
	this->x = x;
	this->y = y;
	this->colour = colour & 0xFFFFFF;
	this->text = NULL;
	this->text = (char *)operator new(length);
	memcpy(this->text, text, length);
	this->choices = choices;
	this->delay = delay;
	this->lines = NULL;
	this->canSkip = canSkip;
	this->flags = 0;
	this->layoutLine = 0;
	this->line = 0;
	this->writePos = 0;
	this->state = 0;
	this->counter = 0;
	this->readPos = 0;
	this->endLine = 0;
	this->fade = 0xFF;
	this->LayOutLines();
}
// Address: 0x000F80C0
// Status: matching
CTextBox::~CTextBox() {
	if (this->lines != NULL) {
		delete this->lines;
	}
	if (this->text != NULL) {
		delete this->text;
	}
}

// Address: 0x000F8B10
// Status: matching
// The buttons of state 4 are an else-if chain with one AdvanceLine call per pad: VC7 merges the
// four calls into one after register allocation, but the copies count before it, and they are what
// gives the original's registers (owner in edi, spilled to [esp + 0x10] around state 6, whose
// &this->choice takes ebp) and with them its layout (the end code after the inner case 2, the inner
// cases 1 and 4 and the states 7, 8 after the epilogue). One `||` test and a single call keep the
// owner in ebp and merge the two operator new tails. State 3 names the next line (`next`) for the
// original's scratch registers; the sign bit of flags is tested with `& 0x80000000` (test/jns).
// Slot 1: the state machine of the message box. 0 starts the first line; 1
// waits for the owner's flag 0x20000000; 2 shows a letter every `delay` frames
// (a button shows the rest of the line at once) until the line is done; 3 asks
// for the box with two choices if the next line is a choice, else waits (4);
// 4 holds a text line for a button (or 60 frames at a wait code, kind 3) and
// then moves on (AdvanceLine); 6 waits for the box with two choices and takes
// the line of its answer; 7 fades the box out, 8 deletes it.
void CTextBox::Exec0Default() {
	CMessageWindowOwner * owner = (CMessageWindowOwner *)this->getParentAction();
	switch (this->state) {
	case 0:
		this->choiceIndex = 0;
		this->line = 0;
		this->writePos = 0;
		this->counter = 0;
		this->readPos = 0;
		this->fade = 0xFF;
		switch (this->lines[0].kind) {
		case 0:
		case 3:
			this->CopyNextCode();
			this->nextLine = this->line + this->lines[this->line].next;
			break;
		case 2:
			this->line = this->FindCharacterLine(0);
			this->CopyNextCode();
			this->nextLine = this->line + this->lines[this->line].next;
			break;
		}
		this->state = 2;
	case 1:
		if (owner->flags & 0x20000000) {
			this->state = 2;
			owner->flags &= 0xCFFFFFFF;
		}
		break;
	case 2:
		this->counter++;
		if (this->counter > this->delay) {
			this->counter = 0;
			this->CopyNextCode();
			if (this->flags & 0x80000000) {
				this->state = 3;
			}
		}
		if (this->canSkip != 0
			&& ((g_inputs[0].pressedButtonMask & 4) || (g_inputs[1].pressedButtonMask & 4)
				|| (g_inputs[2].pressedButtonMask & 4) || (g_inputs[3].pressedButtonMask & 4))) {
			this->ShowRestOfLine();
			this->state = 3;
		}
		break;
	case 3: {
		UINT next = this->line + this->lines[this->line].next;
		if (this->lines[next].kind != 1) {
			this->counter = 0;
			this->state = 4;
		} else {
			new CChoiceBox(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, &this->done, &this->choice, 0, NULL, 0);
			this->state = 6;
		}
		break;
	}
	case 4:
		owner->flags |= 0x2000000;
		if (this->lines[this->nextLine].kind == 4 || this->nextLine > this->lineCount) {
			owner->flags |= 0x1000000;
		}
		if (this->canSkip != 0) {
			owner->SetSpriteChild(1);
			if (g_inputs[0].pressedButtonMask & 4) {
				this->AdvanceLine();
			} else if (g_inputs[1].pressedButtonMask & 4) {
				this->AdvanceLine();
			} else if (g_inputs[2].pressedButtonMask & 4) {
				this->AdvanceLine();
			} else if (g_inputs[3].pressedButtonMask & 4) {
				this->AdvanceLine();
			}
		}
		if (this->lines[this->line].kind == 3) {
			this->counter++;
			if (this->counter > 0x3C) {
				this->AdvanceLine();
			}
		}
		break;
	case 6:
		if (this->done != 1) {
			break;
		}
		{
			UINT answered = this->line + this->lines[this->line].next;
			if (this->choice == 0) {
				this->line = answered + this->lines[answered].next;
				if (this->choices != NULL) {
					this->choices[this->choiceIndex] = 1;
				}
			} else {
				this->line = answered + this->lines[answered].nextOther;
				if (this->choices != NULL) {
					this->choices[this->choiceIndex] = 0;
				}
			}
			this->choiceIndex++;
			this->writePos = 0;
			this->counter = 0;
			this->readPos = 0;
			this->flags &= 0x7FFFFFFF;
			UINT l = this->line;
			switch (this->lines[l].kind) {
			case 0:
			case 3:
				this->CopyNextCode();
				this->nextLine = this->line + this->lines[this->line].next;
				owner->flags |= 0x10000000;
				this->state = 1;
				break;
			case 2:
				this->line = this->FindCharacterLine(l) + l;
				this->CopyNextCode();
				this->nextLine = this->line + this->lines[this->line].next;
				owner->flags |= 0x10000000;
				this->state = 1;
				break;
			case 1:
				new CChoiceBox(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, &this->done, &this->choice, 0, NULL, 0);
				this->state = 6;
				break;
			case 4:
				this->state = 7;
				break;
			}
		}
		break;
	case 7:
		this->fade -= 10;
		if (this->fade < 0) {
			this->fade = 0;
			this->state = 8;
		}
		break;
	case 8:
		owner->flags |= 0x80000000;
		SetDelete(this);
		SetDeleteChild(this->m_lpChild);
		break;
	}
	if ((owner->flags & 0x8000000) && this->state != 8) {
		this->state = 7;
	}
	if (owner->flags & 0x4000000) {
		owner->flags &= ~0x4000000;
		this->AdvanceLine();
	}
}

// Address: 0x000F9090
// Status: matching
// A defect of the original: the end of a centred line ($r with style 0x80000000) stores the
// width of the line in `remaining` (the width goes to remaining's slot and is reloaded into edi as
// the count), so after it the count of letters left is a width in pixels and the loop is ended by
// the line count. The $n centring has its own width and a float local for the position (the
// original stores it and pushes the dword; a direct argument reuses rint's argument slot). The
// line count scan is one `for (;;)` with the three reads in tests (a do-while per letter put the
// count in edi and its zero before printableStrLen); pos and answerLine are initialized before
// printableStrLen (one zero in ebp), fieldPos only by the centring code (its slot is never
// zeroed), centre is 0x100 bytes (frame 0x114). Cases in the original's block order; the loop
// tests the line count before the remaining letters (`while (remaining != 0)` with a break).
// The sign bit of style is tested with `& 0x80000000` (test/jns).
// Lays the text out into lines. A '$r' ends a line; the lines are recorded in
// `lines` (one record per line: the letters with their codes, the kind from the
// code that ended it - $d a wait, $k the end, $s a choice with the lines of both
// answers, $e/$p a name -, and the offset to the next line). With the style bit
// 0x80000000 each line starts with a "$x000" whose three digits are the
// position that centres the line (320 - width / 2); with 0x40000000 the
// vertical position is counted from the bottom (240 - 13 per line).
void CTextBox::LayOutLines() {
	char * p = this->text;
	int pos = 0;                 // position in the line being built
	int answerLine = 0;          // line of the other answer, from a $j code
	UINT remaining = printableStrLen(p);
	int lines = 0;
	char * scan = this->text;
	for (;;) {
		if (*scan++ == '$' && *scan++ == 'r') {
			lines++;
			if (*scan++ == '\0') {
				break;
			}
		}
	}
	this->lineCount = lines;
	this->lines = (TextLine *)operator new(lines * sizeof(TextLine));
	memset(this->lines, 0, this->lineCount * sizeof(TextLine));
	int lineNumber = 0;          // letters counted for the vertical position
	int centred = 0;             // letters of the line in `centre`
	int fieldPos;                // where the digits of the centring code go
	char centre[0x100];
	while (remaining != 0) {
		if ((this->style & 0x80000000) && pos == 0) {
			this->lines[this->layoutLine].text[0] = '$';
			this->lines[this->layoutLine].text[1] = 'x';
			this->lines[this->layoutLine].text[2] = '0';
			this->lines[this->layoutLine].text[3] = '0';
			this->lines[this->layoutLine].text[4] = '0';
			pos = 5;
			fieldPos = 2;
		}
		switch (this->CodeKind(p)) {
		case 7:
			this->lines[this->layoutLine].text[pos] = 0;
			p += 2;
			remaining -= 2;
			pos = 0;
			if (this->lines[this->layoutLine].kind != 1) {
				if (answerLine == 0) {
					this->lines[this->layoutLine].next = 1;
				} else {
					this->lines[this->layoutLine].next = answerLine - this->layoutLine;
				}
			}
			if (this->style & 0x40000000) {
				lineNumber++;
				this->lines[this->layoutLine].y = 240.0f - (UINT)lineNumber * 13.0f;
				this->lines[this->layoutLine].x = this->x;
			}
			if (this->style & 0x80000000) {
				centre[centred] = 0;
				remaining = rint(TextStringWidth(1.0f, centre));
				wsprintf(centre, "%03d", rint(320.0f - remaining * 0.5f));
				this->lines[this->layoutLine].text[fieldPos] = centre[0];
				this->lines[this->layoutLine].text[fieldPos + 1] = centre[1];
				this->lines[this->layoutLine].text[fieldPos + 2] = centre[2];
				centred = 0;
			}
			answerLine = 0;
			this->layoutLine++;
			break;
		case 9:
			pos += this->WriteNumber(p[2], this->lines[this->layoutLine].text + pos);
			p += 3;
			remaining -= 3;
			break;
		case 10:
			answerLine = p[2];
			p += 3;
			remaining -= 3;
			break;
		case 0xB:
			this->lines[this->layoutLine].kind = 1;
			this->lines[this->layoutLine].next = p[2] - this->layoutLine;
			this->lines[this->layoutLine].nextOther = p[3] - this->layoutLine;
			p += 4;
			remaining -= 4;
			break;
		case 8:
			this->lines[this->layoutLine].kind = 4;
			p += 2;
			this->endLine = this->layoutLine;
			remaining -= 2;
			break;
		case 0xC:
			lineNumber++;
			this->lines[this->layoutLine].text[pos++] = *p++;
			this->lines[this->layoutLine].text[pos++] = *p++;
			remaining -= 2;
			if (this->style & 0x80000000) {
				centre[centred] = 0;
				UINT width = rint(TextStringWidth(1.0f, centre));
				float x = 320.0f - width * 0.5f;
				wsprintf(centre, "%03d", rint(x));
				this->lines[this->layoutLine].text[fieldPos] = centre[0];
				this->lines[this->layoutLine].text[fieldPos + 1] = centre[1];
				this->lines[this->layoutLine].text[fieldPos + 2] = centre[2];
				this->lines[this->layoutLine].text[pos] = '$';
				this->lines[this->layoutLine].text[pos + 1] = 'x';
				this->lines[this->layoutLine].text[pos + 2] = '0';
				this->lines[this->layoutLine].text[pos + 3] = '0';
				this->lines[this->layoutLine].text[pos + 4] = '0';
				fieldPos = pos + 2;
				pos += 5;
				centred = 0;
			}
			break;
		case 0xD:
			p += 2;
			this->lines[this->layoutLine].kind = 2;
			remaining -= 2;
			break;
		case 0x16:
			pos += this->WriteSoulsLeft(p, this->lines[this->layoutLine].text + pos);
			p += 4;
			remaining -= 4;
			break;
		case 0x11:
			p += 2;
			this->lines[this->layoutLine].kind = 3;
			remaining -= 2;
			break;
		default:
			if (this->style & 0x80000000) {
				centre[centred++] = *p;
			}
			this->lines[this->layoutLine].text[pos++] = *p++;
			remaining--;
			break;
		}
		if (this->layoutLine >= this->lineCount) {
			break;
		}
	}
}

// Address: 0x000F8130
// Status: matching
// Draws the letters shown so far (states 2 to 7), at the place of the line.
void CTextBox::DrawListDefault(unsigned phase) {
	if (this->state >= 2 && this->state <= 7) {
		D3DCOLOR colour = (this->fade << 24) | this->colour;
		if (!(this->style & 0x40000000)) {
			drawText(*(float *)&this->x, *(float *)&this->y, 1.1f, colour, 1.0f, 1.0f, this->buffer);
		} else {
			drawText(*(float *)&this->x, this->lines[this->line].y, 1.1f, colour, 1.0f, 1.0f, this->buffer);
		}
	}
}

// Address: 0x000F81B0
// Status: matching
// Reads the code at text: 1 for a letter of the double byte range, 0 for
// other text, the kind (2 to 0x16) of a code that begins with '$'. A '$b'
// code with an unknown third letter returns `kind` uninitialized (a defect of
// the original): its home is the argument slot, so the original reloads the
// argument there (`mov eax, [esp + 4]`). One exit with a result variable is
// what gives the pointer in ecx and the letter in eax; returns in each case
// put them the other way round and the unknown $b path before `return 0`.
// The letter as a WORD from `*text & 0xFF` gives `xor; mov al; and 0xff; cmp ax`.
int CTextBox::CodeKind(char * text) {
	int kind;
	WORD c = *text & 0xFF;
	if (c >= 0x80 && c < 0xA0) {
		kind = 1;
	} else if (c == '$') {
		switch (text[1]) {
		case 'c': kind = 3; break;
		case 'n': kind = 0xC; break;
		case 'r': kind = 7; break;
		case 'e': kind = 8; break;
		case '$': kind = 6; break;
		case 's': kind = 0xB; break;
		case 'v': kind = 9; break;
		case 'j': kind = 0xA; break;
		case 'x': kind = 5; break;
		case 'p': kind = 0xD; break;
		case 'b':
			switch (text[2]) {
			case 'o': kind = 0x10; break;
			case 'j': kind = 0xF; break;
			case 'c': kind = 0xE; break;
			}
			break;
		case 'a': kind = 0x11; break;
		case 'f': kind = 0x12; break;
		case 'm': kind = 0x13; break;
		case 'h': kind = 0x14; break;
		case 'o': kind = 0x15; break;
		case 'g': kind = 0x16; break;
		default: kind = 2; break;
		}
	} else {
		kind = 0;
	}
	return kind;
}

// Address: 0x000F8360
// Status: matching
// Each case ends with its own recursive call (or, for the globals, SetGlobal and the call) and
// `break`: VC7 merges the identical tails into the later cases as the original does (case 0 into
// 1/6, 2/0xC and 3 into 5); a shared `goto next` label merges them the other way. The digits are
// read into int locals (`int c = line[readPos++]`), which gives movsx at the load and `add -0x30`
// after the increment; `(tens - '0') * 10 + (ones - '0')` gives the two lea of kind 0x15.
// Copies the code at the read position of the line to the buffer of letters
// (the letters of the code, as many as its kind has) and, for the codes that
// set a global (kinds 0x12 to 0x15), sets it from the digits that follow. A code
// that is not a letter is followed by a call for the next, so a run of codes
// shows in one frame. Sets the flag 0x80000000 when the read position is past the line.
void CTextBox::CopyNextCode() {
	char * line = this->lines[this->line].text;
	char * code = line + this->readPos;
	switch (this->CodeKind(code)) {
	case 0:
		this->buffer[this->writePos] = *code;
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = 0;
		break;
	case 1:
	case 6:
		this->buffer[this->writePos] = *code;
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = 0;
		break;
	case 2:
	case 0xC:
		this->buffer[this->writePos] = *code;
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->CopyNextCode();
		break;
	case 3:
		this->buffer[this->writePos] = *code;
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->CopyNextCode();
		break;
	case 4:
		this->buffer[this->writePos] = *code;
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->CopyNextCode();
		break;
	case 5:
		this->buffer[this->writePos] = *code;
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->buffer[this->writePos] = line[this->readPos];
		this->writePos++;
		this->readPos++;
		this->CopyNextCode();
		break;
	case 0x12:
		this->readPos += 2;
		{
		int c = line[this->readPos++];
		g_lpActMan->SetGlobal((eGLOBAL)0x193, c - '0');
		}
		this->CopyNextCode();
		break;
	case 0x13:
		this->readPos += 2;
		{
		int c = line[this->readPos++];
		g_lpActMan->SetGlobal((eGLOBAL)0x195, c - '0');
		}
		this->CopyNextCode();
		break;
	case 0x14:
		this->readPos += 2;
		{
		int c = line[this->readPos++];
		g_lpActMan->SetGlobal((eGLOBAL)0x194, c - '0');
		}
		this->CopyNextCode();
		break;
	case 0x15: {
		this->readPos += 2;
		int tens = line[this->readPos++];
		int ones = line[this->readPos++];
		g_lpActMan->SetGlobal((eGLOBAL)0x196, (tens - '0') * 10 + (ones - '0'));
		this->CopyNextCode();
		break;
	}
	}
	if (this->readPos > strlen(line)) {
		this->flags |= 0x80000000;
	}
}

// Address: 0x000F86A0
// Status: matching
// strlen is the intrinsic: it recomputes `lea edx, [eax + 1]` at each test, where the hand-written
// loop of the same shape hoists start + 1 into ebx (one more saved register).
// Shows letters until the line has been read to its end.
void CTextBox::ShowRestOfLine() {
	char * text = this->lines[this->line].text;
	while (this->readPos < strlen(text)) {
		this->CopyNextCode();
	}
}

// Address: 0x000F8700
// Status: matching
// Its bytes depend on CodeKind (0x000F81B0) being compiled in the same unit.
// The line to continue with for the player of the first pad: the lines of a
// choice by character are marked with codes ($bc, $bj) that name the characters
// (the index in someCharIdArray) and the end of the choice.
int CTextBox::FindCharacterLine(int line) {
	BOOL found = FALSE;
	int state = 0;
	ePLAYERCHARID character = (ePLAYERCHARID)g_lpActMan->GetGlobal(eGLOBAL_CHARID_P1);
	char * p = this->lines[line].text;
	int kind = this->CodeKind(p);
	while (kind != 0x10) {
		switch (state) {
		case 0:
			if (kind == 0xE) {
				state = 1;
				p += 2;
			} else if (kind == 0xF) {
				state = 3;
				p += 2;
			}
			break;
		case 1:
			if (kind == 0xF) {
				state = 3;
				p += 2;
			} else if (someCharIdArray[*p] == character) {
				found = TRUE;
				state = 2;
			}
			break;
		case 2:
			if (kind == 0xF) {
				state = 3;
				p += 2;
			}
			break;
		case 3:
			if (found) {
				return *p - line;
			}
			state = 0;
			break;
		}
		p++;
		kind = this->CodeKind(p);
	}
	return p[3] - line;
}

// Address: 0x000F87D0
// Status: matching
// The Japanese letter is a WORD (`movsx ax`, the high byte stored from ah); an int letter with
// `>> 8` adds a sar and spilled the language. digitCount is declared before count (order of the
// two xor).
// Writes a number as digits (two-byte letters in Japanese) and returns their count.
int CTextBox::WriteNumber(int index, char * out) {
	int digits[10];
	CActBase * owner = this->m_lpParent;
	int digitCount = 0;
	int count = 0;
	eLANGUAGE lang = g_Language.Get();
	int value = ReadMissionTable(*(void **)((BYTE *)owner + 0x7C), index);
	if (value < 0) {
		if (lang == eLANGUAGE_JA) {
			out[0] = 5;
			out[1] = 0xB;
			count = 2;
		} else {
			out[0] = '-';
			count = 1;
		}
	}
	if (value != 0) {
		do {
			digits[digitCount++] = value % 10;
			value = value / 10;
		} while (value != 0);
	}
	if (digitCount == 0) {
		digits[0] = 0;
		digitCount = 1;
	}
	for (int i = digitCount - 1; i >= 0; i--) {
		if (lang == eLANGUAGE_JA) {
			WORD code = (short)(char)digits[i] - 0x7DB1;
			out[count] = (char)(code >> 8);
			count++;
			out[count] = (char)code;
		} else {
			out[count] = (char)digits[i] + '0';
		}
		count++;
	}
	return count;
}

// Address: 0x000F8890
// Status: matching
// `atol(number) - g_SaveData.GetSoulCount()` in one expression: VC7 calls GetSoulCount first,
// as the original; a souls local before it gave one more saved register.
// Writes the number of souls still to find ("$g" and two digits of the total) as two digits.
int CTextBox::WriteSoulsLeft(char * code, char * out) {
	int count = 0;
	eLANGUAGE lang = g_Language.Get();
	char number[3];
	number[0] = code[2];
	number[1] = code[3];
	number[2] = 0;
	int missing = atol(number) - g_SaveData.GetSoulCount();
	if (missing < 0) {
		missing = 0;
	}
	int digits[2];
	WriteDigits(missing, 2, digits, -1);
	for (int i = 0; i < 2; i++) {
		if (digits[i] >= 0) {
			if (lang == eLANGUAGE_JA) {
				WORD letter = (short)(char)digits[i] - 0x7DB1;
				out[count] = (char)(letter >> 8);
				count++;
				out[count] = (char)letter;
			} else {
				out[count] = (char)digits[i] + '0';
			}
			count++;
		}
	}
	return count;
}

// Address: 0x000F8930
// Status: matching
// Case order 0/3, 2, 1 (layout and the merged tail kept in case 2); `UINT l = this->line;` read after the stores of the positions and the
// flag gives the original reload of this->line into edi (read right after `this->line = ...` it is
// forwarded instead).
// Moves on to the next line of the message: ends it, or starts the line (a
// text line, a line chosen by character) or the box with two choices.
void CTextBox::AdvanceLine() {
	CMessageWindowOwner * owner = (CMessageWindowOwner *)this->getParentAction();
	UINT next = this->nextLine;
	if (this->lines[next].kind == 4 || next > this->lineCount) {
		this->state = 7;
	} else {
		this->line = this->line + this->lines[this->line].next;
		this->writePos = 0;
		this->counter = 0;
		this->readPos = 0;
		this->flags &= 0x7FFFFFFF;
		UINT l = this->line;
		switch (this->lines[l].kind) {
		case 0:
		case 3:
			this->CopyNextCode();
			this->nextLine = this->line + this->lines[this->line].next;
			owner->flags |= 0x10000000;
			this->state = 1;
			break;
		case 2:
			this->line = this->FindCharacterLine(l) + l;
			this->CopyNextCode();
			this->nextLine = this->line + this->lines[this->line].next;
			owner->flags |= 0x10000000;
			this->state = 1;
			break;
		case 1:
			new CChoiceBox(this, eACTID_NOTINDEXED, (eACTFLAG)0x100, &this->done, &this->choice, 0, NULL, 0);
			this->state = 6;
			break;
		}
	}
	owner->flags &= 0xFCFFFFFF;
	owner->SetSpriteChild(0);
}

// Address: 0x000F8AF0
// Status: matching
// CTextBox::`scalar_deleting_destructor', generated with the vtable.

