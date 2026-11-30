/* JSRF Decompilation: JSRF/GraffitiMenuTypes.cpp
Object 0x00127E60-0x0012B52F: CGraffitiTagSelect (vtable 0x001DA350, eACTID 0x1DE4), the page of the
graffiti menu that takes over the tag selection: its destructor and constructor, Exec0Default and
DrawListDefault, the members that draw the pages of the menu and its scene, and the thread start
routine PictureThread.

Order. The file is written from the top down: constructor, destructor, Exec0Default and the members it
uses, then DrawListDefault and the drawing members below it. The constructor and Exec0Default go back to
the list through the inline ShowList, defined behind them, so they wait, and so does each drawing member
written ahead of what it calls. The members that call nothing in the object come out first, behind the
destructor; then the constructor with its scalar deleting destructor, which follows it and waits for the
destructor, Exec0Default, DrawScene and DrawForeground; DrawSceneWithHint a pass later and DrawListDefault
last.

Edge evidence.
- Start: the object before ends with CGraffitiMenu::Exec0Default (0x00127810-0x00127E38); this object
  opens with the destructor of CGraffitiTagSelect (it stores the vtable 0x001DA350, and the exception
  handler 0x0018A278 serves it and the constructor 0x00128FD0, so both are in this object).
- End: callees are emitted before their callers, so a call from a lower to a higher address crosses
  an object edge. The forward calls 0x00127E60 -> 0x0012BDA0, 0x00128FD0 -> 0x0012BDF0, 0x00129180 ->
  0x0012BE10 and 0x0012B280 -> 0x0012F600 (all plain `call rel32` in the XBE) put an edge in
  (0x0012B280, 0x0012BDA0]: before 0x0012B530 or before 0x0012BDA0. The bytes do not decide between
  the two (0x0012B530 has no caller in this range, only 0x00132BC0 calls it; the gap before it is the
  jump table of DrawListDefault). The edge is taken before 0x0012B530, where tools/objects.py puts it:
  the members of CGraffitiTagSelect end with DrawListDefault (0x0012B280) and those of CGraffitiMenu
  start there.
- Nothing in the object calls forward inside it, so no edge lies within it.

The classes are spelled out in GraffitiMenuTypes.hpp, shared with ColourPicker.cpp, GraffitiTagSave.cpp, GraffitiMenuEditor.cpp
and GraffitiMenuPages.cpp.
*/

#include "GraffitiMenuTypes.hpp"
#include "CTextureSlots.hpp"
#include "Language.hpp"
#include "PadHost.hpp"

// The marks of the entries on the menu, by offset in the menu
#define MARK(menu, offset) ((menu)->modelShown[(offset) - 0x2E9C])

// The models of the menu that the pages show or hide, by offset in the menu
#define ITEM(menu, offset) ((menu)->keyboardShown[(offset) - 0x319C])

// Address: 0x00128FD0
// Status: matching
// Takes the selected tags of the menu; when the menu has a picture (hasPicture) it also puts the menu on the
// state 0x11 and the variant of the tables of the page.
CGraffitiTagSelect::CGraffitiTagSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x200);
	this->state = 0;
	this->tagSize = 0;
	this->cursor = 0;
	this->pageOffset_MAYBE = 0;
	this->mainCursor = 0;
	this->lastCursor_MAYBE = 0;
	this->editorRestored = 0;
	menu->alpha = 1.0f;
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 5; j++) {
			this->tags[i].selected[j] = menu->tags[i].selected[j];
		}
	}
	menu->ClearEditor();
	menu->ClearColourPicker();
	menu->CreateRowQuads();
	if (menu->hasPicture != 0) {
		this->ShowList();
		menu->phase = 1;
		menu->mode = 0;
		this->tagSize = menu->variant;
		menu->StepEditor();
		menu->ResetLayer();
		menu->screen = 0x11;
		menu->rangeX_MAYBE = g_sceneRanges[this->tagSize].x;
		menu->rangeY_MAYBE = g_sceneRanges[this->tagSize].y;
		menu->rangeSize_MAYBE = g_sceneRanges[this->tagSize].size;
		menu->LoadTag(menu->tagCustom, menu->tagIndex);
	}
}

// Address: 0x00127E60
// Status: matching
// The page gives the tag selection back to the menu: it frees the four textures of the menu, copies the
// selected tags into the menu and lets it set itself up again.
CGraffitiTagSelect::~CGraffitiTagSelect() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (menu->keyA != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(menu->keyA);
	}
	if (menu->keyB != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(menu->keyB);
	}
	if (menu->keyC != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(menu->keyC);
	}
	if (menu->keyD != 0xFFFFFFFF) {
		g_textureSlots.ReleaseTexture(menu->keyD);
	}
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 5; j++) {
			menu->tags[i].selected[j] = this->tags[i].selected[j];
		}
	}
	menu->FreeColourPicker();
	menu->ReleaseRowQuads();
	menu->FreeEditor();
}

// Address: 0x00129160
// Status: matching
// The scalar deleting destructor (slot 0).

// Address: 0x00127F70
// Status: matching
// Not called by any function: the start routine of a thread that takes the pictures of the graffiti menu
// (globals 0x1C6 and 0x1C7) into the menu, sets the global 0x1C9 and ends the thread.
void PictureThread() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	DWORD first = g_lpActMan->GetGlobal((eGLOBAL)0x1C6);
	DWORD second = g_lpActMan->GetGlobal((eGLOBAL)0x1C7);
	menu->SaveTag(first, second);
	g_lpActMan->SetGlobal((eGLOBAL)0x1C9, 1);
	ExitThread(0);
}

