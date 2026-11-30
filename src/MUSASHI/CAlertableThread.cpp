/* JSRF Decompilation: MUSASHI/CAlertableThread.cpp
MUSASHI, 0x0017B6A0-0x0017BF3A: the second thread object of the sound library, CAlertableThread
(vtable 0x001E420C, see CAlertableThread.hpp), the last class before the C runtime (0x0017BF40).

Evidence for the edges. The vtable has 15 slots: QueryInterface 0x0017B7D0, AddRef 0x00177FE0
(shared), Release 0x0017B6A0 (the body shared with the looping stream of LoopingStream, the
first function of this object), 0x0017BC70, 0x0017BE20, 0x0017B840, 0x0017BE70, 0x0017B8C0,
0x0017B6D0, 0x0017A9B0, 0x0017B710, 0x0017AA80, 0x0017B740, 0x0017B770 and the scalar deleting
destructor 0x0017BA00. The destructor 0x0017B910 and the constructor 0x0017BA20 store the vtable.
The slots 5 and 8 (0x0017B840, 0x0017B6D0) and 9 and 11 (0x0017A9B0, 0x0017AA80) have the
bodies of CThread's: the image keeps this object's copies of 5 and 8, which come out among its
members (CThread's fold into them), and CThread's of 9 and 11, so those are inline copies here. The wait function 0x0017BAB0 and the thread function 0x0017BC00 are the alertable twins
of 0x0017B250 and 0x0017B390 (tail of Thread). The vector helpers it calls are the code
before it: push_back 0x0017A330 (CEventGroup.cpp) and resize 0x0017B0D0 (Thread.cpp's
neighbourhood). The next code, __fpclear 0x0017BF40, is the C runtime.
*/

#include "CAlertableThread.hpp"

// Releases the event group a pointer points at and clears the pointer.
static inline void SafeRelease(void * * pointer) {
	if (*pointer != NULL) {
		((CEventGroup *)*pointer)->Release();
		*pointer = NULL;
	}
}

// Address: 0x0017B6A0
// Status: matching
// The linker folded this with the Release of the looping stream of LoopingStream, which has the same body.
ULONG __stdcall CAlertableThread::Release() {
	if (_InterlockedDecrement((long *)&refCnt) == 0) {
		delete this;
		return 0;
	}
	return refCnt;
}

