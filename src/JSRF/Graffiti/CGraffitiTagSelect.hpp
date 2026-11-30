/* The page of the graffiti menu that takes over the tag selection (vtable 0x001DA350, 0x130 bytes,
GraffitiMenuTypes). */
#ifndef CGRAFFITITAGSELECT_HPP
#define CGRAFFITITAGSELECT_HPP

#include "../Event/Action.hpp"

// The page of the graffiti menu that takes over the tag selection (vtable 0x001DA350, 0x130 bytes)
struct CGraffitiTagSelect : CActBase {
	int              state;      // 0x44, 0 starts, 1 the intro, 2 the list, 3 a screen of the menu, 4 and 5 leave
	int              tagSize;   // 0x48, the tag size picked on the first list, 0 to 4
	int              previousState_MAYBE;   // 0x4C, the state the page returns to when the leave box is refused (never written)
	int              cursor;     // 0x50
	int              pageOffset_MAYBE;   // 0x54, cleared with the cursor
	int              mainCursor;   // 0x58, the cursor of the main list, kept while the parts list (mode 3) is shown
	int              lastCursor_MAYBE;   // 0x5C, cleared by the constructor only
	int              showOkHint;   // 0x60, whether the OK hint (A, first pointer) is drawn
	int              showBackHint;   // 0x64, that of the Back hint (B, second pointer)
	BYTE             pad_0x68[0x7C - 0x68];
	int              editorRestored;   // 0x7C, set once the editor was made again after the board of saved tags
	DWORD            previousTag;   // 0x80, the tag of the first player that the board of saved tags replaced
	int              pickedSize;   // 0x84, the size of the tag picked on the board, -1 for an empty cell
	float            keyboardFade;   // 0x88, the fade of the keyboard models, 0 to 1
	GraffitiTags tags[4];    // 0x8C, the selected tags of the four players, given back to the menu
	int              partCount;  // 0x12C, the parts the tag is made of (the first three rows)

	CGraffitiTagSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x00128FD0
	virtual ~CGraffitiTagSelect();                                              // 0x00127E60, scalar deleting destructor 0x00129160
	void ReadEntryInput();
	void MarkChoosableEntries();
	void DrawScrollingText(int index);
	void DrawKeyboardModels(float alpha);
	void DrawCurrentPage();
	void RenderLitParts();
	void RenderUnlitParts();
	void DrawScene();
	void DrawForeground();
	void DrawSceneWithHint();
	void ShowList();   // inline (GraffitiMenuTypes)
	int  InputTagSize();
	void DrawNumber(int number, float x, float y);
	void DrawTagList();
	virtual void Exec0Default();                                               // 0x00129180
	virtual void DrawListDefault(unsigned phase);                            // 0x0012B280
};

#endif
