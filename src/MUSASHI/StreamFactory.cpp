// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/StreamFactory.cpp
MUSASHI, 0x00176150-0x0017669D: the class factory of the stream objects of the sound library
(vtable 0x001E3F1C) with its creation functions and entry points, see StreamFactory.hpp.

Order. The destructor is the first function to store the vtable, so the scalar deleting destructor
comes out right behind it; the object is compiled with /Ob2, as /O2 gives, which expands the
destructor in it, and the destructor's own copy, which nothing calls, is left out by the linker.
The constructor is declared in the class and defined where the factory is made (StreamFactoryEntries.cpp):
written in the class it would send the scalar deleting destructor behind CreateInstance.
*/

#include "StreamFactory.hpp"

// Address: 0x00176150
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CStreamFactory::~CStreamFactory() {
}

// Address: 0x00176170
// Status: matching
// Quality: stand-in (the last comparison's BOOL is cast to BYTE only for the test of its low byte)
// IClassFactory::CreateInstance: the interface ids IUnknown and 0x001E3F64 give the file object,
// 0x001E3F34 and 0x001E3F54 the next two classes, and 0x001E3F44 (a different comparison
// function) the fourth; nothing else.
// The last comparison consumes only the return's low byte (test al, al).
// IsSameIID returns exactly 0 or 1, so narrowing its BOOL preserves the result.
HRESULT __stdcall CStreamFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IBufferedFile)) {
		return CreateFileObject(outer, (IUnknown * *)out);
	}
	if (SameIID(riid, &IID_CWindowedStream)) {
		return CreateWindowedStream(outer, (IUnknown * *)out);
	}
	if (SameIID(riid, &IID_CLoopingStream)) {
		return CreateLoopingStream(outer, (IUnknown * *)out);
	}
	if ((BYTE)IsSameIID(riid, &IID_IFileStream)) {
		return CreateStreamObject(outer, (IUnknown * *)out);
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.
// Address: 0x0022EBFC
const char * g_streamProgIds[3] = { "MFile2", "MUSASHI.MFile2", "MUSASHI.MFile2.1" };
