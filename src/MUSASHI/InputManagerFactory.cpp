// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/InputManagerFactory.cpp
The object after CManagerFactory: the order the compiler emits CManagerFactory in ends there.
*/

#include "fold_InputManagerFactory.h"
#include "CManagerFactory.hpp"
#include "CEventGroup.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The device whose vertical blank callback setVBlankCallback sets
#include <xtl.h>

extern UINT g_vblankCount;

// Address: 0x0015FA60
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CManagerFactory::~CManagerFactory() {
}

// Address: 0x0015FA80
// Status: matching
// Slot 3 of the class factory (IClassFactory::CreateInstance): makes the manager for the
// interface ids it supports.
HRESULT __stdcall CManagerFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * ppv) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IInputManager)) {
		hr = MakeManager(outer, (CInputManager * *)ppv);
	} else {
		*ppv = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.
// Address: 0x0022EA10
const char * g_inputProgIds[3] = { "MGameInput8", "MUSASHI.MGameInput8", "MUSASHI.MGameInput8.1" };