// Address: 0x00129180
// Status: matching
// The timer of state 4 is stepped in its test (`if ((menu->cameraFrame += 1.0f) > 299.0f)`). In state 3 the return to
// the board (boardState and the tag's selection) is written in both arms of the cancel test; written once behind them,
// the dispatch's 5 took edi where the original keeps the 2 of the mode switch. In the fade of state 8, steps 2 and 1
// break to one call of DrawKeyboard behind the switch and step 0 has a call of its own: the not-done path of step 2
// then reaches the first copy of that tail, as in the original. The keyboard marks are cleared by a byte loop (memset
// loads the count before the address), the fade tail of phase 0 and 6 stays in case 0 when case 0 ends with break,
// sizeIndex is unsigned (fild with the 2^32 fix-up, jbe/jae), and the scroll sum is written doubled-first so the
// half-size product is evaluated first. The returns to the list in step 0 of the intro and in case 2 of the board
// are written out: with ShowList there too, 0 is no longer kept in ebx. Its callees InputYesNo, HasRoomFor, CheckHardDiskSpace and InputTagSize lie
// past 0x0012B52F, in the objects after (the forward calls force the edge), so their register use is not known to
// this unit.
// The frame of the page. It pulses the cursor colour (cursorPulse between 0x32 and 0xFF), clears the models
// shown, marks the tag size and wall, counts the parts of the tag (partCount) and runs its state
// (state): 0 starts, 1 is the intro (menu->phase: 4 the 300-frame title, 5 its fade, 0 waits
// for InputTagSize, 6 is the out-of-space box that can launch the dashboard), 2 and 3 are the pages
// (menu->mode 2, 3 or 4; mode 4 runs the board of saved tags by menu->boardState), 4 waits for
// InputYesNoBox2 and 5 for the fade. State 3 then runs the screen menu->screen.
// The editor pointer shares its stack slot with the CreateThread thread id.
void CGraffitiTagSelect::Exec0Default() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	CGraffitiEditor * editor = (CGraffitiEditor *)g_lpActMan->GetAction((eACTID)0x1DE3);
	CGraffitiMenu * page;
	int result;
	int choice;

	menu->cursorPulse2_MAYBE = 0xFF;
	if (menu->cursorPulseFalling == 0) {
		menu->cursorPulse++;
		if (menu->cursorPulse >= 0xFF) {
			menu->cursorPulse = 0xFF;
			menu->cursorPulseFalling = 1;
		}
	} else {
		menu->cursorPulse--;
		if (menu->cursorPulse <= 0x32) {
			menu->cursorPulse = 0x32;
			menu->cursorPulseFalling = 0;
		}
	}
	for (int i = 0; i < 128; i++) {
		menu->modelShown[i] = 0;
		menu->frame[i] = 0;
		menu->motion[i] = 0;
	}
	for (int key = 0; key < 70; key++) {
		menu->keyboardShown[key] = 0;
	}
	memset(&ITEM(menu, 0x31E2), 0, 12);
	memset(&ITEM(menu, 0x31EE), 0, 137);
	ITEM(menu, 0x31E2) = 1;
	MARK(menu, 0x2E9C) = 0;
	ITEM(menu, 0x31E3) = 1;
	ITEM(menu, 0x31E2 + g_wallByVariant[menu->variant]) = 1;
	switch (menu->cursorMode) {
	case 3:
		MARK(menu, 0x2EB1) = 1;
		break;
	case 2:
		MARK(menu, 0x2EAF) = 1;
		break;
	case 1:
		MARK(menu, 0x2EB0) = 1;
		break;
	}
	if (menu->screen != 3 || menu->zoomAnimation == 0) {
		menu->rangeSize_MAYBE = g_sceneRanges[menu->sizeIndex * 5 + this->tagSize].size;
	}
	this->partCount = 0;
	for (int row = 0; row < 3; row++) {
		for (int part = 0; part < 5; part++) {
			if (menu->parts[row * 5 + part].id >= 0) {
				this->partCount++;
			}
		}
	}

	switch (this->state) {
	case 0:
		this->state = 1;
		menu->cameraFrame = 0.0f;
		menu->phase = 1;
		return;
	case 4:
		result = menu->InputYesNoBox2(0);
		if (result == 1) {
			this->SetDelete(this);
			this->SetDeleteChild(this->m_lpChild);
			return;
		}
		if (result == -1) {
			this->state = this->previousState_MAYBE;
		}
		return;
	case 1:
		switch (menu->phase) {
		case 1:
			if (getSomeUnknownAllocated_0x6Field()) {
				menu->phase = 4;
				menu->cameraFrame = 0.0f;
				menu->skipCamera = 0;
				SetFadeEndColour(0, 1.0f / 60.0f);
			}
			return;
		case 4:
			if ((menu->cameraFrame += 1.0f) > 299.0f) {
				menu->phase = 5;
				menu->alpha = 0.0f;
				menu->cameraFrame = 299.0f;
				return;
			}
			if (menu->cameraFrame > 30.0f && menu->padState == 0 && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
				menu->cameraFrame = 298.0f;
				menu->skipCamera = 1;
				SOUND(menu)->PlayMenuSound(0);
			}
			if (menu->padState != 0) {
				menu->cameraFrame = 299.0f;
				menu->skipCamera = 1;
			}
			return;
		case 5:
			menu->alpha += 0.08f;
			if (menu->alpha >= 1.0f || menu->skipCamera != 0) {
				menu->alpha = 1.0f;
				menu->skipCamera = 0;
				menu->phase = 0;
				this->InputTagSize();
			}
			return;
		case 0:
			result = this->InputTagSize();
			if (result < 0) {
				SetFadeEndColour(0xFF000000, 0.05f);
				menu->phase = 2;
				return;
			}
			if (result <= 0) {
				return;
			}
			if (menu->CheckHardDiskSpace(this->tagSize) != TRUE) {
				menu->phase = 6;
				return;
			}
			page = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
			this->state = 2;
			page->scroll = -482.0f;
			this->pageOffset_MAYBE = 0;
			this->cursor = 0;
			menu->variant = this->tagSize;
			menu->mode = 0;
			menu->StepEditor();
			menu->ResetLayer();
			menu->screen = 0x11;
			menu->rangeX_MAYBE = g_sceneRanges[this->tagSize].x;
			menu->rangeY_MAYBE = g_sceneRanges[this->tagSize].y;
			menu->rangeSize_MAYBE = g_sceneRanges[this->tagSize].size;
			SetFadeEndColour(0xFF000000, 0.05f);
			this->state = 5;
			break;
		case 6:
			if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
				if (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA) {
					SOUND(menu)->PlayMenuSound(2);
					LD_LAUNCH_DASHBOARD launch;
					launch.dwReason = 2;
					launch.dwContext = 0;
					launch.dwParameter1 = 0;
					launch.dwParameter2 = 0;
					XLaunchNewImage(NULL, (LAUNCH_DATA *)&launch);
				}
				return;
			}
			SOUND(menu)->PlayMenuSound(0);
			menu->phase = 0;
			this->ShowList();
			this->pageOffset_MAYBE = 0;
			this->cursor = 0;
			menu->variant = this->tagSize;
			menu->mode = 0;
			menu->StepEditor();
			menu->ResetLayer();
			menu->screen = 0x11;
			menu->rangeX_MAYBE = g_sceneRanges[this->tagSize].x;
			menu->rangeY_MAYBE = g_sceneRanges[this->tagSize].y;
			menu->rangeSize_MAYBE = g_sceneRanges[this->tagSize].size;
			SetFadeEndColour(0xFF000000, 0.05f);
			this->state = 5;
			break;
		case 2:
			if (getSomeUnknownAllocated_0x6Field()) {
				this->SetDelete(this);
				this->SetDeleteChild(this->m_lpChild);
			}
			return;
		}
		return;
	case 5:
		if (getSomeUnknownAllocated_0x6Field()) {
			this->state = 2;
			SetFadeEndColour(0, 1.0f / 60.0f);
		}
		return;
	case 2:
		menu->cursorMode = 0;
		switch (menu->mode) {
		case 4:
			ITEM(menu, 0x31F8) = 1;
			ITEM(menu, 0x31EE) = 1;
			ITEM(menu, 0x31EF) = 1;
			break;
		case 3:
			MARK(menu, 0x2EEE) = 1;
			MARK(menu, 0x2EEF) = 1;
			MARK(menu, 0x2F1B) = 1;
			MARK(menu, 0x2ED9) = 1;
			menu->rangeSize_MAYBE = g_partsRangeSizes[this->tagSize];
			break;
		case 2:
			if (menu->padState == 0) {
				menu->StepEditor();
			}
			MARK(menu, 0x2EAD) = 1;
			MARK(menu, 0x2EAE) = 1;
			break;
		}
		menu->screen = 0x11;
		if (menu->phase == 0 && menu->padState == 0) {
			this->ReadEntryInput();
		}
		this->MarkChoosableEntries();
		if (menu->phase == 1 && getSomeUnknownAllocated_0x6Field()) {
			menu->phase = 0;
			SetFadeEndColour(0, 1.0f / 60.0f);
		}
		return;
	case 3:
		menu->cursorMode = 0;
		switch (menu->mode) {
		case 4:
			ITEM(menu, 0x31F8) = 1;
			ITEM(menu, 0x31EE) = 1;
			ITEM(menu, 0x31EF) = 1;
			menu->tagType = 5;
			switch (menu->boardState) {
			case -1:
				if (getSomeUnknownAllocated_0x6Field()) {
					menu->StartScan(8);
					menu->boardState = 13;
				}
				break;
			case 13:
				if (g_lpActMan->GetGlobal((eGLOBAL)0x1C8)) {
					SetFadeEndColour(0, 1.0f / 60.0f);
					menu->SavePixels(this->tagSize);
					menu->CapturePicture(this->tagSize);
					menu->FreeEditor();
					menu->CreateTextures();
					menu->CreateSizeQuads();
					menu->boardState = 0;
				}
				break;
			case 2:
				if (getSomeUnknownAllocated_0x6Field() && this->editorRestored != 0) {
					SetFadeEndColour(0, 1.0f / 60.0f);
					menu->boardState = 0;
					page = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
					this->state = 2;
					page->scroll = -482.0f;
					menu->mode = 2;
				} else if (this->editorRestored == 0) {
					this->editorRestored = 1;
					menu->FreeTextures();
					menu->ReleaseSizeQuads();
					menu->CreateEditor();
					menu->RestorePixels(this->tagSize);
				}
				break;
			case 3:
				menu->driveSlot = 8;
				menu->slotScanned[8] = menu->ScanHardDisk(8);
				menu->ResetBoardCursor();
				editor->ShowUsedParts();
				menu->boardState = 0;
				break;
			case 0:
				if (menu->padState != 0) {
					goto screen;
				}
				result = menu->InputBoardCell();
				if (result < 0) {
					SetFadeEndColour(0xFF000000, 0.05f);
					menu->boardState = 2;
					this->editorRestored = 0;
					return;
				}
				if (result > 0) {
					if (menu->column < 0 || menu->column > 6) {
						if (menu->driveSlot == 8) {
							if (menu->column == -1) {
								menu->page--;
								if (menu->page < 0) {
									menu->page = 0;
								}
							}
							if (menu->column == 7) {
								menu->page++;
								if (menu->page > 9) {
									menu->page = 9;
								}
							}
						}
					} else {
						menu->boardState = 1;
						menu->pageBoxEntry = 1;
						if (menu->driveSlot < 8) {
							menu->cellIndex = menu->row * 7 + menu->column;
							menu->fromHardDisk = 0;
						} else {
							menu->cellIndex = (menu->row + menu->page * 4) * 7 + menu->column;
							menu->fromHardDisk = 1;
						}
						this->pickedSize = menu->slotKind[menu->cellIndex];
						if (menu->slotGood[menu->cellIndex] == 0) {
							this->pickedSize = -1;
						}
						if (menu->HasRoomFor(this->tagSize, this->pickedSize) != TRUE) {
							menu->boardState = 9;
							return;
						}
						if (menu->slotGood[menu->cellIndex] != 0) {
							menu->boardState = 5;
						}
					}
				}
				break;
			case 7:
			case 8:
			case 9:
				if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
					SOUND(menu)->PlayMenuSound(0);
					menu->boardState = 3;
				}
				break;
			case 5:
				menu->variant = this->pickedSize = menu->slotKind[menu->cellIndex];
				if (menu->LoadTagPicture(menu->fromHardDisk, menu->cellIndex) == 0) {
					menu->boardState = 7;
					return;
				}
				this->previousTag = menu->tags[0].selected[menu->variant];
				menu->tags[0].selected[menu->variant] = menu->cellIndex;
				menu->variant = this->tagSize;
				menu->boardState = 10;
				menu->tagFade = 0.0f;
				break;
			case 10:
				menu->tagFade += 0.08f;
				if (menu->tagFade >= 1.0f) {
					menu->tagFade = 1.0f;
					menu->boardState = 1;
				}
				break;
			case 11:
				menu->tagFade -= 0.08f;
				if (menu->tagFade <= 0.0f) {
					menu->tagFade = 0.0f;
					menu->boardState = 0;
				}
				break;
			case 1:
				choice = 0;
				if (menu->padState != 0) {
					goto screen;
				}
				if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
					menu->pageBoxEntry = 0;
					SOUND(menu)->PlayMenuSound(3);
				}
				if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
					menu->pageBoxEntry = 1;
					SOUND(menu)->PlayMenuSound(3);
				}
				if (menu->pageBoxEntry < 0 || menu->pageBoxEntry > 1) {
					menu->pageBoxEntry = 1;
				}
				if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
					if (menu->pageBoxEntry == 0) {
						choice = 1;
						SOUND(menu)->PlayMenuSound(0);
					} else {
						choice = -1;
						SOUND(menu)->PlayMenuSound(2);
					}
				}
				if (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA) {
					SOUND(menu)->PlayMenuSound(2);
					menu->boardState = this->pickedSize == -1 ? 0 : 11;
					menu->tags[0].selected[this->pickedSize] = this->previousTag;
				} else {
					if (choice == 1) {
						DWORD threadId;
						menu->boardState = 6;
						g_lpActMan->SetGlobal((eGLOBAL)0x1C6, menu->fromHardDisk);
						g_lpActMan->SetGlobal((eGLOBAL)0x1C7, menu->cellIndex);
						g_lpActMan->SetGlobal((eGLOBAL)0x1C9, 0);
						CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)PictureThread, NULL, 0, &threadId);
						return;
					}
					if (choice >= 0) {
						break;
					}
					menu->boardState = this->pickedSize == -1 ? 0 : 11;
					menu->tags[0].selected[this->pickedSize] = this->previousTag;
				}
				break;
			case 6:
				if (g_lpActMan->GetGlobal((eGLOBAL)0x1C9)) {
					menu->tags[0].selected[this->pickedSize] = this->previousTag;
					SetFadeEndColour(0xFF000000, 0.05f);
					menu->boardState = 2;
					this->editorRestored = 0;
					return;
				}
				break;
			}
			break;
		case 3:
			MARK(menu, 0x2EEE) = 1;
			MARK(menu, 0x2EEF) = 1;
			if (menu->screen == 9) {
				MARK(menu, 0x2F1A) = 1;
			} else if (menu->screen == 13) {
				MARK(menu, 0x2F1B) = 1;
			} else if (menu->screen != 8) {
				MARK(menu, 0x2F19) = 1;
			}
			MARK(menu, 0x2ED9) = 1;
			menu->rangeSize_MAYBE = g_partsRangeSizes[this->tagSize];
			break;
		case 2:
			MARK(menu, 0x2EAD) = 1;
			MARK(menu, 0x2EAE) = 1;
			break;
		}
		if (menu->padState == 0) {
			menu->StepEditor();
			if (menu->mode != 4 && menu->screen != 6 && menu->screen != 8 &&
			    (menu->screen != 3 || menu->zoomAnimation == 0) &&
			    (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA)) {
				this->ShowList();
				SOUND(menu)->PlayMenuSound(2);
				return;
			}
		}
		break;
	default:
		return;
	}

