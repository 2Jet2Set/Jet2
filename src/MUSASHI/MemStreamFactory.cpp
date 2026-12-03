// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/MemStreamFactory.cpp
CMemoryStreamFactory, 0x00174960-0x00174BC0.
*/

#include "fold_MemStreamFactory.h"
#include "CWave.hpp"


// Address: 0x00174960
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CMemoryStreamFactory::~CMemoryStreamFactory() {
}

// Address: 0x00174980
// Status: matching
// IClassFactory::CreateInstance: IUnknown and the interface of the next object only.
HRESULT __stdcall CMemoryStreamFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * out) {
	if (!SameIID(riid, &IID_IUnknown) && !SameIID(riid, &IID_IMemoryStream)) {
		*out = NULL;
		return E_NOINTERFACE;
	}
	return CreateMemStream(outer, (IUnknown * *)out);
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.

// Address: 0x0022EBF0
const char * g_memStreamProgIds[3] = { "MemStream", "MUSASHI.MemStream", "MUSASHI.MemStream.1" };

extern const IID IID_IMemoryBuffer;

// Address: 0x001E3E1C
const IID IID_IMemoryBuffer = { 0x58821142, 0x627c, 0x11d2, { 0xbd, 0x4e, 0x0, 0x0, 0xc0, 0x2d, 0xb0, 0xf3 } };

// Address: 0x001E3E2C
const IID IID_IMemoryStream = { 0x58821141, 0x627c, 0x11d2, { 0xbd, 0x4e, 0x0, 0x0, 0xc0, 0x2d, 0xb0, 0xf3 } };

// Address: 0x001E3E3C
const IID CLSID_MemoryStream = { 0x58821140, 0x627c, 0x11d2, { 0xbd, 0x4e, 0x0, 0x0, 0xc0, 0x2d, 0xb0, 0xf3 } };
