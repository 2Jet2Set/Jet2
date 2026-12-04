/* JSRF Decompilation: MUSASHI/AlertableThreadEvents.cpp
The object after CAlertableThread: the order the compiler emits CAlertableThread in ends there.
*/

#include "CAlertableThread.hpp"

// Releases the event group a pointer points at and clears the pointer.
// Layout: stand-in (an inline helper nothing in the file calls)
static inline void SafeRelease(void * * pointer) {
	if (*pointer != NULL) {
		((CEventGroup *)*pointer)->Release();
		*pointer = NULL;
	}
}

// Address: 0x0017BE70
// Status: matching
// Slot 6: removes an event, or, with none, all the events of the user (from index 2 on); wakes the
// thread up.
HRESULT __stdcall CAlertableThread::RemoveEvent(CEventGroup * event) {
	HRESULT hr;
	if (this->thread != NULL) {
	if (event != NULL) {
		for (std::vector<void *>::iterator p = this->events.begin(); p != this->events.end(); ++p) {
			if (*p == event) {
				if (*p != NULL) {
					((CEventGroup *)*p)->Release();
					*p = NULL;
				}
				((CEventGroup *)this->events[1])->SetEventTree(0);
				break;
			}
		}
	} else {
		std::vector<void *> * list = &this->events;
		if (list->size() > 2) {
		for (std::vector<void *>::iterator p = this->events.begin() + 2; p != this->events.end(); ++p) {
			if (*p != NULL) {
				((CEventGroup *)*p)->Release();
				*p = NULL;
			}
		}
		list->resize(2, NULL);
		((CEventGroup *)this->events[1])->SetEventTree(0);
		}
	}
	hr = S_OK;
	} else {
	hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}
