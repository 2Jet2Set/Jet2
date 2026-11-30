/* JSRF Decompilation: MUSASHI/Thread.cpp
MUSASHI, 0x0017A9B0-0x0017B8AF: the thread object of vtable 0x001E41D8 (see Thread.hpp)
with the Dinkumware helpers of its vector.

Evidence for the edges. The vtable 0x001E41D8 (13 slots) holds QueryInterface 0x0017AAA0, AddRef
0x00177FE0, Release 0x00165E90 (shared bodies), the slots 0x0017B3E0, 0x0017B580, 0x0017B840,
0x0017B5D0, 0x0017AB70, 0x0017B6D0, 0x0017A9B0, 0x0017AA50, 0x0017AA80 and the scalar deleting
destructor 0x0017AD10; its constructor is 0x0017B150 (called by 0x0017A6D0, the creation
function of the class factory in ThreadFactory.cpp, which ends at 0x0017A9A8). The object
therefore starts at 0x0017A9B0, the first of its own functions after the factory's entry
points. The helpers 0x0017AB10, 0x0017AB40, 0x0017ABC0 and 0x0017ABF0 between its slots are the
library bodies of the vector of pointers that the linker kept (the same code serves every vector
of pointers: many callers in other objects); 0x0017AD30, 0x0017ADB0, 0x0017B050 and 0x0017B1E0
are the _Xlen, _Insert_n, resize and push_back of this class's own vector (+0x40), and 0x0017B0D0
the resize of the vector of event groups that the wait 0x0017B250 fills with handles. The slots
3, 4 and 6 and the thread function follow the vector helpers; the object ends with slot 6, before
the Release 0x0017B6A0 that starts the second thread object (CAlertableThread.cpp). Slots 5 and 8 have
the bodies of the second thread object's, and the image keeps that object's copies.
*/

#include "Thread.hpp"
#include "SoundSystemFactory.hpp"
#include "Event.hpp"
#include "CEventGroup.hpp"

extern "C" HRESULT __stdcall MakeEvent(DWORD a, DWORD b, CEvent * * out, IUnknown * outer);

