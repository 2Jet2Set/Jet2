
#include "CEffectList.hpp"
#include "../Core/DrawDistance.hpp"
#include "../Core/TickRate.hpp"
#include "../Files/SaveData.hpp" // g_scratchPad

// Address: 0x000C3860
// Makes an element for each record of the table, up to a kind of 0xFF or above 0x30. Records with variant 0x28 or
// more are skipped.
CEffectList::CEffectList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, BYTE * table)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x100);
	EffectElement * last;
	g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	this->first = NULL;
	EffectPathRecord * record = (EffectPathRecord *)table;   // built by MissionBin (WideMission.cpp)
	if (record->kind == 0xFF) {
		return;
	}
	BYTE next;
	do {
		if (record->kind >= 0x31) {
			break;
		}
		if (record->variant < 0x28) {
			EffectElement * element;
			if (record->kind == 0x21 || record->kind == 0x22) {
				element = new CScatterEffectFx_MAYBE((BYTE *)record);
			} else {
				element = new CScatterEffectPlain_MAYBE((BYTE *)record);
			}
			if (this->first != NULL) {
				last->next = element;
			} else {
				this->first = element;
			}
			last = element;
		}
		next = record[1].kind;
		record++;
	} while (next != 0xFF);
}

// Address: 0x000C3970
CEffectList::~CEffectList() {
	EffectElement * element = this->first;
	while (element != NULL) {
		EffectElement * victim = element;
		element = element->next;
		delete victim;
	}
}

inline void CEffectList::Exec0FreezeCam() {
	this->Exec0Default();
}

// Address: 0x000C39E0
// Updates the elements nearer than 400
void CEffectList::Exec0Default() {
	TICK_EVERY(this);
	for (EffectElement * element = this->first; element != NULL; element = element->next) {
		if (element->cameraDistance < 400.0f * DrawScale()) {
			element->Update();
		}
	}
}

void SnowPerson(const void * who, const D3DVECTOR & at);   // Stage/Snow.cpp

// Address: 0x000C3A20
// Runs TryStart for elements within 400 that are in view (bit 0 set, bit 1 clear)
void CEffectList::Exec1Default() {
	for (EffectElement * element = this->first; element != NULL; element = element->next) {
		if ((element->flags & 2) == 0) SnowPerson(element, element->position);
		if (element->cameraDistance <= 400.0f * DrawScale() && (element->flags & 2) == 0 && (element->flags & 1) != 0) {
			element->TryStart();
		}
	}
}

// Address: 0x000C3A60
// Draws every element, then the shadows of those with visibility 2, then their second pass within 50. Phase 7 only
// sets the sort depth.
void CEffectList::DrawListDefault(unsigned phase) {
	ScratchPad * pad = &g_scratchPad;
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
		if ((element->flags & 2) == 0 && element->visibility == 2 && element->cameraDistance <= 50.0f * DrawScale()) {
			PushMatrix();
			element->DrawSecondPass_MAYBE();
			PopMatrix();
		}
	}
}

inline void CEffectList::Exec1FreezeCam() {
	this->Exec1Default();
}

inline void CEffectList::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CEffectList::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
