/* The cursor of the CCharacterGrid menu (vtable 0x001D7B60, action ids 0x128B-0x12AB, 0x98 bytes,
GridCursor): one per player, it reads the pad of its player, moves over the 24 cells through the menu and
draws a marker over the cell. */
#ifndef CGRIDCURSOR_HPP
#define CGRIDCURSOR_HPP

#include "../Event/Action.hpp"


struct CGridCursor : CActBase {
	UINT             state;       // 0x44, 0 and 4 start, 1 runs
	UINT             player;      // 0x48, index into the menu's per-player arrays
	int              cell;        // 0x4C, cell of the player, or -1
	BOOL             picked;    // set once the player has picked a cell
	BOOL             active;      // 0x54, 1 when the player has a pad
	int              target;      // 0x58, cell index of the cursor to hand over to, or -1
	BOOL             padLent_MAYBE;
	UINT             slot;        // 0x60, pad index
	UINT             buttons;     // 0x64, the actions of this frame (ReadPad)
	UINT             repeat;      // 0x68, frames to the next auto-repeat
	Progress * marker;
	Progress * cellHighlight;
	Progress * groupBar;
	Progress * pickedFrame;
	D3DVECTOR *      cellPositions;    // a position per cell
	D3DVECTOR *      playerPositions;    // a position per player
	D3DVECTOR *      groupPositions;    // seven positions per player
	float *          groupScales;    // seven values per group of cells
	D3DVECTOR        position;    // 0x8C, g_defaultPosition_MAYBE

	CGridCursor(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int playerIndex, UINT cellIndex, BOOL active);   // 0x001196A0
	virtual ~CGridCursor();                                       // 0x001197F0, scalar deleting destructor 0x00119EA0
	virtual void Exec0Default();                                   // 0x00119EC0
	virtual void DrawListDefault(unsigned phase);                // 0x001199C0

	// The state setter; the link folds it into CLightingAction::setColour (0x0003E430), which
	// stores at 0x44 too, and the menu's calls reach that copy
	void SetState(UINT state);
	BOOL ReadPad();
	void TakeOverPad(int padSlot, int targetCell);
	void SetCellPicked(BOOL picked);
	int  GetCell();
	BOOL IsActive();
	void ConfirmCell();
	void CancelSelection();
	void MoveCursorDir0();
	void MoveCursorDir1();
	void MoveCursorDir2();
	void MoveCursorDir3();
};

#endif
