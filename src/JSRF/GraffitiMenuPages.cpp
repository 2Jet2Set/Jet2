/* JSRF Decompilation: JSRF/GraffitiMenuPages.cpp
Object 0x00132D60-0x001346EF: members of the graffiti menu CGraffitiMenu (the action eACTID_GRAFFITIMENU)
for its pages and message boxes. They read the pad on the tag size page (0x132D60), reset and move the
cursor of the board (0x132F60, 0x132FB0), read a two-entry box (0x133280), hide and draw the models of a
page (0x133350, 0x133370), draw
the numbers (0x133450-0x133750) and the message boxes of the save and load pages in the six languages
(0x133850-0x134320), read the pad on another two-entry box (0x1343C0) and show the "reconnect the
controller" message (0x134490). Functions are in original address order; compiled alone, the object emits
them in that order.

Edge evidence.
- Start: see GraffitiMenuEditor.cpp. The strings of this object's data (the tag sizes "XL" to "SS", then the
  digits "9" to "0", last first) lie in the image behind the editor's 15000.0f and ahead of "NO."
  (DrawCellNumber), and the data follow the editor's in .data at 0x0022C608.
- End: the members here have no exception handlers; 0x001346F0 starts a constructor (first store of
  the vtable 0x001DE828, handler 0x0018A2A6), which belongs to the next object (VersusTagSelectStart). The
  reconnect texts that 0x00134490 reads are that object's data (VersusTagSelectStart.cpp).

The texts are in Windows-1252 and Shift-JIS bytes (the two-byte space 0x81 0x40 in the German text);
they are spelled with octal escapes.
*/

#include "GraffitiMenuTypes.hpp"
#include "Language.hpp"
#include "PadHost.hpp"

// Address: 0x00132D60
// Status: matching
// The page that picks the tag size (0 to 5): up and down move through the six entries (with the repeat of
// a held direction), A or Start (0xA) leaves with -1, the other buttons (5) accept with 1. The entry picked
// is shown in the list and the others are flagged.
int CGraffitiMenu::InputTagSizePage() {
	if (this->padState == 0) {
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x1000) {
			this->holdUp++;
		} else {
			this->holdUp = 0;
		}
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x2000) {
			this->holdDown++;
		} else {
			this->holdDown = 0;
		}
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
			this->holdLeft++;
		} else {
			this->holdLeft = 0;
		}
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
			this->holdRight++;
		} else {
			this->holdRight = 0;
		}
		if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || this->holdLeft > 25) {
			SOUND(this)->PlayMenuSound(3);
			if (this->holdLeft > 25) {
				this->holdLeft = 20;
			}
			this->tagType--;
		}
		if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || this->holdRight > 25) {
			SOUND(this)->PlayMenuSound(3);
			if (this->holdRight > 25) {
				this->holdRight = 20;
			}
			this->tagType++;
		}
		if (this->tagType > 5) {
			this->tagType = 0;
		}
		if (this->tagType < 0) {
			this->tagType = 5;
		}
	}
	this->listShown[0x14] = 1;
	this->listShown[0x13] = 1;
	this->listShown[0x11] = 1;
	this->listShown[0x0F] = 1;
	this->listShown[0x17] = 1;
	this->listShown[0x0B] = 1;
	if (this->padState == 0 && (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA)) {
		SOUND(this)->PlayMenuSound(2);
		return -1;
	}
	switch (this->tagType) {
	case 0:
		this->listShown[0x15] = 1;
		this->listShown[0x14] = 0;
		break;
	case 1:
		this->listShown[0x16] = 1;
		this->listShown[0x13] = 0;
		break;
	case 2:
		this->listShown[0x12] = 1;
		this->listShown[0x11] = 0;
		break;
	case 3:
		this->listShown[0x10] = 1;
		this->listShown[0x0F] = 0;
		break;
	case 4:
		this->listShown[0x18] = 1;
		this->listShown[0x17] = 0;
		break;
	case 5:
		this->listShown[0x0C] = 1;
		this->listShown[0x0B] = 0;
		break;
	}
	if (this->padState == 0 && (g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
		SOUND(this)->PlayMenuSound(0);
		return 1;
	}
	return 0;
}

