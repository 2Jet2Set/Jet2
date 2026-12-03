// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/Event.cpp
MUSASHI, 0x001797E0-0x00179A1B: the event object, vtable 0x001E410C, see Event.hpp.

*/

#include "fold_Event.h"
#include "Event.hpp"

// Address: 0x001797E0
// Status: matching
// Creates the event (once): an object that has one already answers CO_E_ALREADYINITIALIZED.
HRESULT __stdcall CEvent::attachNewEvent(BOOL manualReset, BOOL initialState) {
	if (this->event != NULL) {
		return CO_E_ALREADYINITIALIZED;
	}
	this->event = CreateEventA(NULL, manualReset, initialState, NULL);
	if (this->event != NULL) {
		return S_OK;
	}
	return HRESULT_FROM_WIN32(GetLastError());
}

// Address: 0x00179840
// Status: matching
// Waits for the event: S_OK when it is signalled, S_FALSE for a timeout or an abandoned wait.
// A wait that fails sets the event again (as the original does).
HRESULT __stdcall CEvent::WaitForEvent(DWORD milliseconds) {
	int result;
	if (this->event != NULL) {
		result = WaitForSingleObject(this->event, milliseconds);
		if (result == 0) {
			return S_OK;
		}
		if (result == WAIT_TIMEOUT) {
			return S_FALSE;
		}
		if (result == WAIT_ABANDONED_0) {
			return S_FALSE;
		}
		HRESULT hr = HRESULT_FROM_WIN32(GetLastError());
		if (hr < 0) {
			SetEvent(this->event);
		}
		return hr;
	} else {
		return CO_E_NOTINITIALIZED;
	}
}

// Address: 0x001798C0
// Status: matching
HRESULT __stdcall CEvent::SignalEvent() {
	if (this->event != NULL) {
		SetEvent(this->event);
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001798E0
// Status: matching
HRESULT __stdcall CEvent::ClearSignal() {
	if (this->event != NULL) {
		ResetEvent(this->event);
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00179900
// Status: matching
// QueryInterface: IUnknown and the interface 0x001E40EC give the object; everything else goes
// to the outer object. One result variable with a single return, as in SoundSystemFactory.cpp.
HRESULT __stdcall CEvent::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CEvent)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->outer != NULL) {
		hr = this->outer->QueryInterface(*riid, ppvObject);
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x00179990
// Status: matching
CEvent::CEvent(IUnknown * outer) : outer(outer), refCnt(1), event(NULL) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_eventObjectCount);
}

// Address: 0x001799D0
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it; the destructor's own copy,
// which nothing calls, is left out by the linker. It closes the event, lets go of the outer object
// and counts the object off.
CEvent::~CEvent() {
	if (event != NULL) {
		CloseHandle(event);
	}
	if (outer != NULL) {
		outer->Release();
		outer = NULL;
	}
	_InterlockedDecrement(&g_eventObjectCount);
}

// Address: 0x001E40DC
extern const IID IID_CEventGroup = { 0xf8743dc2, 0x627c, 0x11d2, { 0xbd, 0x4e, 0x0, 0x0, 0xc0, 0x2d, 0xb0, 0xf3 } };

// Address: 0x001E40EC
extern const IID IID_CEvent = { 0xf8743dc1, 0x627c, 0x11d2, { 0xbd, 0x4e, 0x0, 0x0, 0xc0, 0x2d, 0xb0, 0xf3 } };

// Address: 0x001E40FC
extern const IID CLSID_EventFactory = { 0xf8743dc0, 0x627c, 0x11d2, { 0xbd, 0x4e, 0x0, 0x0, 0xc0, 0x2d, 0xb0, 0xf3 } };

// Address: 0x002651C8
LONG g_eventObjectCount = 0;

// The server lock count beside the object count; the factory's LockServer counts in g_eventLockCount.
// Address: 0x002651CC
LONG g_eventServerLocks_MAYBE = 0;