screen:
	this->MarkChoosableEntries();
	switch (menu->screen) {
	case 4:
		result = menu->InputYesNoBox();
		if (result == 1) {
			menu->ClearPictures();
			break;
		}
		if (result != -1) {
			return;
		}
		break;
	case 6:
		if (menu->mode == 4) {
			return;
		}
		if (menu->boardState == -1) {
			if (!getSomeUnknownAllocated_0x6Field()) {
				return;
			}
			SetFadeEndColour(0, 1.0f / 60.0f);
			menu->mode = 4;
			menu->boardState = -1;
			menu->tagType = 5;
			menu->driveSlot = 8;
			menu->ResetBoardCursor();
			SetFadeEndColour(0xFF000000, 0.05f);
			return;
		}
		result = menu->InputYesNo();
		if (result == 1) {
			menu->boardState = -1;
			SetFadeEndColour(0xFF000000, 0.05f);
			menu->driveSlot = 8;
			menu->ResetBoardCursor();
			return;
		}
		if (result != -1) {
			return;
		}
		break;
	case 7:
		if (menu->phase == 1) {
			MARK(menu, 0x2EBC) = 1;
			MARK(menu, 0x2EC0) = 1;
			MARK(menu, 0x2EBF) = 1;
			MARK(menu, 0x2EBA) = 1;
			if (getSomeUnknownAllocated_0x6Field()) {
				this->SetDelete(this);
				this->SetDeleteChild(this->m_lpChild);
			}
			return;
		}
		result = menu->InputYesNoBox2(1);
		if (result == 1) {
			SetFadeEndColour(0xFF000000, 0.05f);
			menu->phase = 1;
			return;
		}
		if (result != -1) {
			return;
		}
		break;
	case 1:
		menu->StepStamp();
		if (menu->padState == 0) {
			menu->cursorMode = 3;
		}
		return;
	case 8:
		switch (menu->keyboardPhase) {
		case 2:
			this->keyboardFade -= 0.08f;
			if (this->keyboardFade <= 0.0f) {
				this->keyboardFade = 0.0f;
				goto back;
			}
			break;
		case 1:
			menu->showKeyGlyph = 1;
			if (menu->padState == 0 && menu->InputKeyboard()) {
				menu->keyboardPhase = 2;
				this->keyboardFade = 1.0f;
			}
			break;
		case 0:
			this->keyboardFade += 0.08f;
			if (this->keyboardFade >= 1.0f) {
				this->keyboardFade = 1.0f;
				menu->keyboardPhase = 1;
			}
			menu->DrawKeyboard();
			return;
		default:
			return;
		}
		menu->DrawKeyboard();
		return;
	case 14:
		if (menu->padState == 0) {
			menu->SelectPart();
			menu->StepPartValue();
		}
		return;
	case 9:
		if (menu->padState == 0) {
			menu->SelectPart();
			menu->StepPartColour();
		}
		return;
	case 10:
		if (menu->padState == 0) {
			menu->SelectPart();
			menu->InputMove();
		}
		return;
	case 11:
		if (menu->padState == 0) {
			menu->SelectPart();
			menu->InputScale();
		}
		return;
	case 12:
		if (menu->padState == 0) {
			menu->SelectPart();
			menu->InputTurn();
		}
		return;
	case 15:
		if (this->partCount == 0) {
			break;
		}
		if (menu->padState == 0) {
			menu->SelectPart();
			menu->ClearPart();
		}
		return;
	case 13:
		if (menu->padState == 0) {
			menu->StepPenSize();
		}
		return;
	case 0:
		if (menu->padState == 0) {
			menu->PreviousTool();
			menu->InputColourPicker();
			menu->cursorMode = 1;
		}
		MARK(menu, 0x2EB2) = 1;
		return;
	case 2:
		if (menu->padState == 0) {
			menu->PreviousTool();
			menu->cursorMode = 2;
		}
		return;
	case 3:
		MARK(menu, 0x2ED5) = 1;
		MARK(menu, 0x2ED7) = 1;
		MARK(menu, 0x2ED8) = 1;
		menu->motion[0x3C] = 0;
		menu->frame[0x3C] = (float)menu->sizeIndex;
		if (menu->zoomAnimation != 0) {
			if (menu->zoomAnimation == 1) {
				menu->rangeSize_MAYBE -= 16.0f;
				if (menu->rangeSize_MAYBE <= g_sceneRanges[menu->sizeIndex * 5 + this->tagSize].size) {
					menu->rangeSize_MAYBE = g_sceneRanges[menu->sizeIndex * 5 + this->tagSize].size;
					menu->zoomAnimation = 0;
				}
			} else if (menu->zoomAnimation == 2) {
				menu->rangeSize_MAYBE += 16.0f;
				if (menu->rangeSize_MAYBE >= g_sceneRanges[menu->sizeIndex * 5 + this->tagSize].size) {
					menu->rangeSize_MAYBE = g_sceneRanges[menu->sizeIndex * 5 + this->tagSize].size;
					menu->zoomAnimation = 0;
				}
			}
			return;
		}
		if (menu->padState == 0) {
			if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) && menu->sizeIndex > 0) {
				SOUND(menu)->PlayMenuSound(3);
				menu->zoomAnimation = 2;
				menu->scrollX *= 0.5f;
				menu->sizeIndex--;
				menu->scrollY *= 0.5f;
				menu->brushX *= 0.5f;
				menu->brushY *= 0.5f;
				menu->lastBrushX *= 0.5f;
				menu->lastBrushY *= 0.5f;
			}
			if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) && menu->sizeIndex < 2) {
				SOUND(menu)->PlayMenuSound(3);
				menu->zoomAnimation = 1;
				menu->brushX += menu->brushX;
				menu->sizeIndex++;
				menu->brushY += menu->brushY;
				menu->lastBrushX += menu->lastBrushX;
				menu->lastBrushY += menu->lastBrushY;
				menu->scrollX = menu->scrollX + menu->scrollX + menu->brushX * 0.5f;
				menu->scrollY = menu->scrollY + menu->scrollY + menu->brushY * 0.5f;
			}
		}
		if (g_pictureFrames[menu->sizeIndex * 5 + menu->variant].width - g_pictureFrames[menu->sizeIndex * 5 + menu->variant].left < menu->scrollX) {
			menu->scrollX = g_pictureFrames[menu->sizeIndex * 5 + menu->variant].width - g_pictureFrames[menu->sizeIndex * 5 + menu->variant].left;
		}
		if (menu->scrollX < 0.0f) {
			menu->scrollX = 0.0f;
		}
		if (g_pictureFrames[menu->sizeIndex * 5 + menu->variant].height - g_pictureFrames[menu->sizeIndex * 5 + menu->variant].top < menu->scrollY) {
			menu->scrollY = g_pictureFrames[menu->sizeIndex * 5 + menu->variant].height - g_pictureFrames[menu->sizeIndex * 5 + menu->variant].top;
		}
		if (menu->scrollY < 0.0f) {
			menu->scrollY = 0.0f;
		}
		menu->rangeX_MAYBE = g_sceneRanges[this->tagSize + menu->sizeIndex * 5].x;
		menu->rangeY_MAYBE = g_sceneRanges[this->tagSize + menu->sizeIndex * 5].y;
		menu->rangeSize_MAYBE = g_sceneRanges[this->tagSize + menu->sizeIndex * 5].size;
		menu->zoomAnimation = 0;
		if (menu->padState != 0 || !(g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
			return;
		}
		SOUND(menu)->PlayMenuSound(0);
		break;
	default:
		return;
	}
