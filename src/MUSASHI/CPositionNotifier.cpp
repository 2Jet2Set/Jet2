// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/CPositionNotifier.cpp
CPositionNotifier, 0x00172820-0x00172C30.
*/

#include "fold_CPositionNotifier.h"
#include "CStreamSound.hpp"



// Address: 0x00172820
// Status: matching
// Sets the stream object to watch, once.
HRESULT __stdcall CPositionNotifier::SetWatchedObject(CStreamSound * object) {
	if (this->object != NULL) {
		return CO_E_ALREADYINITIALIZED;
	}
	if (object != NULL) {
		this->object = object;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00172850
// Status: matching
// Clears the 64 bit position at +0x28.
HRESULT __stdcall CPositionNotifier::ClearLastPosition() {
	this->last = 0;
	return S_OK;
}

// Address: 0x00172870
// Status: matching
// The end-minus-margin threshold uses a 64-bit local; the DWORD subtraction wraps before
// widening. Compute the margin before retaining the byte rate, and assign the time threshold
// in each sign-bit branch, so the flags test can finish before loading the time.
// Slot 4: the check of the notifier. Reads the position of the stream object it watches (in
// bytes, slot 20) with its format (slot 17) and the loop points (slot 6, flags 0x2808000) and
// collects the points passed since the last check: 0x10 the end (+0x30 of the request), 0x20
// the loop start (+0x24), 0x40 and 0x80 the same less a margin of a thirtieth of a second, 1
// the time of the description (milliseconds, or bytes with the sign bit). A point is passed
// when the last position is before it and the new one is past it or wrapped around. Then the
// event is signalled (flag 2) and the callback called (flag 4) with what fired.
HRESULT __stdcall CPositionNotifier::CheckPoints() {
	WAVEFORMATEX * format;
	DWORD rate;
	HRESULT hr;
	unsigned __int64 position;
	if (this->object != NULL) {
		if (this->description.flags != 0) {
			SoundParameters params;
			memset(&params, 0, sizeof(params));
			params.size = sizeof(params);
			params.flags = 0x2808000;
			this->object->GetParameters(&params);
			this->object->GetFormat(&format);
			hr = this->object->GetPlayPosition((LONGLONG *)&position, 1);
			if (hr >= 0) {
				DWORD margin = format->nAvgBytesPerSec / (format->nBlockAlign * 30) * format->nBlockAlign;
				rate = format->nAvgBytesPerSec;
				DWORD fired = 0;
				DWORD end = params.endPosition;
				if ((this->description.flags & 0x10) != 0 && this->last < end && (position < this->last || position >= end)) {
					fired = 0x10;
				}
				DWORD loop = params.loopEnd;
				if ((this->description.flags & 0x20) != 0 && this->last < loop && (position < this->last || position >= loop)) {
					fired |= 0x20;
				}
				if ((this->description.flags & 0x40) != 0) {
					unsigned __int64 point = end - margin;
					if (this->last < point && (position < this->last || position >= point)) {
						fired |= 0x40;
					}
				}
				if ((this->description.flags & 0x80) != 0) {
					DWORD point = loop - margin;
					if (this->last < point && (position < this->last || position >= point)) {
						fired |= 0x80;
					}
				}
				if ((this->description.flags & 1) != 0) {
					DWORD point;
					if ((this->description.flags & 0x80000000) == 0) {
						point = (DWORD)((LONGLONG)(this->description.time * 1000) / (LONGLONG)rate);
					} else {
						point = this->description.time;
					}
					if (this->last < point && (position < this->last || position >= point)) {
						fired |= 1;
					}
				}
				if (fired != 0) {
					if ((this->description.flags & 2) != 0 && this->description.event != NULL) {
						SetEvent(this->description.event);
					}
					if ((this->description.flags & 4) != 0 && this->description.callback != NULL) {
						this->description.callback(this->object, fired, this->description.context);
					}
				}
				this->last = position;
			}
		} else {
			hr = S_OK;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00172AD0
// Status: matching
// Sets the description (0x18 bytes); NULL clears it, another size is rejected.
HRESULT __stdcall CPositionNotifier::SetDescription(const NotifyDescription * description) {
	if (description == NULL) {
		memset(&this->description, 0, sizeof(this->description));
		return S_OK;
	}
	if (description->size == sizeof(NotifyDescription)) {
		this->description = *description;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00172B20
// Status: matching
// Hands out the description; the caller's dwSize must be 0x18.
HRESULT __stdcall CPositionNotifier::GetDescription(NotifyDescription * description) {
	if (description != NULL && description->size == sizeof(NotifyDescription)) {
		*description = this->description;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00172B50
// Status: matching
// QueryInterface: IUnknown and the interface id of the class give the object itself, anything
// else goes to the object it was made for.
HRESULT __stdcall CPositionNotifier::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CPositionNotifier)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->owner != NULL) {
		hr = this->owner->QueryInterface(*riid, ppvObject);
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x00172BE0
// Status: matching
CPositionNotifier::CPositionNotifier(IUnknown * owner)
 : owner(owner), refCnt(1), object(NULL) {
	if (owner != NULL) {
		owner->AddRef();
	}
	memset(&this->description, 0, sizeof(this->description));
	this->last = 0;
	_InterlockedIncrement(&g_libraryObjectCount);
}

// Address: 0x00172C30
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it: the object is compiled
// with /Ob2, as /O2 gives, and the destructor's own copy, which nothing calls, is left out by the
// linker. It waits for the destructor behind the constructor and so comes out last.
CPositionNotifier::~CPositionNotifier() {
	if (owner != NULL) {
		owner->Release();
		owner = NULL;
	}
	_InterlockedDecrement(&g_libraryObjectCount);
}

// ---- the class factory CStreamSoundFactory ----

// CStreamSoundFactory::`scalar_deleting_destructor', generated with the vtable.

