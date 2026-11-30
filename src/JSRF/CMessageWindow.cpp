/* JSRF Decompilation: JSRF/CMessageWindow.cpp
The object 0x000FD870-0x000FDF2D: the action CMessageWindow (vtable 0x001D1BA8,
17 slots, 0x90 bytes), the part of a transmission window that the windows
(CFramedTransmission, CUnframedTransmission) share.

Evidence for the edges. The previous object (CEffectModel, EffectModel) ends
with its scalar deleting destructor 0x000FD850. 0x000FD870 is a constructor that
stores the vtable 0x001D1BA8 (exception handler 0x001895F3), then the destructor
0x000FD9B0 (handler 0x00189608, which stores the vtable again), slot 1
(Exec0Default 0x000FDA20, with the jump tables 0x000FDC98 and 0x000FDCB0 after
it), slot 3 (DrawListDefault 0x000FDCD0, jump tables 0x000FDDA4 and 0x000FDDB0),
slot 16 (0x000FDDC0), a setter (0x000FDDE0), a method that makes and removes the
sprite child (0x000FDDF0, listed as a method of CMessageWindowOwner because the
message box finds its owner with getParentAction) and the scalar deleting
destructor 0x000FDF10 (slot 0). The vtable 0x001D1BA8 ends with slot 16 at
0x001D1BE8; the next object is CMessageWindowManager (vtable 0x001D1BF0,
whose destructor 0x000FDF30 follows after 0x000FDF2D). Slots 4-15 are the inline
copies of the event passes (0x000AECC0, 0x000B3DE0) and the base bodies
(0x00011C90, 0x00011C80); slots 7 and 8 (the covered pause) are the base's.

The table at 0x0021FEC0 (six pairs of floats, the places of the message boxes)
is data of this object; the data after 0x0021FEEF belongs to the next object.
*/

#include "CMessageWindow.hpp"
#include "CSpriteChild.hpp" // CSpriteChild
#include "CFramedTransmission.hpp"
#include "Files.hpp"

// Where the message box of each kind is put (a pair of floats per kind)
// Address: 0x0021FEC0
static float g_messageBoxPlaces[6][2] = {
	{ 150.0f, 346.0f }, { 110.0f, 60.0f }, { 190.0f, 170.0f },
	{ 110.0f, 45.0f }, { 110.0f, 386.0f }, { 110.0f, 386.0f },
};

// Address: 0x000FD870
// Status: matching
// Keeps a copy of the text, makes the sprite of the kind (0: the window
// with an extra action, 1: the other sprite) and clears the state.
CMessageWindow::CMessageWindow(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CActBase ** kind, int iconCharacter, UINT charDelay, char * str, BOOL canSkip, int * choices)
	: CActBase(lpParent, ActID, ActFlag) {
	this->row = (int)kind;
	this->iconCharacter = iconCharacter;
	this->text = NULL;
	UINT length = printableStrLen(str);
	char * copy = (char *)operator new(length);
	this->text = copy;
	memcpy(copy, str, length);
	this->canSkip = canSkip;
	this->sprite = NULL;
	this->choices = choices;
	this->flags = 0;
	this->state = 0;
	this->counter = 0;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->charDelay = charDelay;
	switch (this->row) {
	case 0:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0);
		new CCharacterIcon(this, (eACTID)-1, (eACTFLAG)0x100, this->iconCharacter);
		break;
	case 1:
		this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 1);
		break;
	}
	this->spriteChild = 0;
}

// Address: 0x000FD9B0
// Status: matching
CMessageWindow::~CMessageWindow() {
	if (this->text != NULL) {
		delete this->text;
		this->text = NULL;
	}
}