back:
	this->ShowList();
}

// Address: 0x00127FD0
// Status: matching
// The input of the page that lists the entries of the menu (the first eight in the mode 2, eight more in the
// mode 3): up and down move the cursor (held for a while they repeat), A or start choose the entry, B goes
// back to the list of the mode 2.
void CGraffitiTagSelect::ReadEntryInput() {
	WORD last = 0;
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (menu->mode == 2) {
		last = 6;
	} else if (menu->mode == 3) {
		last = 7;
		if (this->partCount == 0) {
			last = 0;
		}
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
		menu->holdLeft++;
	} else {
		menu->holdLeft = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
		menu->holdRight++;
	} else {
		menu->holdRight = 0;
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || menu->holdLeft > 0x19) {
		SOUND(menu)->PlayMenuSound(3);
		if (menu->holdLeft > 0x19) {
			menu->holdLeft = 0x14;
		}
		if (--this->cursor < 0) {
			this->cursor = last;
		}
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || menu->holdRight > 0x19) {
		SOUND(menu)->PlayMenuSound(3);
		if (menu->holdRight > 0x19) {
			menu->holdRight = 0x14;
		}
		if (++this->cursor > last) {
			this->cursor = 0;
		}
	}
	if (this->cursor > last) {
		this->cursor = 0;
	}
	if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 0x0A)) {
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x05) {
		SOUND(menu)->PlayMenuSound(0);
		WORD base = 0;
		if (menu->mode == 3) {
			base = 8;
		}
		int entry = g_mainEntryScreens[base + this->cursor];
		if (entry == 5) {
			menu->mode = 3;
			this->mainCursor = this->cursor;
			this->cursor = 0;
			return;
		}
		if (entry == 0x10) {
			menu->mode = 2;
			this->cursor = this->mainCursor;
			return;
		}
		this->state = 3;
		menu->screen = entry;
		menu->zoomAnimation = 0;
		menu->scroll = -482.0f;
		menu->phase = 0;
		switch (entry) {
		case 3:
			menu->rangeX_MAYBE = g_sceneRanges[this->tagSize + menu->sizeIndex * 5].x;
			menu->rangeY_MAYBE = g_sceneRanges[this->tagSize + menu->sizeIndex * 5].y;
			menu->rangeSize_MAYBE = g_sceneRanges[this->tagSize + menu->sizeIndex * 5].size;
			break;
		case 6:
			menu->thirdBoxEntry_MAYBE = 0;
			menu->pageBoxEntry = 1;
			break;
		case 7:
			menu->boxEntry = 1;
			break;
		case 4:
			menu->yesNoBoxEntry = 1;
			break;
		case 8:
			menu->keyboardPage = 0;
			menu->keyboardColumn = 0;
			menu->keyboardRow = 0;
			menu->keyboardPart = 0;
			menu->keyboardPhase = 0;
			this->keyboardFade = 0;
			break;
		case 9:
		case 10:
		case 11:
		case 12:
		case 13:
		case 14:
		case 15:
			menu->selectedPart = 0;
			break;
		}
	}
	} else {
		if (menu->mode == 3) {
			menu->mode = 2;
			this->cursor = this->mainCursor;
			SOUND(menu)->PlayMenuSound(2);
			return;
		}
		this->state = 3;
		menu->screen = 7;
		menu->zoomAnimation = 0;
		menu->scroll = -482.0f;
		menu->phase = 0;
		menu->boxEntry = 1;
		SOUND(menu)->PlayMenuSound(2);
	}
}

// Address: 0x001282C0
// Status: matching
// Marks the entries of the page that can be chosen and the one under the cursor (the mark after the pair
// of the chosen entry is set, the mark of the entry itself cleared).
void CGraffitiTagSelect::MarkChoosableEntries() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	switch (menu->mode) {
	case 3: {
		int entry = g_mainEntryScreens[8 + this->cursor];
		MARK(menu, 0x2EEE) = 1;
		MARK(menu, 0x2EEF) = 1;
		MARK(menu, 0x2ED9) = 1;
		MARK(menu, 0x2EDC) = 1;
		MARK(menu, 0x2EDE) = 1;
		MARK(menu, 0x2EE0) = 1;
		MARK(menu, 0x2EE2) = 1;
		MARK(menu, 0x2EE6) = 1;
		MARK(menu, 0x2EE8) = 1;
		MARK(menu, 0x2EEC) = 1;
		MARK(menu, 0x2EEA) = 1;
		if (entry == 8) {
			MARK(menu, 0x2EE3) = 1;
			MARK(menu, 0x2EE2) = 0;
		} else if (entry == 9) {
			MARK(menu, 0x2EDD) = 1;
			MARK(menu, 0x2EDC) = 0;
		} else if (entry == 0xD) {
			MARK(menu, 0x2EDF) = 1;
			MARK(menu, 0x2EDE) = 0;
		} else if (entry == 0xE) {
			MARK(menu, 0x2EE1) = 1;
			MARK(menu, 0x2EE0) = 0;
		} else if (entry == 0xC) {
			MARK(menu, 0x2EE7) = 1;
			MARK(menu, 0x2EE6) = 0;
		} else if (entry == 0xB) {
			MARK(menu, 0x2EE9) = 1;
			MARK(menu, 0x2EE8) = 0;
		} else if (entry == 0xA) {
			MARK(menu, 0x2EED) = 1;
			MARK(menu, 0x2EEC) = 0;
		} else if (entry == 0xF) {
			MARK(menu, 0x2EEB) = 1;
			MARK(menu, 0x2EEA) = 0;
		}
		MARK(menu, 0x2E9D) = 1;
		MARK(menu, 0x2E9F) = 1;
		MARK(menu, 0x2EA1) = 1;
		MARK(menu, 0x2EA3) = 1;
		MARK(menu, 0x2EA5) = 1;
		MARK(menu, 0x2EA7) = 1;
		MARK(menu, 0x2EA9) = 1;
		MARK(menu, 0x2EAC) = 1;
		break;
	}
	case 2: {
		int entry = g_mainEntryScreens[this->cursor];
		MARK(menu, 0x2E9F) = 1;
		MARK(menu, 0x2EA1) = 1;
		MARK(menu, 0x2EA3) = 1;
		MARK(menu, 0x2EA5) = 1;
		MARK(menu, 0x2EA7) = 1;
		MARK(menu, 0x2EA9) = 1;
		MARK(menu, 0x2EAB) = 1;
		if (this->state != 3 || menu->screen != 7) {
			if (entry == 0) {
				MARK(menu, 0x2E9F) = 0;
				MARK(menu, 0x2EA0) = 1;
			} else if (entry == 1) {
				MARK(menu, 0x2EA9) = 0;
				MARK(menu, 0x2EAA) = 1;
			} else if (entry == 2) {
				MARK(menu, 0x2EA3) = 0;
				MARK(menu, 0x2EA4) = 1;
			} else if (entry == 3) {
				MARK(menu, 0x2EA5) = 0;
				MARK(menu, 0x2EA6) = 1;
			} else if (entry == 4) {
				MARK(menu, 0x2EA1) = 0;
				MARK(menu, 0x2EA2) = 1;
			} else if (entry == 5) {
				MARK(menu, 0x2EAB) = 0;
				MARK(menu, 0x2EAC) = 1;
			} else if (entry == 6) {
				MARK(menu, 0x2EA8) = 1;
				MARK(menu, 0x2EA7) = 0;
			}
		}
		break;
	}
	}
}

