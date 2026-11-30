/* JSRF Decompilation: JSRF/CEffectList.cpp
Object 0x000C3860-0x000C3B5F: the action CEffectList (vtable 0x001CDD60).
Evidence for the edges: the constructor (0x000C3860) and the destructor
(0x000C3970) store vtable 0x001CDD60 and share no exception handler block with
their neighbours; slot 0 is the scalar deleting destructor 0x000C3B40 (the last
function), slots 1 to 3 are 0x000C39E0, 0x000C3A20 and 0x000C3A60, and slots
10, 11, 12 and 15 are the folded bodies at 0x000AECC0, 0x000AEE80 and
0x000B3DE0. The previous function, 0x000C3800, is a slot of the vtable at
0x1CDCF8 (another object); the next function, 0x000C3B60, is the constructor of
CPlayerSnapshot (PlayerSnapshot), the only function that stores 0x1CDDA0 with its
scalar deleting destructor. The constructor and the destructor lie before the
range 0x000C39E0 that this file was assigned; they are written here because
the scalar deleting destructor belongs to the file that has them.
*/

#include "CEffectList.hpp"

// Address: 0x000C3860
// Status: matching
// Makes an element for each 20-byte record of the table (until a record that
// starts with 0xFF, or a kind above 0x30) and links them in order. Records
// with a second byte of 0x28 or more are skipped. Kinds 0x21 and 0x22 are the
// bigger class. The result of the first GetAction is not used. The pointer to
// the previous element is read before it is set for the first record
// (the original has this defect).
CEffectList::CEffectList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, BYTE * table)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x100);
	EffectElement * last;
	g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	this->first = NULL;
	if (table[0] == 0xFF) {
		return;
	}
	BYTE next;
	do {
		if (table[0] >= 0x31) {
			break;
		}
		if (table[1] < 0x28) {
			EffectElement * element;
			if (table[0] == 0x21 || table[0] == 0x22) {
				element = new CScatterEffectFx_MAYBE(table);
			} else {
				element = new CScatterEffectPlain_MAYBE(table);
			}
			if (this->first != NULL) {
				last->next = element;
			} else {
				this->first = element;
			}
			last = element;
		}
		next = table[0x14];
		table += 0x14;
	} while (next != 0xFF);
}

// Address: 0x000C3970
// Status: matching
// Frees the elements.
CEffectList::~CEffectList() {
	EffectElement * element = this->first;
	while (element != NULL) {
		EffectElement * victim = element;
		element = element->next;
		delete victim;
	}
}

// Slot 10: folded into the identical body at 0x000AECC0.
inline void CEffectList::Exec0FreezeCam() {
	this->Exec0Default();
}

// Address: 0x000C39E0
// Status: matching
// Runs the elements that are nearer than 400.
void CEffectList::Exec0Default() {
	for (EffectElement * element = this->first; element != NULL; element = element->next) {
		if (element->cameraDistance < 400.0f) {
			element->Update();
		}
	}
}

// Address: 0x000C3A20
// Status: matching
// Runs the second phase of the elements that are not further than 400 and
// are active (bit 0 set, bit 1 clear).
void CEffectList::Exec1Default() {
	for (EffectElement * element = this->first; element != NULL; element = element->next) {
		if (element->cameraDistance <= 400.0f && (element->flags & 2) == 0 && (element->flags & 1) != 0) {
			element->TryStart();
		}
	}
}

// Address: 0x000C3A60
// Status: matching
// Quality: stand-in (#pragma optimize("y",off): the frame is that of a function that uses an aligned symbol, and
// none is left in the code)
// The draw phase 7 only sets the depth. Otherwise every element is drawn,
// then the elements of kind 2 with one blend setting, then those of kind 2
// that are not further than 50 with another.
#pragma optimize("y", off)
void CEffectList::DrawListDefault(unsigned phase) {
	if (phase == 7) {
		this->m_fZ = 20.0f;
		return;
	}
	EffectElement * element;
	for (element = this->first; element != NULL; element = element->next) {
		PushMatrix();
		element->Draw();
		PopMatrix();
	}
	element = this->first;
	g_pMGameGLInterface->SetBlendFunc(0x306, 0);
	for (; element != NULL; element = element->next) {
		if ((element->flags & 2) == 0 && element->visibility == 2) {
			PushMatrix();
			element->DrawShadow_MAYBE();
			PopMatrix();
		}
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	for (element = this->first; element != NULL; element = element->next) {
		if ((element->flags & 2) == 0 && element->visibility == 2 && element->cameraDistance <= 50.0f) {
			PushMatrix();
			element->DrawSecondPass_MAYBE();
			PopMatrix();
		}
	}
}
#pragma optimize("", on)

// Slots 11, 12 and 15: bodies that the linker folded into other objects.
inline void CEffectList::Exec1FreezeCam() {
	this->Exec1Default();
}

inline void CEffectList::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CEffectList::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}

// Address: 0x000C3B40
// Status: matching
// CEffectList::`scalar_deleting_destructor', generated with the vtable.
