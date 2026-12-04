/* JSRF Decompilation: JSRF/Menu/CMissionMenu.hpp
Types of the object at 0x000740A0-0x00074BB2: CMissionMenu, a menu object made by a parent of the class
CClearScreen calls CMissionWindow (the constructor reads the player from it).
A flag word (+0x9C) chooses the child objects it makes one after the other
(state +0x94); each sets the word at +0xA0 to 1 when done. In its last state
the player moves a cursor (+0xE0) over up to ten entries (+0xB8) with the
d-pad or the left stick.

The class MissionMenuLabel it makes has the vtable 0x001D24F0. Its constructor is called here and its size is that of the
operator new call.
*/

#ifndef CMISSIONMENU_HPP
#define CMISSIONMENU_HPP

#include "CClearScreen.hpp"
#include "CChoiceBox.hpp" // CChoiceBox

// Counter and limit of one repeating input, ten of them at +0x44: the count
// starts at 0 and the limit at 15; each repeat lowers the limit by one down
// to 10
// Layout: stand-in (RepeatTimer under a second name)
struct RepeatCounter {
	int count;
	int limit;
};

// Objects created by CMissionMenu
#include "MissionMenuLabels.hpp"

// The menu (vtable 0x001CCC58)
struct CMissionMenu : CActBase {
	RepeatCounter repeats[10]; // 0: d-pad up, 1: d-pad down, 4: stick up, 5: stick down
	UINT   state;        // state of the state machine (0-5)
	UINT   stateFrames;  // frame counter of the state
	DWORD  flags;        // flag bits, from the constructor argument
	DWORD  childDone;    // set to 1 by the child object when it is done
	UINT   controller;   // controller of the player, from the creator
	int    pad;          // second argument of the child's SetPadAction, from the creator
	int    playerWord;   // from the creator
	eACTID creatorId;    // id of the creator
	DWORD  menuFlags;    // flag bits (0x20000000: reported, 0x40000000: closed by the owner, 0x80000000: closed)
	DWORD  entryEnabled[10]; // entries: nonzero when the cursor may stop there
	int    cursor;       // cursor

	CMissionMenu(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID creator, DWORD flags);
	virtual ~CMissionMenu();
	virtual void Exec0Default();
	virtual void Exec0Event();                      // inline, folded into 0x000AECC0
	virtual void DrawListEvent(unsigned);           // inline, folded into 0x000B3DE0
	virtual void Exec0CoveredPause();               // inline, folded into 0x000AECC0
	virtual void DrawListCoveredPause(unsigned);    // inline, folded into 0x000B3DE0

	void ReportToMissionManager();
	void CloseMenu();
	void CursorUp();
	void CursorDown();
	void CloseFromOwner();
	void PollPad();
};

#endif