// Address: 0x00132F60
// Status: matching
// Puts the cursor of the board back at its first cell (for a custom tag on screen 8 it starts at column -1).
void CGraffitiMenu::ResetBoardCursor() {
	if (this->tagType == 5) {
		this->column = (this->driveSlot == 8) - 1;
		this->row = 0;
		this->page = 0;
		return;
	}
	this->column = 0;
	this->row = 0;
	this->page = 0;
}

// Address: 0x00132FB0
// Status: matching
// The reset of the cell (the body of ResetBoardCursor, which has no callers) is written here with only the column
// in the if/else and the shared row and page stores after it: that gives the original immediate store of
// column 0. minColumn = 0 before the first store picks the original registers.
// The page that picks a cell of the board (7 columns by 4 rows; for a custom tag the column -1 is the
// button to leave by and 7 the extra column on screen 8): the direction buttons move the cursor with the
// repeat of a held direction, A or Start accepts (1) on a cell, B or Back leaves (-1), otherwise 0.
int CGraffitiMenu::InputBoardCell() {
	int minColumn;
	int maxColumn;
	int skipColumn;
	int skipFlag;
	minColumn = 0;
	this->slotScanned[this->driveSlot] = 1;
	maxColumn = 6;
	skipColumn = 100;
	skipFlag = 0;
	if (this->tagType == 5) {
		if (this->driveSlot == 8) {
			minColumn = -1;
			maxColumn = 7;
			skipColumn = -2;
			skipFlag = -1;
		} else {
			minColumn = -1;
			maxColumn = 6;
			skipColumn = -1;
		}
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x1000) {
		this->holdUp++;
	} else {
		this->holdUp = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x2000) {
		this->holdDown++;
	} else {
		this->holdDown = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
		this->holdLeft++;
	} else {
		this->holdLeft = 0;
	}
	if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
		this->holdRight++;
	} else {
		this->holdRight = 0;
	}
	if (this->slotScanned[this->driveSlot] != 1) {
		if (this->tagType == 5) {
			this->column = (this->driveSlot == 8) - 1;
		} else {
			this->column = 0;
		}
		this->row = 0;
		this->page = 0;
	} else {
		if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || this->holdLeft > 25) {
			SOUND(this)->PlayMenuSound(3);
			if (this->holdLeft > 25) {
				this->holdLeft = 20;
			}
			this->column--;
			if (this->column < minColumn) {
				this->column = minColumn;
			}
		}
		if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || this->holdRight > 25) {
			SOUND(this)->PlayMenuSound(3);
			if (this->holdRight > 25) {
				this->holdRight = 20;
			}
			this->column++;
			if (this->column > maxColumn) {
				this->column = maxColumn;
			}
		}
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x1000) || this->holdUp > 25) {
		SOUND(this)->PlayMenuSound(3);
		if (this->holdUp > 25) {
			this->holdUp = 20;
		}
		if (this->column >= 0 && this->column <= 7) {
			this->row--;
			if (this->row < 0) {
				this->row = 0;
			}
		}
	}
	if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x2000) || this->holdDown > 25) {
		SOUND(this)->PlayMenuSound(3);
		if (this->holdDown > 25) {
			this->holdDown = 20;
		}
		if (this->column >= 0) {
			this->row++;
			if (this->row > 3) {
				this->row = 3;
			}
		}
	}
	if (this->column != skipColumn && this->column < 0) {
		this->listShown[0x74] = 1;
	}
	if (this->column == 7) {
		this->listShown[0x74] = 1;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
		if (this->column >= 0 || (this->column == -1 && skipFlag == -1)) {
			SOUND(this)->PlayMenuSound(0);
			return 1;
		}
	}
	if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 0xA)) {
		return 0;
	}
	SOUND(this)->PlayMenuSound(2);
	return -1;
}