// Back to the list (state 2), with the menu scrolled in from the left.
inline void CGraffitiTagSelect::ShowList() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	this->state = 2;
	menu->scroll = -482.0f;
}

// Address: 0x0012B280
// Status: matching
// Pass 9 draws the page: the scene by the state of the page (1 and 5 hand over to 0x0012F600), the
// hints of the two buttons and the message for a missing controller, inside a begin and end of
// the graphics interface.
void CGraffitiTagSelect::DrawListDefault(unsigned phase) {
	if (phase == 9) {
		CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
		this->showOkHint = 0;
		this->showBackHint = 0;
		if (g_pMGameGLInterface->return0() >= 0) {
			switch (this->state) {
			case 1:
			case 5:
				if (menu->phase == 6) {
					menu->listShown[0x79] = 1;
				}
				this->DrawTagList();
				break;
			case 4:
				this->DrawSceneWithHint();
				this->DrawForeground();
				break;
			case 2:
				this->showBackHint = 1;
				this->showOkHint = 1;
				this->DrawSceneWithHint();
				this->DrawForeground();
				this->DrawScrollingText(menu->screen);
				break;
			case 3:
				this->showBackHint = 1;
				if (menu->screen == 7) {
					menu->listShown[0x79] = 1;
					CGraffitiEditor * editor = (CGraffitiEditor *)g_lpActMan->GetAction((eACTID)0x1DE3);
					g_pMGameGLInterface->SetDepthBias(-9.0f);
					editor->DrawListModels(0);
					g_pMGameGLInterface->SetDepthBias(0.0f);
				}
				if (menu->screen == 8) {
					if (menu->padState == 0 && menu->keyboardPhase == 1) {
						menu->modelShown[0x5D] = 1;
					}
					this->showBackHint = 0;
				}
				if (menu->mode == 4) {
					this->showBackHint = 0;
				}
				this->DrawSceneWithHint();
				this->DrawForeground();
				this->DrawScrollingText(menu->screen);
				if (menu->screen == 7 && menu->padState == 0) {
					drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, g_eraseWarningTexts[g_Language.Get()][0]);
				}
				break;
			}
			if (this->showBackHint != 0) {
				menu->secondPointerX = -25.0f;
				menu->secondPointerY = 15.0f;
				menu->secondPointerZ = 100.0f;
				menu->DrawPointer(1);
				drawTextEx(80.0f, 78.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, g_backHintTexts[g_Language.Get()][0]);
			}
			if (this->showOkHint != 0) {
				menu->firstPointerX = -16.0f;
				menu->firstPointerY = 15.0f;
				menu->firstPointerZ = 100.0f;
				menu->DrawPointer(0);
				drawTextEx(170.0f, 78.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, g_okHintTexts[g_Language.Get()][0]);
			}
			if (menu->padState != 0) {
				menu->showReconnectControllerMessage();
			}
			g_pMGameGLInterface->ReturnZeroAlt();
		}
	}
}

// Address: 0x0012B180
// Status: matching
// Draws the scene and under it the hint text of the selected entry (the text is not drawn while
// a selection is being made in the states 3 and 4).
void CGraffitiTagSelect::DrawSceneWithHint() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	switch (menu->mode) {
	case 3: {
		this->DrawScene();
		int index = this->cursor + 8;
		if (this->state == 3) {
			if (menu->screen == 8) {
				return;
			}
			drawTextEx(68.0f, 376.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_entryHintTexts[g_Language.Get()][index]);
		} else {
			drawTextEx(68.0f, 376.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_entryHintTexts[g_Language.Get()][index]);
		}
		return;
	}
	case 2:
		this->DrawScene();
		if ((this->state != 3 || menu->screen != 7) && this->state != 4) {
			int index = this->cursor;
			drawTextEx(54.0f, 370.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_entryHintTexts[g_Language.Get()][index]);
		}
		return;
	}
}

// File-local storage of this object: DrawScene keeps the motion frame on the FPU across the int load of
// the frame count, which VC7 only does for a static whose address is never taken.
// Address: 0x00258FA0
static UINT  g_pulseRising = {0};   // direction of the pulse of g_pulseAlpha
// Address: 0x00258FA4
static float g_cursorMotionFrame_MAYBE = {0};   // the frame of the motion of the wall

// The middle of the brush, which is 80 by 96
inline float brushCentreX(CGraffitiMenu * menu) {
	return menu->brushX + 40.0f;
}
inline float brushCentreY(CGraffitiMenu * menu) {
	return menu->brushY + 48.0f;
}

