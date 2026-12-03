// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/ThreadFactory.cpp
MUSASHI, 0x0017A610-0x0017A9AF: the class factory of vtable 0x001E4190 with its creation
functions and entry points, see ThreadFactory.hpp.

*/

#include "fold_ThreadFactory.h"
#include "ThreadFactory.hpp"

// Address: 0x0017A610
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CThreadFactory::~CThreadFactory() {
}

// Address: 0x0017A630
// Status: matching
// IClassFactory::CreateInstance: the interface ids IUnknown and 0x001E41B8 give the first class,
// 0x001E41A8 the second; nothing else.
HRESULT __stdcall CThreadFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CThread)) {
		return CreateThreadObject(outer, (IUnknown * *)out);
	}
	if (SameIID(riid, &IID_CAlertableThread)) {
		return CreateAlertableThreadObject(outer, (IUnknown * *)out);
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.
// Address: 0x0022ED18
const char * g_threadProgIds[3] = { "MThread", "MUSASHI.MThread", "MUSASHI.MThread.1" };
