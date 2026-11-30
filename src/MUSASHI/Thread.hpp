/* JSRF Decompilation: MUSASHI/Thread.hpp
Declarations for Thread.cpp (MUSASHI, 0x0017A9B0-0x0017B8AF): the thread object of the
sound library, vtable 0x001E41D8 (13 slots, 0x50 bytes), the first class made by the class
factory CThreadFactory (ThreadFactory.hpp), with the Dinkumware helpers of its vector.

The object owns a thread (the handle at +0x0C), a critical section (+0x20), an event object
that it asks for the handle to wait on (+0x3C, class CEvent) and a vector of event
objects (+0x40; element 0 is set to stop the thread, element 1 to signal it). Its slots are
__stdcall members.
*/

#ifndef THREAD_HPP
#define THREAD_HPP

#include "CBufferedFile.hpp"

extern const IID IID_CThread;     // the interface id of the thread object (the first class of the factory)
extern LONG g_threadObjectCount;          // the number of thread objects alive

struct CThread;
struct CEvent;
typedef BOOL (__stdcall * EventCallback)(CThread * self, DWORD index, DWORD param);

// The message of slot 7 (0x0C bytes); bit 0 of the flags says the value is valid.
struct ThreadMessage {
	DWORD size;          // 0x00 0x0C
	DWORD flags;         // 0x04
	DWORD value;         // 0x08
};

// The thread object. QueryInterface answers IUnknown and its own interface id (0x001E41B8).
struct CThread {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0017AAA0
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release() {                                         // shared body 0x00165E90
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall StartThread(CEvent * extra, EventCallback callback, DWORD param, DWORD flags);   // slot 3: starts the thread
	virtual HRESULT __stdcall AddEvent(CEvent * event);               // slot 4: adds an event
	virtual HRESULT __stdcall GetEvent(DWORD index, void * * out);          // slot 5: gets an event
	virtual HRESULT __stdcall RemoveEvent(CEvent * event);               // slot 6: removes an event or all
	virtual HRESULT __stdcall SetWaitAll(const ThreadMessage * message);  // slot 7
	virtual HRESULT __stdcall GetWaitAll(ThreadMessage * message);        // slot 8: reads the wait-for-all flag
	virtual HRESULT __stdcall Wait(DWORD milliseconds);                 // slot 9: waits for the thread or the event
	virtual HRESULT __stdcall Resume();                                   // slot 10: resumes the thread
	virtual HRESULT __stdcall Suspend();                                   // slot 11: suspends the thread
	virtual ~CThread();                                                    // 0x0017AC20, scalar deleting destructor 0x0017AD10

	CThread(IUnknown * outer);                                             // 0x0017B150

	IUnknown * outer;      // 0x04
	ULONG refCnt;          // 0x08
	HANDLE thread;         // 0x0C
	DWORD threadId;
	DWORD waitAll;        // set from the value of the message of slot 7
	EventCallback callback;   // 0x18 the callback of the thread
	DWORD callbackParam;
	CRITICAL_SECTION criticalSection;   // 0x20
	CEvent * doneEvent;   // 0x3C the event object whose handle slot 9 waits on
	std::vector<CEvent *> events;   // 0x40
};

HRESULT __stdcall WaitForEvents(CThread * self, DWORD * signaled);   // the wait of the thread
DWORD __stdcall EventThreadProc(void * param);                             // the thread

#endif