// Address: 0x0012A640
// Status: matching
// The colour calls take their model from a local loaded before the test (`model`): VC7 then loads
// models[i] into ecx ahead of the branch, the colour arguments are pushed in each arm and both arms share
// one call (cases 1..0xF and 0x40.. share it across the cases too, and their slot 5 calls stay apart from
// the motion-frame call). Written through menu->models[i] in each arm, the load sinks into the arms and the
// slot 5 calls merge with the motion-frame call instead. For the lit models the local alone is not
// enough: with a single `i != 0x13` test VC7 forwards the local into the call block; the second test
// `|| i == 0x14` (always false when the first fails, so jump threading removes it) gives the call block a
// second predecessor and keeps the load before the branch, as in the original. The z argument of case 0x54
// is a local so that the doubling of f is scheduled after the push of y. The motion frame (+0x8c) matches
// with g_cursorMotionFrame_MAYBE as a file-local static.
// Draws the scene of the menu: the pulse of the highlighted model and the frame of the wall motion
// advance; the camera looks at the selected box; the 12 wall models are drawn, then the 128 models by
// kind (the page models with their own transform, the lit models 0x13 to 0x15, the model 0x30, the
// rest with a motion frame when they have one).
void CGraffitiTagSelect::DrawScene() {
	UINT keys[2] = { 1, 0 };
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	CGraffitiCamera * camera = (CGraffitiCamera *)g_lpActMan->GetAction((eACTID)0x1DE6);
	if (g_pulseRising == 0) {
		g_pulseAlpha -= 8;
		if (g_pulseAlpha <= 0x60) {
			g_pulseRising = 1;
		}
	} else {
		g_pulseAlpha += 8;
		if (g_pulseAlpha >= 0xFF) {
			g_pulseRising = 0;
		}
	}
	Motion * motion = menu->motionDat[1];
	if (motion != NULL) {
		g_cursorMotionFrame_MAYBE += 1.0f;
		if (g_cursorMotionFrame_MAYBE >= (float)motion->frames) {
			g_cursorMotionFrame_MAYBE = 0.0f;
		}
	}
	if (g_pMGameGLInterface->return0() >= 0) {
		if (g_alphaBlendEnabled != 1) {
			g_alphaBlendEnabled = 1;
			g_pMGameGLInterface->setAlphaBlendEnabled(1);
		}
		if (g_lighting != 1) {
			g_lighting = 1;
			g_pMGameGLInterface->setLighting(1);
		}
		if (g_textureOps[0] != 2) {
			g_textureOps[0] = 2;
			g_pMGameGLInterface->setTextureOps(0, 2);
		}
		if (g_textureOps[1] != 0) {
			g_textureOps[1] = 0;
			g_pMGameGLInterface->setTextureOps(1, 0);
		}
		g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
		g_pMGameGLInterface->setRenderTargetFromArray(-1);
		g_pMGameGLInterface->setViewport(NULL);
		float x = 0.0f;
		float y = 0.0f;
		if (menu->mode != 3) {
			if (g_cameraFollowsBrush[menu->sizeIndex][menu->variant] != 0) {
				x = brushCentreX(menu);
				y = brushCentreY(menu);
				if (menu->sizeIndex == 1) {
					x = x * 0.5f;
				}
				if (menu->sizeIndex == 2) {
					x = x * 0.25f;
				}
				if (menu->sizeIndex == 1) {
					y = y * 0.5f;
				}
				if (menu->sizeIndex == 2) {
					y = y * 0.25f;
				}
				x = x - g_pictureSizes[menu->variant].width * 0.5f;
				y = y - g_pictureSizes[menu->variant].height * 0.5f;
			}
		}
		x = x * g_pictureScales[menu->variant].x;
		y = -(y * g_pictureScales[menu->variant].y);
		PushMatrix();
		camera->target.x = camera->eye.x = x;
		camera->target.y = camera->eye.y = y;
		LookAt(&camera->eye.x, &camera->target.x, 0);
		for (int i = 0; i < 12; i++) {
			if (menu->wallShown[i] != 0) {
				PushMatrix();
				menu->wallProgress[i]->entryList->SetTextureTransformKind(0, 0);
				if (i == 0 || i == 1) {
					TranslateZ(menu->rangeSize_MAYBE);
					menu->wallProgress[i]->flags &= ~1;
					menu->wallProgress[i]->flags |= 1;
					menu->wallProgress[i]->drawMode = 0;
					menu->wallProgress[i]->Draw(0, 0);
				} else {
					g_pMGameGLInterface->SetAddressMode(0, 0);
					keys[1] = menu->keyB;
					menu->wallProgress[i]->partTextures = keys;
					TranslateZ(menu->rangeSize_MAYBE);
					menu->wallProgress[i]->flags &= ~1;
					menu->wallProgress[i]->drawMode = 0;
					menu->wallProgress[i]->Draw(0, 0);
					if (g_texIndexPerStage[0] != -1) {
						g_texIndexPerStage[0] = -1;
						g_pMGameGLInterface->setTextureByIndex(0, -1);
					}
					g_pMGameGLInterface->SetAddressMode(0, 1);
				}
				menu->wallProgress[i]->entryList->ResetTextureTransform(0);
				PopMatrix();
			}
		}
		camera->SetFarViewCamera();
		PopMatrix();
		for (int i = 0; i < 0x80; i++) {
			if (menu->modelShown[i] == 0) {
				continue;
			}
			menu->models[i]->entryList->SetTextureTransformKind(0, 0);
			menu->models[i]->drawMode = 0;
			menu->models[i]->SetPartColour(0xFFFFFFFF);
			menu->models[i]->flags &= ~1;
			switch (i) {
			case 0x13:
			case 0x14:
			case 0x15: {
				PushIdentityMatrix();
				SetTranslateTransformed(menu->cursorX - x, menu->cursorY - y, menu->rangeSize_MAYBE);
				LightSettings light;
				g_lightStack.CopyDefaultPart(&light);
				light.fogEnable = FALSE;
				light.lightDirection1.x = 0.0f;
				light.lightDirection1.y = 0.0f;
				light.lightDirection1.z = 1.0f;
				light.lightColour = 0xFFFFFF;
				light.ambient = 0;
				g_lightStack.PushPart();
				g_lightStack.SetPart(&light);
				g_lightStack.ApplyPartLights(FALSE);
				menu->models[i]->flags &= ~1;
				Progress * model = menu->models[i];
				if (i != 0x13 || i == 0x14) {
					model->SetPartColour((((menu->colourR | 0xFFFFFF00) << 8 | menu->colourG) << 8) | menu->colourB);
				}
				menu->models[i]->drawMode = 0;
				if (i == 0x14) {
					if (menu->still == 0x4BF) {
						((CCharacterGrid *)menu)->PlayMenuSound(7);
					}
					if (menu->still >= 0x4B0 && menu->sprayDelay == 0) {
						menu->models[0x14]->Draw(menu->motionDat[1], g_cursorMotionFrame_MAYBE);
						if (menu->still >= 0x4EC) {
							menu->still = 0;
						}
					} else {
						menu->models[0x14]->Draw(0, 0);
					}
				} else {
					menu->models[i]->Draw(0, 0);
				}
				g_lightStack.PopPart();
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			}
			case 0x30:
				PushMatrix();
				g_pMGameGLInterface->SetDepthBias(-9.0f);
				g_stampU = g_stampOffsets[menu->stamp].u;
				g_stampV = g_stampOffsets[menu->stamp].v;
				menu->models[i]->flags &= ~1;
				menu->models[i]->entryList->SetTextureTransformKind(0, 7);
				menu->models[i]->entryList->SetTextureTransform(0, g_stampTexTransform);
				SetTranslateTransformed(menu->partsX, menu->partsY, menu->partsZ);
				menu->models[i]->Draw(0, 0);
				menu->models[i]->entryList->ResetTextureTransform(0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			case 0x54:
			case 0x55:
			case 0x5D: {
				PushMatrix();
				float f;
				if (menu->screen == 8) {
					f = (float)menu->keyboardPart;
					g_pMGameGLInterface->SetDepthBias(-11.0f);
				} else {
					f = (float)menu->selectedPart;
					g_pMGameGLInterface->SetDepthBias(-9.0f);
				}
				if (f < 0.0f) {
					if (f == -2.0f) {
						f = 0.0f;
					} else {
						f = 2.6f;
					}
				}
				float z = menu->partsZ - 0.01f;
				SetTranslateTransformed(f + f + menu->partsX, menu->partsY, z);
				menu->models[i]->Draw(0, 0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			}
			case 1:
			case 3:
			case 5:
			case 7:
			case 9:
			case 0xB:
			case 0xD:
			case 0xF: {
				PushMatrix();
				g_pMGameGLInterface->SetDepthBias(-9.0f);
				SetTranslateTransformed(menu->partsX, menu->partsY, menu->partsZ);
				menu->models[i]->drawMode = 0;
				menu->models[i]->flags &= ~1;
				Progress * model = menu->models[i];
				if (this->state == 3) {
					model->SetPartColour(0xFF606060);
				} else {
					model->SetPartColour(0xFFFFFFFF);
				}
				menu->models[i]->Draw(0, 0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			}
			case 0x40:
			case 0x42:
			case 0x44:
			case 0x46:
			case 0x4A:
			case 0x4C:
			case 0x4E:
			case 0x50: {
				PushMatrix();
				g_pMGameGLInterface->SetDepthBias(-9.0f);
				SetTranslateTransformed(menu->partsX, menu->partsY, menu->partsZ);
				menu->models[i]->drawMode = 0;
				menu->models[i]->flags &= ~1;
				Progress * model = menu->models[i];
				if (menu->mode == 3) {
					if (this->partCount == 0 && i != 0x46) {
						model->SetPartColour(0xFF606060);
					}
				} else {
					model->SetPartColour(0xFFFFFFFF);
				}
				menu->models[i]->Draw(0, 0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			}
			case 4:
			case 6:
			case 8:
			case 0xA:
			case 0xC:
			case 0xE:
			case 0x10:
			case 0x11:
			case 0x12:
			case 0x18:
			case 0x1C:
			case 0x1F:
			case 0x23:
			case 0x26:
			case 0x2A:
			case 0x41:
			case 0x43:
			case 0x45:
			case 0x47:
			case 0x4B:
			case 0x4D:
			case 0x4F:
			case 0x51:
			case 0x52:
			case 0x53:
				PushMatrix();
				g_pMGameGLInterface->SetDepthBias(-9.0f);
				SetTranslateTransformed(menu->partsX, menu->partsY, menu->partsZ);
				menu->models[i]->drawMode = 2;
				menu->models[i]->flags &= ~1;
				menu->models[i]->flags |= 1;
				menu->models[i]->Draw(0, 0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			case 0x17:
			case 0x1B:
			case 0x1E:
			case 0x22:
			case 0x25:
			case 0x29:
				PushMatrix();
				g_pMGameGLInterface->SetDepthBias(-9.0f);
				SetTranslateTransformed(menu->partsX, menu->partsY, menu->partsZ);
				menu->models[i]->Draw(0, 0);
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			default:
				PushMatrix();
				g_pMGameGLInterface->SetDepthBias(-9.0f);
				SetTranslateTransformed(menu->partsX, menu->partsY, menu->partsZ);
				if (menu->frame[i] == 0.0f) {
					menu->models[i]->Draw(0, 0);
				} else {
					menu->models[i]->Draw(menu->motionDat[menu->motion[i]], menu->frame[i]);
				}
				g_pMGameGLInterface->SetDepthBias(0.0f);
				break;
			}
			PopMatrix();
			menu->models[i]->entryList->ResetTextureTransform(0);
		}
		if (menu->selectionModel >= 0x58 && menu->selectionModel <= 0x5C) {
			PushMatrix();
			TranslateZ(menu->rangeSize_MAYBE);
			menu->models[menu->selectionModel]->drawMode = 0;
			menu->models[menu->selectionModel]->flags &= ~1;
			menu->models[menu->selectionModel]->SetPartColour((g_pulseAlpha | 0xFFFFFF00) << 16);
			menu->models[menu->selectionModel]->Draw(0, 0);
			PopMatrix();
		}
		if (this->state == 3 && menu->screen == 8) {
			this->DrawKeyboardModels(this->keyboardFade);
		}
		g_pMGameGLInterface->ReturnZeroAlt();
	}
}

// Address: 0x0012B0A0
// Status: matching
// The reset of the texture stages is written in each case: one copy after the switch takes the loaded index
// and the -1 in the other registers (VC7 merges the two tails itself).
// Draws the foreground of the page of the menu that is shown (mode 2, 3 or 4) with the
// texture stages reset around it.
void CGraffitiTagSelect::DrawForeground() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	switch (menu->mode) {
	case 4:
		this->DrawCurrentPage();
		return;
	case 3:
		g_pMGameGLInterface->SetAddressMode(0, 0);
		g_pMGameGLInterface->SetAddressMode(1, 0);
		this->RenderUnlitParts();
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		g_pMGameGLInterface->SetAddressMode(0, 1);
		g_pMGameGLInterface->SetAddressMode(1, 1);
		return;
	case 2:
		g_pMGameGLInterface->SetAddressMode(0, 0);
		g_pMGameGLInterface->SetAddressMode(1, 0);
		this->RenderLitParts();
		if (g_texIndexPerStage[0] != -1) {
			g_texIndexPerStage[0] = -1;
			g_pMGameGLInterface->setTextureByIndex(0, -1);
		}
		g_pMGameGLInterface->SetAddressMode(0, 1);
		g_pMGameGLInterface->SetAddressMode(1, 1);
		return;
	}
}

// Address: 0x001284F0
// Status: matching
// Draws the line of text of entry `index` (the last one in the mode 2) in a strip at the top of the screen,
// scrolling to the left, a second copy following it when the first one has begun to leave.
void CGraffitiTagSelect::DrawScrollingText(int index) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (this->state == 2) {
		index = 0x11;
	}
	if (g_screenHasText[index] != 0 && menu->mode != 4) {
		D3DRECT strip = {0x50, 0x26, 0x230, 0x44};
		g_pMGameGLInterface->setViewport(&strip);
		float textWidth = TextStringWidth(1.0f, g_screenDescriptions[g_Language.Get()][index]);
		int width = strip.x2 - strip.x1;
		menu->scroll += 1.0f;
		if (textWidth < menu->scroll) {
			menu->scroll = 0.0f;
		}
		drawTextEx(78.0f - menu->scroll, 42.0f, 1.0f, 0xFFFFFFFF, 1.0f, 1.0f, g_screenDescriptions[g_Language.Get()][index]);
		if (textWidth - menu->scroll < (float)width) {
			drawTextEx(78.0f - menu->scroll + textWidth, 42.0f, 1.0f, 0xFFFFFFFF, 1.0f, 1.0f, g_screenDescriptions[g_Language.Get()][index]);
		}
		g_pMGameGLInterface->setViewport(NULL);
	}
}

// Address: 0x00128680
// Status: matching
// Draws the 70 models of the menu that are shown, each lit from the front and tinted with the alpha (a
// fraction of 1.0), the tint of the first 60 by the state of the menu.
void CGraffitiTagSelect::DrawKeyboardModels(float alpha) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	D3DCOLOR colour = ((int)(alpha * 255.0f) << 24) | 0xFFFFFF;
	for (UINT i = 0; i < 70; i++) {
		if (menu->keyboardShown[i] != 0) {
			PushMatrix();
			g_pMGameGLInterface->SetDepthBias(-10.0f);
			LightSettings light;
			g_lightStack.CopyDefaultPart(&light);
			light.fogEnable = FALSE;
			light.lightDirection1.x = 0.0f;
			light.lightDirection1.y = 0.0f;
			light.lightDirection1.z = 1.0f;
			light.lightColour = 0xFFFFFF;
			light.ambient = 0xFFFFFF;
			g_lightStack.PushPart();
			g_lightStack.SetPart(&light);
			g_lightStack.ApplyPartLights(FALSE);
			menu->keyboard[i]->entryList->SetTextureTransformKind(0, 7);
			if (i >= 1 && i <= 0x3C && menu->keyboardPage != 0) {
				if (menu->keyboardPage == 1) {
					menu->keyboard[i]->entryList->SetTextureTransform(0, g_keyboardPage1Transform);
				} else {
					menu->keyboard[i]->entryList->SetTextureTransform(0, g_keyboardPage2Transform);
				}
			} else {
				menu->keyboard[i]->entryList->SetTextureTransform(0, g_keyboardPage0Transform);
			}
			SetTranslateTransformed(menu->partsX, menu->partsY, menu->partsZ);
			menu->keyboard[i]->drawMode = 0;
			menu->keyboard[i]->flags &= 0xFFFFFFFE;
			menu->keyboard[i]->flags |= 1;
			menu->keyboard[i]->SetPartColour(colour);
			menu->keyboard[i]->Draw(0, 0);
			menu->keyboard[i]->entryList->ResetTextureTransform(0);
			g_lightStack.PopPart();
			g_pMGameGLInterface->SetDepthBias(0.0f);
			PopMatrix();
		}
	}
}

// Address: 0x00128820
// Status: matching
// Draws the page of the menu that is current: shows the models that belong to it, puts the camera on its
// place, draws the editor behind it and the line of hints at the bottom (several of them in the states 0, 3, 6
// to 11).
void CGraffitiTagSelect::DrawCurrentPage() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	CGraffitiEditor * editor = (CGraffitiEditor *)g_lpActMan->GetAction((eACTID)0x1DE3);
	editor->ShowUsedParts();
	ITEM(menu, 0x325F) = 1;
	ITEM(menu, 0x3274) = 1;
	ITEM(menu, 0x3275) = 1;
	if (menu->driveSlot >= 8) {
		ITEM(menu, 0x3260) = 1;
		ITEM(menu, 0x31F5) = 1;
		ITEM(menu, 0x325D) = 1;
		ITEM(menu, 0x31F6) = 1;
		ITEM(menu, 0x3263) = 1;
		ITEM(menu, 0x3264) = 1;
	}
	if (menu->boardState == 6 || (menu->boardState > 6 && menu->boardState <= 9)) {
		ITEM(menu, 0x3267) = 1;
	} else {
		ITEM(menu, 0x3269) = 1;
	}
	menu->secondPointerX = -24.0f;
	menu->secondPointerY = 5.4f;
	menu->secondPointerZ = 100.0f;
	editor->DrawListModels(FALSE);
	if (menu->boardState != 7 && menu->boardState != 8 && menu->boardState != 9 && menu->boardState != 6 &&
		menu->padState == 0) {
		drawTextEx(90.0f, 173.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_backHintTexts[g_Language.Get()][0]);
	}
	LTCG::Nop0Arg(menu);
	menu->DrawCellNumber();
	switch (menu->boardState) {
	case 0:
	case 3:
		drawTextEx(48.0f, 378.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveHintTexts[g_Language.Get()][0]);
		break;
	case 9:
		if (menu->padState == 0) {
			menu->ShowSaveMessage(4);
			drawTextEx(48.0f, 378.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveHintTexts[g_Language.Get()][0]);
		}
		break;
	case 7:
		if (menu->padState == 0) {
			menu->ShowSaveMessage(1);
			drawTextEx(48.0f, 378.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveHintTexts[g_Language.Get()][1]);
		}
		break;
	case 8:
		if (menu->padState == 0) {
			menu->ShowSaveMessage(0);
			if (menu->slotGood[menu->cellIndex] != 0) {
				drawTextEx(48.0f, 378.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveHintTexts[g_Language.Get()][1]);
			} else {
				drawTextEx(48.0f, 378.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveHintTexts[g_Language.Get()][2]);
			}
		}
		break;
	case 10:
	case 11:
		if (menu->padState == 0) {
			g_pMGameGLInterface->SetAddressMode(0, FALSE);
			g_pMGameGLInterface->SetAddressMode(1, FALSE);
			menu->RenderPictureUnlit(this->pickedSize);
			menu->DrawRowQuadWithAlpha(this->pickedSize, menu->tagFade);
			if (g_texIndexPerStage[0] != -1) {
				g_texIndexPerStage[0] = -1;
				g_pMGameGLInterface->setTextureByIndex(0, -1);
			}
			g_pMGameGLInterface->SetAddressMode(0, TRUE);
			g_pMGameGLInterface->SetAddressMode(1, TRUE);
		}
		break;
	case 6:
		if (menu->padState == 0) {
			menu->ShowSaveMessage(2);
		}
	case 1:
		menu->HidePageModels();
		MARK(menu, 0x2EBC) = 1;
		MARK(menu, 0x2EC0) = 1;
		if (menu->pageBoxEntry == 0) {
			MARK(menu, 0x2EBF) = 1;
			MARK(menu, 0x2EBA) = 1;
		} else {
			MARK(menu, 0x2EBE) = 1;
			MARK(menu, 0x2EBB) = 1;
		}
		menu->DrawPageModels();
		if (menu->slotGood[menu->cellIndex] != 0) {
			drawTextEx(48.0f, 378.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveHintTexts[g_Language.Get()][1]);
			if (menu->padState == 0 && menu->boardState != 6) {
				g_pMGameGLInterface->SetAddressMode(0, FALSE);
				g_pMGameGLInterface->SetAddressMode(1, FALSE);
				menu->RenderPictureUnlit(this->pickedSize);
				menu->DrawRowQuadWithMenuAlpha(this->pickedSize);
				if (g_texIndexPerStage[0] != -1) {
					g_texIndexPerStage[0] = -1;
					g_pMGameGLInterface->setTextureByIndex(0, -1);
				}
				g_pMGameGLInterface->SetAddressMode(0, TRUE);
				g_pMGameGLInterface->SetAddressMode(1, TRUE);
			}
		} else {
			drawTextEx(48.0f, 378.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.8f, g_saveHintTexts[g_Language.Get()][2]);
		}
		break;
	}
}

// Address: 0x00128C00
// Status: matching
// The rectangle is declared at function scope: as a block-scope local VC7 hoists the read of the variant above
// its zero stores and keeps it for the height, where the original stores the zeros first (a zero register for
// the whole function) and reads the variant again.
// Draws the lit parts of the menu into the picture of the texture keyB: sets the blending and lighting, the
// viewport of the size of the variant, draws the parts and, in the state 0, the frame around them.
void CGraffitiTagSelect::RenderLitParts() {
	D3DRECT rect;
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (g_alphaBlendEnabled != 1) {
		g_alphaBlendEnabled = 1;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	if (g_lighting != 1) {
		g_lighting = 1;
		g_pMGameGLInterface->setLighting(TRUE);
	}
	if (g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(menu->keyB)) >= 0) {
		rect.x1 = 0;
		rect.y1 = 0;
		rect.x2 = (int)g_pictureSizes[menu->variant].width;
		rect.y2 = (int)g_pictureSizes[menu->variant].height;
		g_pMGameGLInterface->setViewport(&rect);
		g_pMGameGLInterface->setClearColour(0);
		g_pMGameGLInterface->clear(0xFFFFFFFF);
		if (g_pMGameGLInterface->return0() >= 0) {
			if (g_textureOps[0] != 2) {
				g_textureOps[0] = 2;
				g_pMGameGLInterface->setTextureOps(0, 2);
			}
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			menu->DrawMenuQuad();
			menu->DrawEditorPicture();
			menu->DrawLayer();
			if (menu->cursorMode != 0) {
				menu->DrawBrushCursor();
			}
			g_pMGameGLInterface->setRenderTargetFromArray(-1);
			g_pMGameGLInterface->setViewport(NULL);
			if (menu->screen == 0) {
				menu->DrawColourPicker();
			}
			g_pMGameGLInterface->ReturnZeroAlt();
		}
	}
}

// Address: 0x00128DA0
// Status: matching
// The rectangle at function scope as in RenderLitParts. The marks are byte loops, which VC7 turns into dword
// stores at fixed offsets; memset addresses the range through a register first.
// The same without lighting and without the frame; then shows the parts that the state of the menu asks
// for and, outside the state 8 or when it is not locked, lets the menu draw its pointer.
void CGraffitiTagSelect::RenderUnlitParts() {
	D3DRECT rect;
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (g_alphaBlendEnabled != 1) {
		g_alphaBlendEnabled = 1;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	if (g_lighting != 0) {
		g_lighting = 0;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_pMGameGLInterface->setRenderTargetFromArray(g_textureSlots.getTexIndex(menu->keyB)) >= 0) {
		rect.x1 = 0;
		rect.y1 = 0;
		rect.x2 = (int)g_pictureSizes[menu->variant].width;
		rect.y2 = (int)g_pictureSizes[menu->variant].height;
		g_pMGameGLInterface->setViewport(&rect);
		g_pMGameGLInterface->setClearColour(0);
		g_pMGameGLInterface->clear(0xFFFFFFFF);
		if (g_pMGameGLInterface->return0() >= 0) {
			if (g_textureOps[0] != 2) {
				g_textureOps[0] = 2;
				g_pMGameGLInterface->setTextureOps(0, 2);
			}
			g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
			menu->DrawMenuQuad();
			menu->DrawEditorPicture();
			menu->DrawLayer();
			g_pMGameGLInterface->setRenderTargetFromArray(-1);
			g_pMGameGLInterface->setViewport(NULL);
			g_pMGameGLInterface->ReturnZeroAlt();
		}
	}
	switch (menu->screen) {
	case 8:
		for (int i = 0; i < 15; i++) {
			MARK(menu, 0x2F09 + i) = 1;
		}
		break;
	case 9:
	case 10:
	case 11:
	case 12:
	case 14:
	case 15:
		for (int k = 0; k < 15; k++) {
			MARK(menu, 0x2EFA + k) = 1;
		}
		break;
	}
	if (menu->screen != 8 || (menu->padState == 0 && menu->keyboardPhase == 1)) {
		menu->DrawGlyphs();
	}
}

extern int g_mainEntryScreens[8];

extern DWORD g_partsEntryScreens[10];

extern SceneRange g_sceneRanges[15];

extern BYTE g_cameraFollowsBrush[3][5];

extern float g_partsRangeSizes[5];

extern BYTE g_screenHasText[20];

extern float g_stampTexTransform[7];

extern StampOffset g_stampOffsets[64];

extern UINT g_pulseAlpha;

extern float g_keyboardPage0Transform[6];

extern float g_keyboardPage1Transform[6];

extern float g_keyboardPage2Transform[6];

extern int g_wallByVariant[5];

// Address: 0x00227720
int g_mainEntryScreens[8] = {
	0, 2, 3, 1, 5, 4, 6, 7
};

// Address: 0x00227740
DWORD g_partsEntryScreens[10] = {
	8, 9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf,
	0x10, 0
};

// Address: 0x00227768
SceneRange g_sceneRanges[15] = {
	{ 0.0f, 0.0f, 256.0f },
	{ 0.0f, 0.0f, 256.0f },
	{ 0.0f, 0.0f, 256.0f },
	{ 0.0f, 0.0f, 256.0f },
	{ 0.0f, 0.0f, 256.0f },
	{ 0.0f, 0.0f, 128.0f },
	{ 0.0f, 0.0f, 128.0f },
	{ 0.0f, 0.0f, 128.0f },
	{ 0.0f, 0.0f, 128.0f },
	{ 0.0f, 0.0f, 128.0f },
	{ 0.0f, 0.0f, 64.0f },
	{ 0.0f, 0.0f, 64.0f },
	{ 0.0f, 0.0f, 64.0f },
	{ 0.0f, 0.0f, 64.0f },
	{ 0.0f, 0.0f, 64.0f }
};

// Address: 0x0022781C
BYTE g_cameraFollowsBrush[3][5] = { { 0, 0, 0, 0, 1 }, { 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1 } };

// Address: 0x0022782C
float g_partsRangeSizes[5] = { 256.0f, 256.0f, 256.0f, 256.0f, 384.0f };

// Address: 0x00227840
BYTE g_screenHasText[20] = { 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 0 };

// Address: 0x00227854
float g_stampTexTransform[7] = {
	1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f
};

// Address: 0x00227870
StampOffset g_stampOffsets[64] = {
	{ 0.0f, 0.0f },
	{ 0.125f, 0.0f },
	{ 0.25f, 0.0f },
	{ 0.375f, 0.0f },
	{ 0.5f, 0.0f },
	{ 0.625f, 0.0f },
	{ 0.75f, 0.0f },
	{ 0.875f, 0.0f },
	{ 0.0f, 0.125f },
	{ 0.125f, 0.125f },
	{ 0.25f, 0.125f },
	{ 0.375f, 0.125f },
	{ 0.5f, 0.125f },
	{ 0.625f, 0.125f },
	{ 0.75f, 0.125f },
	{ 0.875f, 0.125f },
	{ 0.0f, 0.25f },
	{ 0.125f, 0.25f },
	{ 0.25f, 0.25f },
	{ 0.375f, 0.25f },
	{ 0.5f, 0.25f },
	{ 0.625f, 0.25f },
	{ 0.75f, 0.25f },
	{ 0.875f, 0.25f },
	{ 0.0f, 0.375f },
	{ 0.125f, 0.375f },
	{ 0.25f, 0.375f },
	{ 0.375f, 0.375f },
	{ 0.5f, 0.375f },
	{ 0.625f, 0.375f },
	{ 0.75f, 0.375f },
	{ 0.875f, 0.375f },
	{ 0.0f, 0.5f },
	{ 0.125f, 0.5f },
	{ 0.25f, 0.5f },
	{ 0.375f, 0.5f },
	{ 0.5f, 0.5f },
	{ 0.625f, 0.5f },
	{ 0.75f, 0.5f },
	{ 0.875f, 0.5f },
	{ 0.0f, 0.625f },
	{ 0.125f, 0.625f },
	{ 0.25f, 0.625f },
	{ 0.375f, 0.625f },
	{ 0.5f, 0.625f },
	{ 0.625f, 0.625f },
	{ 0.75f, 0.625f },
	{ 0.875f, 0.625f },
	{ 0.0f, 0.75f },
	{ 0.125f, 0.75f },
	{ 0.25f, 0.75f },
	{ 0.375f, 0.75f },
	{ 0.5f, 0.75f },
	{ 0.625f, 0.75f },
	{ 0.75f, 0.75f },
	{ 0.875f, 0.75f },
	{ 0.0f, 0.875f },
	{ 0.125f, 0.875f },
	{ 0.25f, 0.875f },
	{ 0.375f, 0.875f },
	{ 0.5f, 0.875f },
	{ 0.625f, 0.875f },
	{ 0.75f, 0.875f },
	{ 0.875f, 0.875f }
};

// Address: 0x00227A70
UINT g_pulseAlpha = 0xff;

// Address: 0x00227A74
float g_keyboardPage0Transform[6] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };

// Address: 0x00227A8C
float g_keyboardPage1Transform[6] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.20703125f };

// Address: 0x00227AA4
float g_keyboardPage2Transform[6] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.4140625f };

// Address: 0x00227ABC
int g_wallByVariant[5] = {
	5, 4, 3, 2, 6
};
