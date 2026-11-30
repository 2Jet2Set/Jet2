// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/ThreadFactory.cpp
MUSASHI, 0x0017A610-0x0017A9AF: the class factory of vtable 0x001E4190 with its creation
functions and entry points, see ThreadFactory.hpp.

Evidence for the edges. The factory vtable 0x001E4190 (6 slots) holds QueryInterface 0x00179350,
AddRef 0x00177FE0 and Release 0x001664D0 (shared library bodies), CreateInstance 0x0017A630,
LockServer 0x0017A810 and the scalar deleting destructor 0x0017A610, the first function of the
object. It has the layout of the other class factories (StreamFactory.cpp, SoundSystemFactory.cpp):
scalar deleting destructor, CreateInstance, the two creation functions 0x0017A6D0 and 0x0017A770
(one per interface id CreateInstance accepts), LockServer and the three entry points 0x0017A840
(the factory for the class id 0x001E41C8), 0x0017A8C0 (CoCreateInstance) and 0x0017A940. The
creation functions call the constructors 0x0017B150 and 0x0017BA20: forward calls, so object
edges; the first is the class of vtable 0x001E41D8 (Thread.cpp). The function at
0x0017A5C0 before this object is slot 8 of the vtable 0x001E4130 (the 0x3C byte object whose
constructor is 0x0017A2A0): it belongs to that object, not to this one.
*/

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
