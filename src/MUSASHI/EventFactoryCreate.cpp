// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/EventFactoryCreate.cpp
The object after EventFactory: the order the compiler emits EventFactory in ends there.
*/

#include "fold_EventFactoryCreate.h"
#include "EventFactory.hpp"

// Address: 0x001793E0
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CEventFactory::~CEventFactory() {
}

// Address: 0x00179400
// Status: matching
// CreateInstance: IUnknown and the interface 0x001E40EC give the first class, 0x001E40DC the second.
HRESULT __stdcall CEventFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CEvent)) {
		return CreateEventObject(outer, (IUnknown * *)out);
	}
	if (SameIID(riid, &IID_CEventGroup)) {
		return CreateEventGroup(outer, (IUnknown * *)out);
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.
// Address: 0x0022ED0C
const char * g_eventProgIds[3] = { "MEvent", "MUSASHI.MEvent", "MUSASHI.MEvent.1" };