// Address: 0x00133280
// Status: matching
// The input of a two-entry box like InputYesNo (0 yes, 1 no; 1 for the first entry, -1 for the second or
// for cancel) with the models 0x17/0x18/0x19/0x1B/0x1C/0x1D of this box.
int CGraffitiMenu::InputYesNoBox() {
	int result = 0;
	if (this->padState == 0) {
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
			this->yesNoBoxEntry = 0;
			SOUND(this)->PlayMenuSound(3);
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
			this->yesNoBoxEntry = 1;
			SOUND(this)->PlayMenuSound(3);
		}
		if (this->yesNoBoxEntry < 0 || this->yesNoBoxEntry > 1) {
			this->yesNoBoxEntry = 1;
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
			if (this->yesNoBoxEntry == 0) {
				result = 1;
				SOUND(this)->PlayMenuSound(0);
			} else {
				result = -1;
				SOUND(this)->PlayMenuSound(2);
			}
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA) {
			result = -1;
			SOUND(this)->PlayMenuSound(2);
		}
	}
	this->modelShown[0x19] = 1;
	this->modelShown[0x1D] = 1;
	if (this->yesNoBoxEntry == 0) {
		this->modelShown[0x1C] = 1;
		this->modelShown[0x17] = 1;
	} else {
		this->modelShown[0x1B] = 1;
		this->modelShown[0x18] = 1;
	}
	return result;
}

// Address: 0x00133350
// Status: matching
// Clears the flags of the models 0x1E-0x24 (the extra models of a page), seven bytes. A loop over the models
// (which VC7 turns into the inline clear) takes the address first as the original does; memset does not.
void CGraffitiMenu::HidePageModels() {
	for (int i = 0x1E; i <= 0x24; i++) {
		this->modelShown[i] = 0;
	}
}

// Address: 0x00133370
// Status: matching
// Draws the models 0x1E-0x24 that are shown, at the depth 102 with the offset -10 of the graphics slot 0x84;
// the models 0x1F and 0x23 are drawn with the draw kind 2 and the others with the kind 0 and no colour.
void CGraffitiMenu::DrawPageModels() {
	for (int i = 0x1E; i <= 0x24; i++) {
		if (this->modelShown[i]) {
			PushMatrix();
			SetTranslateTransformed(2.0f, 3.0f, 102.0f);
			g_pMGameGLInterface->SetDepthBias(-10.0f);
			if (i == 0x1F || i == 0x23) {
				this->models[i]->drawMode = 2;
				this->models[i]->flags &= ~1;
				this->models[i]->flags |= 1;
				this->models[i]->Draw(0, 0);
			} else {
				this->models[i]->drawMode = 0;
				this->models[i]->SetPartColour(0xFFFFFFFF);
				this->models[i]->flags &= ~1;
				this->models[i]->Draw(0, 0);
			}
			g_pMGameGLInterface->SetDepthBias(0.0f);
			PopMatrix();
		}
	}
}

// Address: 0x00133450
// Status: matching
// The digits are the else-if chain of DrawCellDigits; with the nested if VC7 keeps the white colour in ebx for
// the whole function instead of in its stack slot.
// Draws "NO." and the number of the cell under the cursor (1 to 28 for each page, as three digits) at the
// bottom, then the kind of tag of that cell when it can be picked. The colours fade in with alpha: white for
// the number and green for the kind.
void CGraffitiMenu::DrawCellNumber() {
	D3DCOLOR white;
	D3DCOLOR green;
	if (this->alpha >= 1.0f) {
		white = 0xFFFFFFFF;
		green = 0xFF00FF00;
	} else {
		int a = (int)(this->alpha * 255.0f);
		white = (a << 24) | 0xFFFFFF;
		green = (a << 24) | 0xFF00;
	}
	if (this->column >= 0 && this->column <= 6) {
		int number = (this->row + this->page * 4) * 7 + 1 + this->column;
		int hundreds;
		int tens;
		int ones;
		if (number >= 100) {
			hundreds = number / 100;
			tens = (number - hundreds * 100) / 10;
			ones = number - (hundreds * 10 + tens) * 10;
		} else if (number >= 10) {
			hundreds = 0;
			tens = number / 10;
			ones = number - tens * 10;
		} else {
			hundreds = 0;
			tens = 0;
			ones = number & 0xF;
		}
		drawTextEx(304.0f, 412.0f, 1.0f, white, 0.8f, 0.6f, "NO.");
		drawTextEx(336.0f, 412.0f, 1.0f, white, 0.8f, 0.6f, g_digitStrings[hundreds]);
		drawTextEx(348.0f, 412.0f, 1.0f, white, 0.8f, 0.6f, g_digitStrings[tens]);
		drawTextEx(360.0f, 412.0f, 1.0f, white, 0.8f, 0.6f, g_digitStrings[ones]);
		if (this->slotGood[number - 1]) {
			drawTextEx(392.0f, 412.0f, 1.0f, green, 1.0f, 0.6f, g_tagSizeNames[this->slotKind[number - 1]]);
		}
	}
}

