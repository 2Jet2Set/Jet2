/* JSRF Decompilation: MUSASHI/ThreadEntryPoints.cpp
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

// The factory's constructor, defined where the factory is made (ThreadFactory.cpp has why).
inline CThreadFactory::CThreadFactory() : outer(NULL), refCnt(1) {
}

// Address: 0x0017A6D0
// Status: matching
// Constructs the object of vtable 0x001E41D8 (0x50 bytes) for the outer object.
HRESULT __stdcall CreateThreadObject(IUnknown * outer, IUnknown * * out) {
	if (out != NULL) {
		CThread * object = new CThread(outer);
		if (object != NULL) {
			*out = (IUnknown *)object;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}

// Address: 0x0017A770
// Status: matching
// Constructs the object of vtable 0x001E420C (0x50 bytes) for the outer object.
HRESULT __stdcall CreateAlertableThreadObject(IUnknown * outer, IUnknown * * out) {
	if (out != NULL) {
		CAlertableThread * object = new CAlertableThread(outer);
		if (object != NULL) {
			*out = (IUnknown *)object;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}

// Address: 0x0017A810
// Status: matching
// IClassFactory::LockServer.
HRESULT __stdcall CThreadFactory::LockServer(BOOL lock) {
	if (lock) {
		_InterlockedIncrement(&g_threadLockCount);
	} else {
		_InterlockedDecrement(&g_threadLockCount);
	}
	return S_OK;
}

// Address: 0x0017A840
// Status: matching
// DllGetClassObject: the class factory for its class id.
HRESULT __stdcall GetThreadClassObject(const IID * clsid, const IID * riid, void * * out) {
	if (SameIID(clsid, &CLSID_ThreadFactory)) {
		CThreadFactory * factory = new CThreadFactory;
		if (factory != NULL) {
			HRESULT hr = factory->QueryInterface(riid, out);
			factory->Release();
			return hr;
		}
		return E_OUTOFMEMORY;
	}
	return CLASS_E_CLASSNOTAVAILABLE;
}

// Address: 0x0017A8C0
// Status: matching
// CoCreateInstance for the class: gets the factory, creates the object and asks it for the
// interface (the context is not used).
HRESULT __stdcall CreateThreadInstance(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out) {
	IClassFactory * factory;
	HRESULT hr = GetThreadClassObject(clsid, &IID_IClassFactory, (void * *)&factory);
	if (hr >= 0) {
		IUnknown * object;
		hr = factory->CreateInstance(outer, *riid, (void * *)&object);
		if (hr >= 0) {
			hr = object->QueryInterface(*riid, out);
			if (object != NULL) {
				object->Release();
				object = NULL;
			}
		}
		if (factory != NULL) {
			factory->Release();
		}
	}
	return hr;
}

// Address: 0x0017A940
// Status: matching
// The entry point that makes the object of the interface 0x001E41A8 (the class CAlertableThread) and
// initializes it with the four arguments (slot 3); the object is released again when that fails.
// A copy of OpenStream.
extern "C" HRESULT __stdcall StartAlertableThread(DWORD a, DWORD b, DWORD c, DWORD d, IUnknown * * out, IUnknown * outer) {
	HRESULT hr;
	if (out != NULL) {
		hr = CreateThreadInstance(&CLSID_ThreadFactory, outer, 1, &IID_CAlertableThread, (void * *)out);
		if (hr >= 0) {
			hr = ((CAlertableThread *)*out)->StartThread((void *)a, (AlertCallback)b, c, d);
			if (hr < 0) {
				if (*out != NULL) {
					(*out)->Release();
					*out = NULL;
				}
			}
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// Address: 0x002651D0
LONG g_threadLockCount = 0;