// Address: 0x000FDA20
// Status: matching
// State 1 makes the message box of the kind row (the position and the style
// differ by kind), 2 waits for its flags, 3 asks for the next one, 4 waits for it
// to end, 5 tells the creator and deletes the window.
void CMessageWindow::Exec0Default() {
	switch (this->state) {
	case 0:
		this->state = 0;
	case 1:
		this->state = 2;
		this->flags |= 0x20000000;
		this->messageBox = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
		switch (this->row) {
		case 0:
			new CTextBox(this, this->messageBox, (eACTFLAG)4, ((UINT *)g_messageBoxPlaces[this->row])[0], ((UINT *)g_messageBoxPlaces[this->row])[1], 0xFFFFFF, this->text, this->charDelay, this->canSkip, this->choices, 0);
			break;
		case 1:
			new CTextBox(this, this->messageBox, (eACTFLAG)4, ((UINT *)g_messageBoxPlaces[this->row])[0], ((UINT *)g_messageBoxPlaces[this->row])[1], 0, this->text, this->charDelay, this->canSkip, this->choices, 0);
			break;
		case 2:
			new CTextBox(this, this->messageBox, (eACTFLAG)4, ((UINT *)g_messageBoxPlaces[this->row])[0], ((UINT *)g_messageBoxPlaces[this->row])[1], 0xFFFFFF, this->text, this->charDelay, this->canSkip, this->choices, 0xC0000000);
			break;
		case 3:
			new CTextBox(this, this->messageBox, (eACTFLAG)4, ((UINT *)g_messageBoxPlaces[this->row])[0], ((UINT *)g_messageBoxPlaces[this->row])[1], 0xFFFFFF, this->text, this->charDelay, this->canSkip, this->choices, 0);
			break;
		case 4:
			new CTextBox(this, this->messageBox, (eACTFLAG)4, ((UINT *)g_messageBoxPlaces[this->row])[0], ((UINT *)g_messageBoxPlaces[this->row])[1], 0xFFFFFF, this->text, this->charDelay, this->canSkip, this->choices, 0);
			break;
		case 5:
			new CTextBox(this, this->messageBox, (eACTFLAG)4, ((UINT *)g_messageBoxPlaces[this->row])[0], ((UINT *)g_messageBoxPlaces[this->row])[1], 0xFFFFFF, this->text, this->charDelay, this->canSkip, this->choices, 0x80000000);
			break;
		}
		break;
	case 2:
		if (this->flags & 0x80000000) {
			this->counter = 0;
			this->state = 4;
		} else if (this->flags & 0x10000000) {
			this->counter = 0;
			this->state = 3;
		}
		break;
	case 3:
		this->state = 2;
		this->flags |= 0x20000000;
		break;
	case 4:
		if (!(this->flags & 0x40000000)) {
			this->state = 5;
		}
		break;
	case 5:
		CMessageWindowManager * creator = (CMessageWindowManager *)this->getParentAction();
		creator->WindowEnded(this->row);
		SetDelete(this);
		SetDeleteChild(this->m_lpChild);
		break;
	}
}

// Address: 0x000FDCD0
// Status: matching
// Passes 0, 3, 5 and 8 draw the sprite at the position (a little lower for kind
// 0); passes 2 and 7 sort it in front.
void CMessageWindow::DrawListDefault(unsigned phase) {
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8: {
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		if (this->sprite != NULL) {
			BOOL blend = g_alphaBlendEnabled;
			if (g_alphaBlendEnabled != TRUE) {
				g_alphaBlendEnabled = TRUE;
				g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
			}
			PushMatrix();
			IdentityMatrix();
			SetTranslateTransformedCoord(&this->position.x);
			if (this->row == 0) {
				TranslateY(1.0f);
			}
			this->sprite->Draw(NULL, 0.0f);
			PopMatrix();
			if (g_alphaBlendEnabled != blend) {
				g_alphaBlendEnabled = blend;
				g_pMGameGLInterface->setAlphaBlendEnabled(blend);
			}
		}
		g_pMGameGLInterface->SetDepthBias(0.0f);
		break;
	}
	case 2:
	case 7:
		this->m_fZ = 0.5f;
		break;
	}
}

// Address: 0x000FDDC0
// Status: matching
// Asks the window to end (unless it already does).
void CMessageWindow::RequestEnd() {
	if (this->state != 5) {
		this->flags |= 0x8000000;
		this->counter = 0;
		this->state = 4;
	}
}

// Address: 0x000FDDE0
// Status: matching
void CMessageWindow::RequestNextLine() {
	this->flags |= 0x4000000;
}

// Address: 0x000FDDF0
// Status: matching
// Makes (enabled nonzero) or removes the sprite child (CSpriteChild) of the window.
// A method of CMessageWindowOwner: the message box reads its
// owner (the window) through getParentAction. The fields are those of CMessageWindow.
void CMessageWindowOwner::SetSpriteChild(int enabled) {
	CMessageWindow * window = (CMessageWindow *)this;
	if (enabled != 0) {
		D3DVECTOR place;
		place.x = 53.0f;
		place.y = g_messageBoxPlaces[window->row][1] * -0.1f - 5.0f;
		place.z = 0.0f;
		if (window->spriteChild == 0) {
			window->spriteChild = g_lpActMan->GetFreeActionID(eACTID_MSSNMGRCHILD0x1163CHILD_MIN, eACTID_MSSNMGRCHILD0x1163CHILD_MAX);
			new CSpriteChild(window, (eACTID)window->spriteChild, (eACTFLAG)0x100, 0, -1, 0x69, 0x11, &place, NULL, NULL, NULL, 0.0f, 0);
		}
	} else {
		if (window->spriteChild != eACTID_ACTSEQUENCE) {
			CActBase * child = g_lpActMan->GetAction((eACTID)window->spriteChild);
			if (child != NULL) {
				child->SetDelete(child);
				child->SetDeleteChild(child->m_lpChild);
			}
		}
		window->spriteChild = 0;
	}
}

// Address: 0x000FDF10
// Status: matching
// CMessageWindow::`scalar_deleting_destructor', generated with the vtable.
