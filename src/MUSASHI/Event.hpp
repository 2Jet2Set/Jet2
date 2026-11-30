/* JSRF Decompilation: MUSASHI/Event.hpp
Declarations for Event.cpp (MUSASHI, 0x001797E0-0x00179A1B): the event object of the
sound library, vtable 0x001E410C (9 slots), made by the entry point MakeEvent
(unit_001795E0.cpp) and constructed by CreateEventObject (the previous object).

The object wraps a Win32 event: slot 3 creates it, slot 4 hands the handle out, slot 5 waits
for it, slots 6 and 7 set and reset it, the destructor closes it.
*/

#ifndef EVENT_HPP
#define EVENT_HPP

#include "ClassFactory.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// HRESULT_FROM_WIN32 as the original's headers expand it (the error is read once per use).

extern const IID IID_CEvent;     // the interface id of the event object
extern LONG g_eventObjectCount;          // the number of event objects alive (this class and the one of CEventGroup)

struct CEvent {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00179900
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release() {                                         // shared body 0x00165570
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall attachNewEvent(BOOL manualReset, BOOL initialState);   // 0x001797E0
	virtual HRESULT __stdcall GetEvent(HANDLE * out) {                      // 0x00179A20 the handle (the code of CEventGroup's slot 4)
		if (this->event != NULL) {
			if (out != NULL) {
				*out = this->event;
				return S_OK;
			}
			return E_INVALIDARG;
		}
		return CO_E_NOTINITIALIZED;
	}
	virtual HRESULT __stdcall WaitForEvent(DWORD milliseconds);                 // 0x00179840 waits
	virtual HRESULT __stdcall SignalEvent();                                   // 0x001798C0 sets the event
	virtual HRESULT __stdcall ClearSignal();                                   // 0x001798E0 resets the event
	virtual ~CEvent();                                                    // 0x001799D0 scalar deleting destructor

	CEvent(IUnknown * outer);                                             // 0x00179990

	IUnknown * outer;      // 0x04
	ULONG refCnt;          // 0x08
	HANDLE event;          // 0x0C
};

#endif
