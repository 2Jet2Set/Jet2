// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/StreamFactory.cpp
MUSASHI, 0x00176150-0x0017669D: the class factory of the stream objects of the sound library
(vtable 0x001E3F1C) with its creation functions and entry points, see StreamFactory.hpp.

Evidence for the edges. The factory vtable 0x001E3F1C (6 slots) holds QueryInterface 0x00179350,
AddRef 0x00177FE0 and Release 0x001664D0 (shared library bodies), CreateInstance 0x00176170,
LockServer 0x00176500 and the scalar deleting destructor 0x00176150, the first function of the
object. The object has the layout of the other class factories (CInputClassFactory.cpp,
SoundSystemFactory.cpp): scalar deleting destructor, CreateInstance, the creation functions (here
four, 0x00176280 to 0x00176460, one per interface id that CreateInstance accepts), LockServer
and the three entry points 0x00176530 (the class factory for the class id 0x001E3F74),
0x001765B0 (CoCreateInstance) and 0x00176630. The creation functions call the constructors
0x00176CA0, 0x00177280, 0x00177C40 and 0x00178B70: forward calls, so object edges; the first is
the file object (CBufferedFile.cpp, from 0x001766A0, the next function after the last entry
point). The proposal's edge at 0x00176500 (LockServer) is inside this object: LockServer is
slot 4 of the vtable above and the creation functions come before it, as in the other factories.
The previous function, 0x00175F60, is the Clone slot of the class CMemoryStream (vtable
0x001E3EA8, slots 14 to 17 are 0x00175D60, 0x00175DC0, 0x00175F60, 0x00175C90) and belongs to
the object of that class (CMemoryStream.cpp), not to this one.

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