// Slot 8: reads the wait-for-all flag; folded into the second thread object's copy 0x0017B6D0.
HRESULT __stdcall CThread::GetWaitAll(ThreadMessage * message) {
	if (this->thread != NULL) {
		if (message != NULL && message->size == 0xC) {
			if (message->flags & 1) {
				message->value = this->waitAll;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017A9B0
// Status: matching
// Slot 9: waits for the thread or for the event of +0x3C (its handle comes from the event
// object's slot 4). When the thread ends first the handle is closed and the call fails; when
// the event is signalled it succeeds; a timeout gives S_FALSE and a failed wait E_FAIL.
HRESULT __stdcall CThread::Wait(DWORD milliseconds) {
	if (this->thread != NULL) {
		HANDLE event;
		this->doneEvent->GetEvent(&event);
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

// Address: 0x0017AA50
// Status: matching
// Slot 10: resets the event of +0x3C and resumes the thread.
HRESULT __stdcall CThread::Resume() {
	if (this->thread != NULL) {
		this->doneEvent->ClearSignal();
		ResumeThread(this->thread);
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017AA80
// Status: matching
// Slot 11: suspends the thread.
HRESULT __stdcall CThread::Suspend() {
	if (this->thread != NULL) {
		SuspendThread(this->thread);
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017AAA0
// Status: matching
// QueryInterface: IUnknown and the interface 0x001E41B8; nothing else.
HRESULT __stdcall CThread::QueryInterface(const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CThread)) {
		*out = this;
		this->AddRef();
		return S_OK;
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// Slot 5: hands out the event of the user with the index (reference added); an empty place gives
// S_FALSE. Folded into the second thread object's copy 0x0017B840.
HRESULT __stdcall CThread::GetEvent(DWORD index, void * * out) {
	if (this->thread != NULL) {
		index += 2;
		if (out != NULL) {
			if (index < this->events.size()) {
				CEvent * event = this->events[index];
				if (event != NULL) {
					event->AddRef();
					*out = event;
					return S_OK;
				}
				*out = NULL;
				return S_FALSE;
			}
			*out = NULL;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// The library bodies kept by the linker for every vector of pointers: copy_backward, the
// uninitialized copy and fill, and _Tidy.

// Address: 0x0017AB10
// Status: matching
// Symbol: ?copy_backward@std@@YA?AV?$_Ptrit@PAUCEvent@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@1@V21@00@Z

// Address: 0x0017AB40
// Status: matching
// Symbol: ?_Uninit_copy@std@@YAPAPAUCEvent@@V?$_Ptrit@PAUCEvent@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@1@0PAPAU2@AAV?$allocator@PAUCEvent@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0017AB70
// Status: matching
// Slot 7: a message of 0x0C bytes; with bit 0 the value is stored and the event object of the
// vector's second element is set.
HRESULT __stdcall CThread::SetWaitAll(const ThreadMessage * message) {
	if (this->thread != NULL) {
		if (message != NULL && message->size == 0xC) {
			if (message->flags & 1) {
				this->waitAll = message->value;
				this->events[1]->SignalEvent();
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017ABC0
// Status: matching
// Symbol: ?_Uninit_fill_n@std@@YAXPAPAUCEvent@@IABQAU2@AAV?$allocator@PAUCEvent@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0017ABF0
// Status: matching
// Symbol: ?_Tidy@?$vector@PAUCEvent@@V?$allocator@PAUCEvent@@@std@@@std@@IAEXXZ

// Address: 0x0017AC20
// Status: matching
// Stops the thread (the first event object is set, then the thread is resumed, waited for and its
// handle closed), releases the event objects and the vector, the event object of +0x3C and the
// outer object, and counts the object off (g_threadObjectCount). The vector is destroyed by its own
// destructor at the end.
CThread::~CThread() {
	if (this->thread != NULL) {
		this->events[0]->SignalEvent();
		ResumeThread(this->thread);
		WaitForSingleObject(this->thread, (DWORD)-1);
		CloseHandle(this->thread);
	}
	for (std::vector<CEvent *>::iterator p = this->events.begin(); p != this->events.end(); ++p) {
		if (*p != NULL) {
			(*p)->Release();
			*p = NULL;
		}
	}
	this->events.clear();
	if (this->doneEvent != NULL) {
		this->doneEvent->Release();
		this->doneEvent = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_threadObjectCount);
}

// Address: 0x0017AD10
// Status: matching
// CThread::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0017AD30
// Status: matching
// Symbol: ?_Xlen@?$vector@PAUCEvent@@V?$allocator@PAUCEvent@@@std@@@std@@IBEXXZ

// Address: 0x0017ADB0
// Status: matching
// Symbol: ?_Insert_n@?$vector@PAUCEvent@@V?$allocator@PAUCEvent@@@std@@@std@@IAEXV?$_Ptrit@PAUCEvent@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@2@IABQAUCEvent@@@Z

// Address: 0x0017B050
// Status: matching
// Symbol: ?resize@?$vector@PAUCEvent@@V?$allocator@PAUCEvent@@@std@@@std@@QAEXIPAUCEvent@@@Z

// Address: 0x0017B0D0
// Status: matching
// Symbol: ?resize@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXIPAX@Z
// The resize of the vector of event groups (CEventGroup.hpp), which the wait 0x0017B250 uses
// for its handles; the linker kept this object's copy.

// Address: 0x0017B150
// Status: matching
// The outer object argument is not used: the member is cleared and then tested (a defect of the
// original, the AddRef never happens).
CThread::CThread(IUnknown * outer)
 : outer(NULL), refCnt(1), thread(NULL), threadId(0), waitAll(0), callback(0), callbackParam(0), doneEvent(NULL) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	InitializeCriticalSection(&this->criticalSection);
	_InterlockedIncrement(&g_threadObjectCount);
}

// Address: 0x0017B1E0
// Status: matching
// Symbol: ?push_back@?$vector@PAUCEvent@@V?$allocator@PAUCEvent@@@std@@@std@@QAEXABQAUCEvent@@@Z

// Address: 0x0017B250
// Status: matching
// Waits for one of the events (or all of them): the handles are taken under the critical section.
// The index of the signalled one comes back in `signaled`.
HRESULT __stdcall WaitForEvents(CThread * self, DWORD * signaled) {
	HRESULT hr;
	if (self->events.size() != 0) {
		std::vector<CEvent *>::iterator source = self->events.begin();
		std::vector<void *> handles;
		EnterCriticalSection(&self->criticalSection);
		handles.resize(self->events.size());
		std::vector<void *>::iterator begin = handles.begin();
		std::vector<void *>::iterator end = handles.end();
		std::vector<void *>::iterator dest = begin;
		for (; dest != end; ++dest, ++source) {
			HANDLE handle;
			(*source)->GetEvent(&handle);
			*dest = handle;
		}
		LeaveCriticalSection(&self->criticalSection);
		DWORD result = WaitForMultipleObjects(handles.size(), (HANDLE *)&handles[0], self->waitAll, (DWORD)-1);
		if (result <= handles.size()) {
			if (signaled != NULL) {
				*signaled = result;
			}
			hr = S_OK;
		} else {
			hr = E_FAIL;
		}
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017B390
// Status: matching
// The exit test is held in an int first (`done`); written inline, VC7 copies the call and test to the
// bottom of the loop instead of ending it with a plain jmp (found by tools/permute.py).
// The thread: waits, ends on the event 0 and wakes up again on the event 1; for the others it
// resets the event +0x3C, calls back with the index of the user event and sets it again; the
// thread ends when the callback returns 0.
DWORD __stdcall EventThreadProc(void * param) {
	CThread * self = (CThread *)param;
	for (;;) {
		DWORD signaled;
		int done = WaitForEvents(self, &signaled) < 0 || signaled == 0;
		if (done) {
			return 0;
		}
		if (signaled != 1) {
			self->doneEvent->ClearSignal();
			if (!self->callback(self, signaled - 2, self->callbackParam)) {
				return 0;
			}
			self->doneEvent->SignalEvent();
		}
	}
	return 0;
}

// Address: 0x0017B3E0
// Status: matching
// One result and one return for the whole function: any return inside the callback block moves every push to the entry.
// Slot 3: starts the thread. The events are the one that ends it (0), the one that wakes it up (1)
// and `extra` as the first of the user (2). The event +0x3C is made first. A failure releases
// what was made. The original keeps the extra reference of the first event.
HRESULT __stdcall CThread::StartThread(CEvent * extra, EventCallback callback, DWORD param, DWORD flags) {
	HRESULT hr;
	if (this->thread != NULL) {
		hr = CO_E_ALREADYINITIALIZED;
	} else {
		if (callback != NULL) {
			CEvent * * slot = &this->doneEvent;
			CEvent * stop;
			CEvent * update;
			hr = MakeEvent(1, 1, slot, NULL);
			if (hr >= 0) {
				hr = MakeEvent(1, 0, &stop, NULL);
				if (hr >= 0) {
					hr = MakeEvent(0, 0, &update, NULL);
					if (hr >= 0) {
						stop->AddRef();
						this->events.push_back(stop);
						update->AddRef();
						this->events.push_back(update);
						if (update != NULL) {
							update->Release();
							update = NULL;
						}
						if (extra != NULL) {
							extra->AddRef();
							this->events.push_back(extra);
						}
						this->callback = callback;
						this->callbackParam = param;
						this->thread = CreateThread(NULL, 0, EventThreadProc, this, flags, &this->threadId);
						if (this->thread != NULL) {
							hr = S_OK;
						} else {
							hr = HRESULT_FROM_WIN32(GetLastError());
						}
					}
					if (hr < 0) {
						for (std::vector<CEvent *>::iterator p = this->events.begin(); p != this->events.end(); ++p) {
							if (*p != NULL) {
								(*p)->Release();
								*p = NULL;
							}
						}
						this->events.clear();
					}
				}
				if (hr < 0) {
					if (*slot != NULL) {
						(*slot)->Release();
						*slot = NULL;
					}
				}
			}
		} else {
			hr = E_INVALIDARG;
		}
	}
	return hr;
}

// Address: 0x0017B580
// Status: matching
// Slot 4: adds an event and wakes the thread up to wait on it too.
HRESULT __stdcall CThread::AddEvent(CEvent * event) {
	if (this->thread != NULL) {
		if (event != NULL) {
			event->AddRef();
			this->events.push_back(event);
			this->events[1]->SignalEvent();
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017B5D0
// Status: matching
// Slot 6: removes an event, or, with none, all the events of the user (from index 2 on); wakes the
// thread up. The search leaves its loop with `break` (a `return S_OK` inside the loop makes VC7
// push esi at entry instead of after the event test); the size test alone covers the empty vector.
HRESULT __stdcall CThread::RemoveEvent(CEvent * event) {
	if (this->thread != NULL) {
		if (event != NULL) {
			for (std::vector<CEvent *>::iterator p = this->events.begin(); p != this->events.end(); ++p) {
				if (*p == event) {
					if (*p != NULL) {
						(*p)->Release();
						*p = NULL;
					}
					this->events[1]->SignalEvent();
					break;
				}
			}
		} else {
			std::vector<CEvent *> * list = &this->events;
			if (list->size() > 2) {
				for (std::vector<CEvent *>::iterator p = this->events.begin() + 2; p != this->events.end(); ++p) {
					if (*p != NULL) {
						(*p)->Release();
						*p = NULL;
					}
				}
				list->resize(2);
				this->events[1]->SignalEvent();
			}
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001E41A8
extern const IID IID_CAlertableThread = { 0x588210a2, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E41B8
extern const IID IID_CThread = { 0x588210a1, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E41C8
extern const IID CLSID_ThreadFactory = { 0x588210a0, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x002651D4
LONG g_threadObjectCount = 0;

// The server lock count beside the object count; the factory's LockServer counts in g_threadLockCount.
// Address: 0x002651D8
LONG g_threadServerLocks_MAYBE = 0;
