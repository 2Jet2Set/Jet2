/* JSRF Decompilation: MUSASHI/EventEntryPoints.cpp
The object after EventFactory: the order the compiler emits EventFactory in ends there.
*/

#include "EventFactory.hpp"

// The factory's constructor, defined where the factory is made (EventFactoryCreate.cpp has why).
inline CEventFactory::CEventFactory() : outer(NULL), refCnt(1) {
}

// Address: 0x001794A0
// Status: matching
// Constructs the object of 0x10 bytes for the outer object.
HRESULT __stdcall CreateEventObject(IUnknown * outer, IUnknown * * out) {
	if (out != NULL) {
		CEvent * object = new CEvent(outer);
		if (object != NULL) {
			*out = (IUnknown *)object;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}

// Address: 0x00179540
// Status: matching
// Constructs the object of 0x3C bytes for the outer object.
HRESULT __stdcall CreateEventGroup(IUnknown * outer, IUnknown * * out) {
	if (out != NULL) {
		CEventGroup * object = new CEventGroup(outer);
		if (object != NULL) {
			*out = (IUnknown *)object;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}


extern const IID CLSID_EventFactory;     // the class id of the factory
extern LONG g_eventLockCount;          // the number of locks of the class factory

HRESULT __stdcall GetEventClassObject(const IID * clsid, const IID * riid, void * * out);
HRESULT __stdcall CreateObjectOfClass(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out);
extern "C" HRESULT __stdcall MakeEvent(DWORD a, DWORD b, IUnknown * * out, IUnknown * outer);
extern "C" HRESULT __stdcall MakeNamedEvent(DWORD a, DWORD b, DWORD c, DWORD d, IUnknown * * out, IUnknown * outer);

// Address: 0x001795E0
// Status: matching
// IClassFactory::LockServer: counts the locks (g_eventLockCount).
HRESULT __stdcall CEventFactory::LockServer(BOOL lock) {
	if (lock) {
		_InterlockedIncrement(&g_eventLockCount);
	} else {
		_InterlockedDecrement(&g_eventLockCount);
	}
	return S_OK;
}

// Address: 0x00179610
// Status: matching
// Hands out the class factory for its class id (DllGetClassObject).
HRESULT __stdcall GetEventClassObject(const IID * clsid, const IID * riid, void * * out) {
	if (SameIID(clsid, &CLSID_EventFactory)) {
		CEventFactory * factory = new CEventFactory;
		if (factory != NULL) {
			HRESULT hr = factory->QueryInterface(riid, out);
			factory->Release();
			return hr;
		}
		return E_OUTOFMEMORY;
	}
	return CLASS_E_CLASSNOTAVAILABLE;
}

// Address: 0x00179690
// Status: matching
// CoCreateInstance for the class: gets the factory, creates the object and asks it for the
// interface.
HRESULT __stdcall CreateObjectOfClass(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out) {
	IClassFactory * factory;
	HRESULT hr = GetEventClassObject(clsid, &IID_IClassFactory, (void * *)&factory);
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

// Address: 0x00179710
// Status: matching
// The entry point that makes the object of the interface 0x001E40EC (vtable 0x001E410C) and
// initializes it with two arguments (slot 3); the object is released again when that fails.
extern "C" HRESULT __stdcall MakeEvent(DWORD a, DWORD b, IUnknown * * out, IUnknown * outer) {
	HRESULT hr;
	if (out != NULL) {
		hr = CreateObjectOfClass(&CLSID_EventFactory, outer, 1, &IID_CEvent, (void * *)out);
		if (hr >= 0) {
			hr = ((CEvent *)*out)->attachNewEvent(a, b);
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

// Address: 0x00179770
// Status: matching
// The same for the interface 0x001E40DC (vtable 0x001E4130), initialized with four arguments.
extern "C" HRESULT __stdcall MakeNamedEvent(DWORD a, DWORD b, DWORD c, DWORD d, IUnknown * * out, IUnknown * outer) {
	HRESULT hr;
	if (out != NULL) {
		hr = CreateObjectOfClass(&CLSID_EventFactory, outer, 1, &IID_CEventGroup, (void * *)out);
		if (hr >= 0) {
			hr = ((CEventGroup *)*out)->MakeEvent((void *)a, b, c, (const char *)d);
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

// Address: 0x002651C4
LONG g_eventLockCount = 0;

