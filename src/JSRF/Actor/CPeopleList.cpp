
#include "CPeopleList.hpp"
#include "../Core/DrawDistance.hpp"
#include "../Core/TickRate.hpp"
#include "../Files/SaveData.hpp" // g_scratchPad
#include "../Stage/Flood.hpp"

// Address: 0x000C3860
// The list ends at kind 0xFF or one above the models.
CPeopleList::CPeopleList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, PeoplePathRecord * table)
	: CActBase(lpParent, ActID, Flags) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | eACTFLAG_SORTED2);
	PeopleElement * last;
	g_lpActMan->GetAction(eACTID_PLAYER_MIN);   // the result is not used
	this->first = NULL;
	PeoplePathRecord * record = table;   // built by MissionBin (WideMission.cpp)
	if (record->kind == 0xFF) {
		return;
	}
	BYTE next;
	do {
		if (record->kind >= ePEOPLE_COUNT) {
			break;
		}
		if (record->variant < 40) {
			PeopleElement * element;
			if (record->kind == ePEOPLE_PIGEON || record->kind == ePEOPLE_CROW) {
				element = new CPeopleBird(record);
			} else {
				element = new CPeopleWalker(record);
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
CPeopleList::~CPeopleList() {
	PeopleElement * element = this->first;
	while (element != NULL) {
		PeopleElement * victim = element;
		element = element->next;
		delete victim;
	}
}

inline void CPeopleList::Exec0FreezeCam() {
	this->Exec0Default();
}

// Address: 0x000C39E0
// Updates the elements nearer than 400
void CPeopleList::Exec0Default() {
	TICK_EVERY(this);
	for (PeopleElement * element = this->first; element != NULL; element = element->next) {
		if (element->cameraDistance < 400.0f * DrawScale()) {
			element->Update();
		}
	}
}

void SnowPerson(const void * who, const D3DVECTOR & at);   // Stage/Snow.cpp

// Address: 0x000C3A20
// Runs TryFlee for elements within 400 that are in view (bit 0 set, bit 1 clear)
void CPeopleList::Exec1Default() {
	for (PeopleElement * element = this->first; element != NULL; element = element->next) {
		if ((element->flags & 2) == 0) SnowPerson(element, element->position);
		if (element->cameraDistance <= 400.0f * DrawScale() && (element->flags & CPeople::FLAG_HIDDEN) == 0 && (element->flags & CPeople::FLAG_SEEN) != 0) {
			element->TryFlee();
		}
	}
}

// Address: 0x000C3A60
// Draws every element, then the shadows of those with visibility 2, then their second pass within 50. Phase 7 only
// sets the sort depth.
void CPeopleList::DrawListDefault(unsigned phase) {
	BYTE * pad = g_scratchPad;
	if (phase == eDRAWPHASE_DEPTH2) {
		this->m_fZ = Flooded() ? FLOOD_DISTANCE + 1 : 20.0f;   // before the water they stand in
		return;
	}
	PeopleElement * element;
	for (element = this->first; element != NULL; element = element->next) {
		PushMatrix();
		element->Draw();
		PopMatrix();
	}
	element = this->first;
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_DESTCOLOR, D3DBLEND_ZERO);
	for (; element != NULL; element = element->next) {
		if ((element->flags & CPeople::FLAG_HIDDEN) == 0 && element->visibility == CPeople::VISIBILITY_SHOWN) {
			PushMatrix();
			element->DrawShadow();
			PopMatrix();
		}
	}
	g_pMGameGLInterface->SetBlendFunc(D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA);
	for (element = this->first; element != NULL; element = element->next) {
		if ((element->flags & CPeople::FLAG_HIDDEN) == 0 && element->visibility == CPeople::VISIBILITY_SHOWN && element->cameraDistance <= 50.0f * DrawScale()) {
			PushMatrix();
			element->DrawOutline();
			PopMatrix();
		}
	}
}

inline void CPeopleList::Exec1FreezeCam() {
	this->Exec1Default();
}

inline void CPeopleList::DrawListFreezeCam(unsigned phase) {
	this->DrawListDefault(phase);
}

inline void CPeopleList::DrawListUncoveredPause(unsigned phase) {
	this->DrawListDefault(phase);
}
