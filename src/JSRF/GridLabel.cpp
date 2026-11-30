/* JSRF Decompilation: JSRF/GridLabel.cpp
Object 0x00119F70-0x0011A20D: the label object CGridLabel (vtable 0x001D7BA0; the exception
handler 0x00189FB8 serves its constructor), in original address order: the constructor, the
destructor (a store of the vtable and a jump to the base destructor), Exec0Default (slot 1), the
draw method DrawListDefault (slot 3, jump table 0x0011A1D0 and byte table 0x0011A1DC) and the scalar
deleting destructor (slot 0).

Edge evidence. The proposal puts the constructor in the previous object (0x001197F0, with the cursor
class CGridCursor) and starts a new one at the destructor, so it cuts this class in two; the
constructor follows the last member of the cursor (Exec0Default 0x00119EC0). The next class
(CStageScores) starts with its destructor 0x0011A210.
*/

#include "GridLabel.hpp"
#include "Files.hpp"

// The graphics interface's vtable is read again at every call.

// Address: 0x00119F70
// Status: matching
CGridLabel::CGridLabel(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int playerIndex, UINT cursorId) :
	CActBase(lpParent, ActID, ActFlag) {
	this->player = playerIndex;
	this->cursor = (eACTID)cursorId;
	this->timer_MAYBE = 0;
	this->cellLabel = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 10);
	this->playerTag = (Progress *)FileGet(eFILETYPE_GARAGE, 1, 2, 12);
	this->markerPositions = (D3DVECTOR *)FileGet(eFILETYPE_GARAGE, 1, 4, 2);
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
}

// Address: 0x0011A020
// Status: matching
// Not declared in the original: the implicit destructor (the vtable store and the base destructor).
CGridLabel::~CGridLabel() {
}

// Address: 0x0011A030
// Status: matching
// Leaves when the versus menu is not in state 2.
void CGridLabel::Exec0Default() {
	CVersusMenu * versus = (CVersusMenu *)g_lpActMan->GetAction(eACTID_VSMENU_MAYBE);
	if (versus->ShownPage() != 2 && this != NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
}

// Address: 0x0011A070
// Status: matching
// Draws the marker over the cell of the player's cursor and the tag of the player.
void CGridLabel::DrawListDefault(unsigned phase) {
	CCharacterGrid * menu = (CCharacterGrid *)this->getParentAction();
	CGridCursor * cursor = (CGridCursor *)g_lpActMan->GetAction(this->cursor);
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8:
		g_pMGameGLInterface->SetDepthBias(-26.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		if (cursor->IsActive() != 0 && menu->cells[cursor->GetCell()].unlocked != 0 && this->cellLabel != NULL) {
			SpriteSource source;
			PushMatrix();
			SetTranslateTransformedCoord(&this->markerPositions[this->player + 4].x);
			menu->GetCellVTexMatrix(cursor->GetCell(), source.values);
			this->cellLabel->entryList->SetTextureTransformKind(0, 7);
			this->cellLabel->entryList->SetTextureTransform(0, source.values);
			this->cellLabel->Draw(NULL, 0.0f);
			this->cellLabel->entryList->ResetTextureTransform(0);
			PopMatrix();
		}
		if (menu->IsSharingPad(this->player) != 0 && this->playerTag != NULL) {
			PushMatrix();
			SetTranslateTransformedCoord(&g_playerTagPositions[this->player].x);
			this->playerTag->Draw(NULL, 0.0f);
			PopMatrix();
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		break;
	case 7:
		this->m_fZ = 0.9f;
		break;
	}
}

// Address: 0x0011A1F0
// Status: matching
// CGridLabel::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00224FF8
D3DVECTOR g_playerTagPositions[4] = { { 13.10336f, -17.61742f, 0.95919f }, { 50.57252f, -17.61742f, 0.95919f }, { 13.10336f, -30.372612f, 0.95919f }, { 50.57252f, -30.372612f, 0.95919f } };
