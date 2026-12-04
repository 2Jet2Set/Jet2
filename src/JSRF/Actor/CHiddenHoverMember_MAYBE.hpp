/* JSRF Decompilation: JSRF/Actor/CHiddenHoverMember_MAYBE.hpp
Declarations for the object at 0x000E2A20 (see CHiddenHoverMember_MAYBE.cpp): the class
CHiddenHoverMember_MAYBE (vtable 0x001CEAC0, second vtable 0x001CEAB4 at 0x44, 0x204
bytes), one of the objects that the factory 0x000E2F60 makes for a mission
object. It derives from CHoverMember_MAYBE (HoverMember_MAYBE) and overrides slots 16
and 35.
*/

#ifndef CHIDDENHOVERMEMBER_MAYBE_HPP
#define CHIDDENHOVERMEMBER_MAYBE_HPP

#include "HoverMember_MAYBE.hpp" // CHoverMember_MAYBE, HoverRecords
#include "../../MUSASHI/MMatrix.hpp"

struct CHiddenHoverMember_MAYBE : CHoverMember_MAYBE {
	int hidden_MAYBE;   // 0x200, 3 from the start; 0 once it has been hit

	// The constructor is expanded in the factory (it only stores the vtables)
	CHiddenHoverMember_MAYBE(CFlock * lpParent, eACTID ActID, eACTFLAG Flags, HoverRecord * record)
		: CHoverMember_MAYBE(lpParent, ActID, Flags, record) {
	}
	virtual void State0();   // 0x000E2BF0
	virtual void BounceOffStage();   // 0x000E2D60
};

// The sound for an event of the owner (stored in it by the factory)
int __cdecl PlayObjectsSound(int event, D3DVECTOR * position);

// Makes the objects of a mission object
void __cdecl MakeObjectChain(CFlock * owner, HoverRecords * record);

#endif
