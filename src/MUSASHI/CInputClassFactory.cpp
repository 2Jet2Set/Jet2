// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/CInputClassFactory.cpp
MUSASHI, object 0x001664D0-0x0016658F: the class factory of the input wrapper (vtable 0x001E20A0),
see CInputClassFactory.hpp. What makes the objects, with the entry points, is the next object
(InputEntryPoints.cpp).

Order. The destructor is the first function to store the vtable, so the scalar deleting destructor
comes out right behind it; the object is compiled with /Ob2, as /O2 gives, which expands the
destructor in it, and the destructor's own copy, which nothing calls, is left out by the linker.
The constructor is declared in the class and defined where the factory is made (InputEntryPoints.cpp):
written in the class it would send the scalar deleting destructor behind CreateInstance.
*/

#include "fold_CInputClassFactory.h"
#include "CInputClassFactory.hpp"

#include "CDirectInput8.hpp"

// Address: 0x001664D0
// Status: matching
// Release: the last reference deletes the object through the scalar deleting destructor. The
// body is shared with the sound factory's Release (identical code folded).
ULONG __stdcall CInputClassFactory::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00166500
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CInputClassFactory::~CInputClassFactory() {
}

// Address: 0x00166520
// Status: matching
// IClassFactory::CreateInstance: the manager for its own interface ids (IUnknown and 0x001E2168),
// nothing else.
HRESULT __stdcall CInputClassFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IDirectInput8)) {
		return NewManager(outer, (IUnknown * *)out);
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.
// Address: 0x0022EA98
const char * g_inputClassNames[3] = { "DirectInput8", "MUSASHI.DirectInput8", "MUSASHI.DirectInput8.1" };
