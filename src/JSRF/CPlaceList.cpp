/* JSRF Decompilation: JSRF/CPlaceList.cpp
Object 0x000DA940-0x000DAC8F: the action CPlaceList (vtable 0x001CE6A0, 0x48
bytes), which keeps a list of places made from a record, and the element class
CPlace (vtable 0x001CE6E0) of the list. Evidence for the edges: 0x000DA8D0,
the last slot of the previous object (CSoundTrail), ends at 0x000DA93C;
0x000DA940 stores the vtable 0x001CE6A0 and calls the base destructor (exception
handler 0x00188CA8) and is the destructor of this class, which comes first
(the constructor 0x000DAB10 shares its handler and follows the slots), then the
slot 0x000DA9B0 of the vtable, the five functions of the element class (0x000DAA40
is slot 5, 0x000DAA70 to 0x000DAB00 are slots 0 to 3; the table of pointers
to them at 0x002174BC made the compiler emit the vcall thunks 0x000C2F50 to
0x000C2F80, which the linker folded into those of the effect classes), the
constructor 0x000DAB10, the scalar deleting destructor 0x000DABE0, the inline
scalar deleting destructor of the elements 0x000DAC00 and the factory
0x000DAC20 (handler 0x00188CCB, allocates 0x48 bytes). The next function,
0x000DAC90, is the constructor of another class (vtable 0x001CE6F8,
CTrailEffect).

Order. The action is written constructor, destructor, Exec0Default, then the
element class with its constructor and destructor inline behind its methods,
then the factory. The action's constructor expands the element's and so waits
for it; both scalar deleting destructors wait for their destructors and the
factory for the constructor, so those four come out last in source order.
*/

#include "CPlaceList.hpp"

// The state functions of an element by state number (pointers to virtual
// members: the compiler makes the vcall thunks)
typedef void (CPlace::*PlaceState)();
// Address: 0x002174BC
PlaceState g_placeStates[4] = {
	&CPlace::State0, &CPlace::State1, &CPlace::State2, &CPlace::State3
};

// Address: 0x000DAB10
// Status: matching
CPlaceList::CPlaceList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, MissionRecord * record)
	: CActBase(lpParent, ActID, Flags) {
	this->first = NULL;
	D3DVECTOR * place = (D3DVECTOR *)record->data;
	CPlace * last;
	for (UINT i = 0; i < (UINT)record->count; i++) {
		CPlace * element = new CPlace(place);
		if (this->first != NULL) {
			last->next = element;
		} else {
			this->first = element;
		}
		place++;
		last = element;
	}
}

// Address: 0x000DA940
// Status: matching
CPlaceList::~CPlaceList() {
	CPlace * element = this->first;
	while (element != NULL) {
		CPlace * dying = element;
		element = element->next;
		delete dying;
	}
}

// Address: 0x000DA9B0
// Status: matching
// Runs the places; one that went off sets off those within 30 units; when all
// are done the action ends.
void CPlaceList::Exec0Default() {
	CPlace * element = this->first;
	int active = 0;
	if (element != NULL) {
		do {
			element->UpdateState();
			if (element->state == 2) {
				for (CPlace * other = this->first; other != NULL; other = other->next) {
					if (vDist(element->position, other->position) < 30.0f) {
						other->triggered = 1;
					}
				}
			}
			if (element->active == 1) {
				active++;
			}
			element = element->next;
		} while (element != NULL);
		if (active != 0) {
			return;
		}
	}
	this->SetDelete(this);
	this->SetDeleteChild(this->m_lpChild);
}

// Address: 0x000DAA40
// Status: matching
// Measures the distance to the player and runs the state function.
void CPlace::UpdateState() {
	this->distance = vDist(this->position, &g_missionPlayer->playerPosition);
	(this->*g_placeStates[this->state])();
}

// Address: 0x000DAA70
// Status: matching
// State 0: waits for the player to come near, or for another place.
void CPlace::State0() {
	if (this->triggered == 1) {
		this->counter = 0xF;
		this->state = 1;
		return;
	}
	if (this->distance < 100.0f) {
		this->counter = 0;
		this->state = 1;
	}
}

// Address: 0x000DAAB0
// Status: matching
// State 1: counts 60 frames.
void CPlace::State1() {
	UINT counter = this->counter;
	if (counter > 0x3C) {
		this->state = 2;
		return;
	}
	if (counter == 0) {
		this->counter = 1;
		return;
	}
	this->counter = counter + 1;
}

// Address: 0x000DAAE0
// Status: matching
// State 2: goes off.
void CPlace::State2() {
	MakeMissionObject(NULL, this->position, 1);
	this->state = 3;
}

// Address: 0x000DAB00
// Status: matching
// State 3: done.
void CPlace::State3() {
	this->active = 0;
}

inline CPlace::CPlace(D3DVECTOR * place) {
	this->position = place;
	this->distance = 1000.0f;
	this->counter = 0;
	this->state = 0;
	this->next = NULL;
	this->active = 1;
	this->triggered = 0;
}

inline CPlace::~CPlace() {
}

// Address: 0x000DABE0
// Status: matching
// CPlaceList::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000DAC00
// Status: matching
// CPlace::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x000DAC20
// Status: matching
void __cdecl MakePlaceList(CActBase * parent, MissionRecord * record) {
	new CPlaceList(parent, (eACTID)g_lpActMan->GetFreeActionID((eACTID)0x12B2, (eACTID)0x13B2), (eACTFLAG)0, record);
}
