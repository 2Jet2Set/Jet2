// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/StreamSoundFactory.cpp
CStreamSoundFactory, 0x00172C70-0x00172FA0.
*/

#include "fold_StreamSoundFactory.h"
#include "CStreamSound.hpp"

// Address: 0x00172C70
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CStreamSoundFactory::~CStreamSoundFactory() {
}

// Address: 0x00172C90
// Status: matching
// IClassFactory::CreateInstance: the two objects of the library for their own interface ids
// (and IUnknown for the first), nothing else.
HRESULT __stdcall CStreamSoundFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CRiffFile)) {
		return CreateFileReader(outer, (IUnknown * *)out);
	}
	if (SameIID(riid, &IID_CWave)) {
		return CreateWave(outer, (IUnknown * *)out);
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.

// Address: 0x0022EBE4
const char * g_factoryClassNames[3] = { "MRIFFFile", "MUSASHI.MRIFFFile", "MUSASHI.MRIFFFile.1" };