// Address: 0x0017B6D0
// Status: matching
// Slot 8: reads the wait-for-all flag. CThread's copy folds into this one.
HRESULT __stdcall CAlertableThread::GetWaitAll(ThreadMessage * message) {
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

// Address: 0x0017B710
// Status: matching
// Slot 10: resets the event +0x3C and resumes the thread.
HRESULT __stdcall CAlertableThread::Resume() {
	if (this->thread != NULL) {
		this->lock->ResetEventTree(0);
		ResumeThread(this->thread);
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017B740
// Status: matching
// Slot 12: sets the priority of the thread.
HRESULT __stdcall CAlertableThread::SetPriority(int priority) {
	if (this->thread != NULL) {
		return SetThreadPriority(this->thread, priority) ? S_OK : E_FAIL;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017B770
// Status: matching
// Slot 13: sets (or resets) the event of the user with the index.
HRESULT __stdcall CAlertableThread::SetEventState(DWORD index, BOOL set, DWORD a) {
	HRESULT hr;
	if (this->thread != NULL) {
		CEventGroup * event;
		hr = this->GetEvent(index, &event);
		if (hr == 0) {
			if (set) {
				hr = event->SetEventTree(a);
			} else {
				hr = event->ResetEventTree(a);
			}
			if (event != NULL) {
				event->Release();
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0017B7D0
// Status: matching
// QueryInterface: answers IUnknown and the interface of the thread object.
HRESULT __stdcall CAlertableThread::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CAlertableThread)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x0017B840
// Status: matching
// Slot 5: hands out the event of the user with the index (reference added); an empty place gives
// S_FALSE. CThread's copy folds into this one.
HRESULT __stdcall CAlertableThread::GetEvent(DWORD index, CEventGroup * * out) {
	if (this->thread != NULL) {
		index += 2;
		if (out != NULL) {
			if (index < this->events.size()) {
				CEventGroup * event = (CEventGroup *)this->events[index];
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

// Address: 0x0017B8C0
// Status: matching
// Slot 7: sets the wait-for-all flag and wakes the thread up.
HRESULT __stdcall CAlertableThread::SetWaitAll(ThreadMessage * message) {
	if (this->thread != NULL) {
		if (message != NULL && message->size == 0xC) {
			if (message->flags & 1) {
				this->waitAll = message->value;
				((CEventGroup *)this->events[1])->SetEventTree(0);
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0017B910
// Status: matching
// Stops the thread (the first event is set, the thread resumed, waited for and its handle
// closed), releases the events, the vector, the event +0x3C and the outer object.
CAlertableThread::~CAlertableThread() {
	if (this->thread != NULL) {
		((CEventGroup *)this->events[0])->SetEventTree(0);
		ResumeThread(this->thread);
		WaitForSingleObject(this->thread, (DWORD)-1);
		CloseHandle(this->thread);
	}
	for (std::vector<void *>::iterator p = this->events.begin(); p != this->events.end(); ++p) {
		if (*p != NULL) {
			((CEventGroup *)*p)->Release();
			*p = NULL;
		}
	}
	this->events.clear();
	if (this->lock != NULL) {
		this->lock->Release();
		this->lock = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_threadObjectCount);
}

// Address: 0x0017BA00
// Status: matching
// CAlertableThread::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0017BA20
// Status: matching
CAlertableThread::CAlertableThread(IUnknown * outer)
 : outer(outer), refCnt(1), thread(NULL), threadId(0), waitAll(FALSE), callback(NULL), param(0), lock(NULL) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	InitializeCriticalSection(&this->criticalSection);
	_InterlockedIncrement(&g_threadObjectCount);
}

// Address: 0x0017BAB0
// Status: matching
// The alertable wait: the handles of the events are taken under the critical section. The index
// of the signalled one comes back in `signaled`; an interrupted wait (a completion routine ran)
// gives S_FALSE.
HRESULT __stdcall WaitForAlertableEvents(CAlertableThread * self, DWORD * signaled) {
	HRESULT hr;
	if (self->events.size() != 0) {
		std::vector<void *>::iterator source = self->events.begin();
		std::vector<void *> handles;
		EnterCriticalSection(&self->criticalSection);
		handles.resize(self->events.size(), NULL);
		std::vector<void *>::iterator begin = handles.begin();
		std::vector<void *>::iterator end = handles.end();
		std::vector<void *>::iterator dest = begin;
		for (; dest != end; ++dest, ++source) {
			HANDLE handle;
			((CEventGroup *)*source)->GetEvent(&handle);
			*dest = handle;
		}
		LeaveCriticalSection(&self->criticalSection);
		DWORD result = WaitForMultipleObjectsEx(handles.size(), (HANDLE *)&handles[0], self->waitAll, (DWORD)-1, TRUE);
		if (result <= handles.size()) {
			if (signaled != NULL) {
				*signaled = result;
			}
			hr = S_OK;
		} else {
			hr = result == 0xC0 ? S_FALSE : E_FAIL;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0017BC00
// Status: matching
// The thread: ends on the event 0, wakes up again on the event 1 (and after an interrupted wait);
// for the others it resets the event +0x3C, calls back with the index of the user event and sets
// it again; it ends when the callback returns 0.
DWORD __stdcall AlertableEventThreadProc(void * param) {
	CAlertableThread * self = (CAlertableThread *)param;
	BOOL again = TRUE;
	DWORD signaled;
	do {
		HRESULT hr = WaitForAlertableEvents(self, &signaled);
		if (hr == 0) {
			if (signaled == 0) {
				break;
			}
			if (signaled == 1) {
				again = TRUE;
				continue;
			}
			if (signaled < (DWORD)-1) {
				signaled -= 2;
			}
			self->lock->ResetEventTree(0);
			again = self->callback(self, signaled, self->param);
			if (!again) {
				break;
			}
			self->lock->SetEventTree(0);
		} else if (hr < 0) {
			break;
		}
	} while (again);
	return 0;
}

// Address: 0x0017BC70
// Status: matching
// One result and one return, with the release at the end of the callback block written in both arms: VC7 merges them.
// Slot 3: starts the thread. The events are the one that ends it (0), the one that wakes it up (1)
// and `extra` as the first of the user (2). The event +0x3C is made first. A failure releases
// what was made.
HRESULT __stdcall CAlertableThread::StartThread(void * extra, AlertCallback callback, DWORD param, DWORD flags) {
	HRESULT hr;
	if (this->thread != NULL) {
		hr = CO_E_ALREADYINITIALIZED;
	} else {
		if (callback != NULL) {
			void * * slot = (void * *)&this->lock;
			void * stop;
			void * update;
			HRESULT made = MakeNamedEvent(0, 1, 1, 0, slot, NULL);
			if (made >= 0) {
				hr = MakeNamedEvent(0, 1, 0, 0, &stop, NULL);
				if (hr >= 0) {
					hr = MakeNamedEvent(0, 0, 0, 0, &update, NULL);
					if (hr >= 0) {
						((CEventGroup *)stop)->AddRef();
						this->events.push_back(stop);
						((CEventGroup *)update)->AddRef();
						this->events.push_back(update);
						if (extra != NULL) {
							((CEventGroup *)extra)->AddRef();
							this->events.push_back(extra);
						}
						this->callback = callback;
						this->param = param;
						this->thread = CreateThread(NULL, 0, AlertableEventThreadProc, this, flags, &this->threadId);
						if (this->thread != NULL) {
							hr = S_OK;
						} else {
							hr = HRESULT_FROM_WIN32(GetLastError());
						}
						SafeRelease(&update);
					}
					if (hr < 0) {
						for (std::vector<void *>::iterator p = this->events.begin(); p != this->events.end(); ++p) {
							if (*p != NULL) {
								((CEventGroup *)*p)->Release();
								*p = NULL;
							}
						}
						this->events.clear();
					}
					SafeRelease(&stop);
				}
				if (hr < 0) {
					SafeRelease(slot);
				}
				made = hr;
				hr = made;
			} else {
				hr = made;
			}
		} else {
			hr = E_INVALIDARG;
		}
	}
	return hr;
}

// Address: 0x0017BE20
// Status: matching
// Slot 4: adds an event and wakes the thread up to wait on it too.
HRESULT __stdcall CAlertableThread::AddEvent(void * event) {
	if (this->thread != NULL) {
		if (event != NULL) {
			((CEventGroup *)event)->AddRef();
			this->events.push_back(event);
			((CEventGroup *)this->events[1])->SetEventTree(0);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}