// Address: 0x00133640
// Status: matching
// Draws the number of the cell under the cursor of the tag size page (row, tag size and column) as
// three digits, white, with no "NO.". The digits are an else-if chain with hundreds = 0 in both lower arms
// (VC7 hoists it above the test of 10); a nested if with one hundreds = 0 swaps esi and edi.
void CGraffitiMenu::DrawCellDigits() {
	int number = (this->row + this->tagType * 4) * 7 + 1 + this->column;
	int ones;
	int hundreds;
	int tens;
	if (number >= 100) {
		hundreds = number / 100;
		tens = (number - hundreds * 100) / 10;
		ones = number - (hundreds * 10 + tens) * 10;
	} else if (number >= 10) {
		hundreds = 0;
		tens = number / 10;
		ones = number - tens * 10;
	} else {
		hundreds = 0;
		tens = 0;
		ones = number & 0xF;
	}
	drawTextEx(344.0f, 409.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.5f, g_digitStrings[hundreds]);
	drawTextEx(356.0f, 409.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.5f, g_digitStrings[tens]);
	drawTextEx(368.0f, 409.0f, 1.0f, 0xFFFFFFFF, 0.8f, 0.5f, g_digitStrings[ones]);
}

// Address: 0x00133750
// Status: matching
// Draws a number up to 999 as three digits (black, big) at (x, y), the digits 10 and 20 to the right.
void CGraffitiMenu::DrawNumber(UINT number, float x, float y) {
	UINT hundreds;
	UINT tens;
	if (number > 999) {
		number = 999;
	}
	if (number >= 100) {
		hundreds = number / 100;
	} else {
		hundreds = 0;
	}
	UINT rest = number - hundreds * 100;
	if (rest >= 10) {
		tens = rest / 10;
	} else {
		tens = 0;
	}
	drawTextEx(x, y, 1.0f, 0xFF000000, 0.6f, 0.8f, g_bigDigitStrings[hundreds]);
	drawTextEx(x + 10.0f, y, 1.0f, 0xFF000000, 0.6f, 0.8f, g_bigDigitStrings[tens]);
	drawTextEx(x + 20.0f, y, 1.0f, 0xFF000000, 0.6f, 0.8f, g_bigDigitStrings[number - (hundreds * 10 + tens) * 10]);
}

