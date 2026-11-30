/* JSRF Decompilation: MUSASHI/CAlertableThread.hpp
Declarations for CAlertableThread.cpp (MUSASHI, 0x0017B6A0-0x0017BF3A): the second thread object of
the sound library, vtable 0x001E420C (15 slots), the last class before the C runtime (0x0017BF40).

It is the twin of CThread (Thread.hpp) with an alertable wait: the same layout
(+0x04 outer object, +0x08 reference count, +0x0C thread, +0x10 its id, +0x14 wait for all,
+0x18 callback, +0x1C its argument, +0x20 critical section, +0x3C the event reset while the
callback runs, +0x40 the vector of events), but its events are the event groups CEventGroup
(CEventGroup.hpp, made by MakeNamedEvent), whose slots 6 and 7 take one more argument; the
vector and the slots that fill it handle them as plain pointers. Index 0 of the vector ends
the thread, index 1 wakes it up to rebuild the wait set, from 2 on the events of the user. The
slots 5, 8, 9 and 11 have the bodies of the slots of CThread, and the linker keeps one copy of
each: of 5 and 8 this class's (CAlertableThread.cpp), of 9 and 11 CThread's; here 9 and 11 are inline
copies.
*/

#ifndef CALERTABLETHREAD_HPP
#define CALERTABLETHREAD_HPP

#include "ClassFactory.hpp"
#include "Thread.hpp"
#include "CEventGroup.hpp"

extern const IID IID_CAlertableThread;     // the interface id of the thread object (besides IUnknown)

extern "C" HRESULT __stdcall MakeNamedEvent(DWORD a, DWORD b, DWORD c, DWORD d, void * * out, IUnknown * outer);

struct CAlertableThread;
typedef BOOL (__stdcall * AlertCallback)(CAlertableThread * self, DWORD index, DWORD param);

struct CAlertableThread {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0017B7D0
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release();                                          // shared body 0x0017B6A0
	virtual HRESULT __stdcall StartThread(void * extra, AlertCallback callback, DWORD param, DWORD flags);   // slot 3: starts the thread
	virtual HRESULT __stdcall AddEvent(void * event);                       // slot 4: adds an event
	virtual HRESULT __stdcall GetEvent(DWORD index, CEventGroup * * out);     // slot 5: gets an event
	virtual HRESULT __stdcall RemoveEvent(CEventGroup * event);               // slot 6: removes an event, or all
	virtual HRESULT __stdcall SetWaitAll(ThreadMessage * message);        // slot 7
	virtual HRESULT __stdcall GetWaitAll(ThreadMessage * message);        // slot 8: reads the wait-for-all flag
	virtual HRESULT __stdcall Wait(DWORD milliseconds) {                    // slot 9 (body 0x0017A9B0)
		if (this->thread != NULL) {
			HANDLE event;
			this->lock->GetEvent(&event);
			HANDLE handles[2];
			handles[0] = this->thread;
			handles[1] = event;
			DWORD result = WaitForMultipleObjects(2, handles, FALSE, milliseconds);
			if (result == 0) {
				CloseHandle(this->thread);
				this->thread = NULL;
				return E_FAIL;
			}
			if (result == 1) {
				return S_OK;
			}
			return result == WAIT_TIMEOUT ? S_FALSE : E_FAIL;
		}
		return CO_E_NOTINITIALIZED;
	}
	virtual HRESULT __stdcall Resume();                                   // slot 10
	virtual HRESULT __stdcall Suspend() {                                      // slot 11 (body 0x0017AA80)
		if (this->thread != NULL) {
			SuspendThread(this->thread);
			return S_OK;
		}
		return CO_E_NOTINITIALIZED;
	}
	virtual HRESULT __stdcall SetPriority(int priority);                       // slot 12
	virtual HRESULT __stdcall SetEventState(DWORD index, BOOL set, DWORD a);     // slot 13
	virtual ~CAlertableThread();                                                    // slot 14: 0x0017BA00 scalar deleting destructor, 0x0017B910 destructor

	CAlertableThread(IUnknown * outer);                                             // 0x0017BA20

	IUnknown * outer;                  // 0x04
	ULONG refCnt;                      // 0x08
	HANDLE thread;                     // 0x0C
	DWORD threadId;                    // 0x10
	BOOL waitAll;                      // 0x14
	AlertCallback callback;        // 0x18
	DWORD param;                       // 0x1C
	CRITICAL_SECTION criticalSection;  // 0x20
	CEventGroup * lock;               // 0x3C
	std::vector<void *> events;        // 0x40 (CEventGroup *)
};

HRESULT __stdcall WaitForAlertableEvents(CAlertableThread * self, DWORD * signaled);
DWORD __stdcall AlertableEventThreadProc(void * param);

#endif