// Address: 0x00133850
// Status: matching
// The text of the message box of the save and load pages in Japanese, by message (0 write failed,
// 1 cannot load GRAFFITI with the number, 2 saving, 3 loading, 4 not enough free blocks). The identical
// ends of cases 2 and 3 (and of 0 and 1) are merged by the compiler into one tail, so each case is written out.
void CGraffitiMenu::MessageJapanese(UINT message) {
	switch (message) {
	case 4:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\212Y\223\226\202\267\202\351\203T\203C\203Y\202\314\203O\203\211\203t\203B\203e\203B\201E\203f\201[\203^\202\314\225\333\221\266");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\202\311\225K\227v\202\310\213\363\202\253\203u\203\215\203b\203N\202\252\202\240\202\350\202\334\202\271\202\361\201B");
		drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\202`\203{\203^\203\223\202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B");
		return;
	case 2:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\203O\203\211\203t\203B\203e\203B\201E\203f\201[\203^\202\360\225\333\221\266\222\206\202\305\202\267\201B");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Xbox\202\314\223d\214\271\202\360\220\330\202\347\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B");
		return;
	case 0:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\203f\201[\203^\202\314\217\221\202\253\202\261\202\335\202\311\216\270\224s\202\265\202\334\202\265\202\275\201B");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\202`\203{\203^\203\223\202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B");
		return;
	case 1:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "GRAFFITI     \202\360\223\307\202\335\202\261\202\337\202\334\202\271\202\361\201B");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\202`\203{\203^\203\223\202\360\211\237\202\265\202\304\221\261\202\257\202\304\202\255\202\276\202\263\202\242\201B");
		this->DrawNumber(this->saveNumber, 139.0f, 140.0f);
		return;
	case 3:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\212G\202\314\203f\201[\203^\202\360\223\307\202\335\202\261\202\335\222\206\202\305\202\267\201B");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Xbox\226{\221\314\202\314\223d\214\271\202\360\220\330\202\347\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B");
		return;
	}
}

// Address: 0x00133A50
// Status: matching
// The same in English.
void CGraffitiMenu::MessageEnglish(UINT message) {
	switch (message) {
	case 4:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "You do not have enough free blocks to save");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "that size graffiti,");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Press the A button to continue.");
		return;
	case 0:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Saving graffiti data.");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please don\'t turn off your Xbox console.");
		return;
	case 1:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Unable to load GRAFFITI     .");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Press the A button to continue.");
		this->DrawNumber(this->saveNumber, 275.0f, 140.0f);
		return;
	case 2:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Saving graffiti data.");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please don\'t turn off your Xbox console.");
		return;
	case 3:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Loading graffiti data.");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please don\'t remove memory units");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "or disconnect any controllers.");
		return;
	}
}

// Address: 0x00133C80
// Status: matching
// The same in French.
void CGraffitiMenu::MessageFrench(UINT message) {
	switch (message) {
	case 4:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Tu n\'as pas assez de blocs de m\351moire ");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "libres pour sauvegarder un graffiti ");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "de cette taille. ");
		drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Appuie sur le bouton A pour continuer.");
		return;
	case 1:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Chargement de Graffiti\201@\201@ impossible. ");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Appuyer sur A pour continuer.");
		this->DrawNumber(this->saveNumber, 269.0f, 140.0f);
		return;
	case 0:
	case 2:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Sauvegarde deun graffiti de cette taille");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "en cours. ");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Ne pas \351teindre la console Xbox.");
		return;
	case 3:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		return;
	}
}

// Address: 0x00133EA0
// Status: matching
// The message box in German for the case message of the messages 0-4: 1 the graffiti could not be
// loaded (shown with the number of the slot), 4 not enough blocks to save, the others are empty.
void CGraffitiMenu::MessageGerman(UINT message) {
	switch (message) {
	case 4:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Du hast nicht gen\374gend Bl\366cke frei, ");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "um ein Graffiti dieser Gr\366\337e zu speichern.");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Dr\374cke die A-Taste, um weiterzuspielen.");
		break;
	case 1:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Graffiti\201@\201@\201@kann nicht geladen werden.");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Weiter mit A-Taste.");
		this->DrawNumber(this->saveNumber, 143.0f, 140.0f);
		return;
	case 0:
	case 2:
	case 3:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		break;
	}
}

// Address: 0x00134020
// Status: matching
// The same message box in Spanish.
void CGraffitiMenu::MessageSpanish(UINT message) {
	switch (message) {
	case 4:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "No tienes suficientes bloques de memoria ");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "para guardar un graffiti de ese tama\361o. ");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Presiona el bot\363n A para continuar.");
		break;
	case 1:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Imposible cargar Graffiti    .");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Presione A para continuar.");
		this->DrawNumber(this->saveNumber, 282.0f, 140.0f);
		return;
	case 0:
	case 2:
	case 3:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		break;
	}
}

// Address: 0x001341A0
// Status: matching
// The same message box in Italian.
void CGraffitiMenu::MessageItalian(UINT message) {
	switch (message) {
	case 4:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Non hai sufficienti blocchi liberi per ");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "salvare un graffito cos\354 grande. ");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Premi il pulsante A per continuare.");
		break;
	case 1:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Impossibile caricare Graffiti    .");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Premere A per continuare.");
		this->DrawNumber(this->saveNumber, 313.0f, 140.0f);
		return;
	case 0:
	case 2:
	case 3:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "");
		break;
	}
}

// Address: 0x00134320
// Status: matching
// Shows the message box message in the language of the game (the six texts, one per language).
void CGraffitiMenu::ShowSaveMessage(int message) {
	switch (g_Language.Get()) {
	case eLANGUAGE_JA:
		this->MessageJapanese(message);
		return;
	case eLANGUAGE_EN:
		this->MessageEnglish(message);
		return;
	case eLANGUAGE_FR:
		this->MessageFrench(message);
		return;
	case eLANGUAGE_DE:
		this->MessageGerman(message);
		return;
	case eLANGUAGE_ES:
		this->MessageSpanish(message);
		return;
	case 5:
		this->MessageItalian(message);
	}
}

// Address: 0x001343C0
// Status: matching
// The input of a two-entry box (0 yes, 1 no) as InputYesNo reads it (left and right pick the
// entry, A or start confirm it: 1 for the first entry, -1 for the second; B or back cancel: -1;
// 0 while nothing is chosen; a lost controller blocks the input), with the models of this box.
// The argument is not used.
int CGraffitiMenu::InputYesNoBox2(int unused) {
	int result = 0;
	if (this->padState == 0) {
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
			this->boxEntry = 0;
			SOUND(this)->PlayMenuSound(3);
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
			this->boxEntry = 1;
			SOUND(this)->PlayMenuSound(3);
		}
		if (this->boxEntry < 0 || this->boxEntry > 1) {
			this->boxEntry = 1;
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
			if (this->boxEntry == 0) {
				result = 1;
				SOUND(this)->PlayMenuSound(0);
			} else {
				result = -1;
				SOUND(this)->PlayMenuSound(2);
			}
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA) {
			result = -1;
			SOUND(this)->PlayMenuSound(2);
		}
	}
	this->modelShown[0x20] = 1;
	this->modelShown[0x24] = 1;
	if (this->boxEntry == 0) {
		this->modelShown[0x23] = 1;
		this->modelShown[0x1E] = 1;
	} else {
		this->modelShown[0x22] = 1;
		this->modelShown[0x1F] = 1;
	}
	return result;
}

// Address: 0x00134490
// Status: matching
// Draws the request to reconnect a lost controller: the model of the message box (hidden other
// than by the frame it is set to), then the text. The text of the controller (the active one) is
// in reconnectController by language; the languages other than Japanese and French put the
// English line "Please reconnect the controller" above it. As the original has it, the German,
// Spanish and Italian lines are both drawn at y = 162.
void CGraffitiMenu::showReconnectControllerMessage() {
	PushIdentityMatrix();
	g_pMGameGLInterface->SetDepthBias(-10.0f);
	if (this->state == 4 || this->state == 8) {
		TranslateZ(949.0f);
	} else {
		TranslateZ(100.0f);
	}
	this->listProgress[121]->SetPartColour(-1);
	this->listProgress[121]->alphaOverride = 1.0f;
	this->listProgress[121]->drawMode = 0;
	this->listProgress[121]->flags &= ~1;
	this->listProgress[121]->Draw(0, 0);
	g_pMGameGLInterface->SetDepthBias(0.0f);
	PopMatrix();
	UINT controller = g_activeController_MAYBE;
	switch (g_Language.Get()) {
	case eLANGUAGE_JA:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, reconnectController[g_Language.Get()][controller]);
		break;
	case eLANGUAGE_EN:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please reconnect the controller");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, reconnectController[g_Language.Get()][controller]);
		break;
	case eLANGUAGE_FR:
		drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, reconnectController[g_Language.Get()][controller]);
		break;
	case eLANGUAGE_DE:
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please reconnect the controller");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, reconnectController[g_Language.Get()][controller]);
		break;
	case eLANGUAGE_ES:
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please reconnect the controller");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, reconnectController[g_Language.Get()][controller]);
		break;
	case 5:
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please reconnect the controller");
		drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, reconnectController[g_Language.Get()][controller]);
		break;
	}
}

// Address: 0x0022C608
char * g_digitStrings[10] = {
	"0",
	"1",
	"2",
	"3",
	"4",
	"5",
	"6",
	"7",
	"8",
	"9"
};

// Address: 0x0022C630
char * g_tagSizeNames[5] = {
	"SS",
	"\202r",
	"\202l",
	"\202k",
	"XL"
};

// Address: 0x0022C644
char * g_bigDigitStrings[10] = {
	"0",
	"1",
	"2",
	"3",
	"4",
	"5",
	"6",
	"7",
	"8",
	"9"
};
