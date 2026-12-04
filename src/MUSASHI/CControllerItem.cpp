// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/CControllerItem.cpp
MUSASHI, object 0x00165E90-0x001664CA: the input items CControllerItem of the controller object of
the input wrapper, see CControllerItem.hpp.
*/

#include "fold_CControllerItem.h"
#include "CControllerItem.hpp"

// Address: 0x00165E90
// Status: matching
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CControllerItem::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00165EC0
// Status: matching
// Quality: stand-in (the description's size is the number 0x5C where sizeof(ControllerItemDescription) belongs)
// Sets what the item is made from; the number of objects is those before the first 0.
HRESULT __stdcall CControllerItem::SetDescription(const ControllerItemDescription * description) {
	if (this->description.dwSize == 0x5C) {
		return CO_E_ALREADYINITIALIZED;
	}
	if (description != NULL && description->dwSize == 0x5C) {
		UINT n = 0;
		while (n < 8 && description->objects[n] != 0) {
			n++;
		}
		this->count = n;
		this->description = *description;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00165F20
// Status: matching
// Quality: stand-in (the description's size and the repeat's are the numbers 0x5C and 0x18 where sizeof belongs)
// Sets the dead zone and limit (flag 2) and the auto repeat times (flag 1).
HRESULT __stdcall CControllerItem::SetRepeat(const ControllerItemRepeat * repeat) {
	if (this->description.dwSize == 0x5C) {
		if (repeat != NULL && repeat->dwSize == 0x18) {
			if (repeat->dwFlags & 2) {
				this->description.deadZone = repeat->deadZone;
				this->description.limit = repeat->limit;
			}
			if (repeat->dwFlags & 1) {
				this->description.repeatDelay = repeat->repeatDelay;
				this->description.repeatInterval = repeat->repeatInterval;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00165F70
// Status: matching
// Quality: stand-in (the description's size and the repeat's are the numbers 0x5C and 0x18 where sizeof belongs)
// Gets what SetRepeat sets.
HRESULT __stdcall CControllerItem::GetRepeat(ControllerItemRepeat * repeat) {
	if (this->description.dwSize == 0x5C) {
		if (repeat != NULL && repeat->dwSize == 0x18) {
			DWORD flags = repeat->dwFlags;
			if (flags & 2) {
				repeat->deadZone = this->description.deadZone;
				repeat->limit = this->description.limit;
			}
			if (flags & 1) {
				repeat->repeatDelay = this->description.repeatDelay;
				repeat->repeatInterval = this->description.repeatInterval;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00165FD0
// Status: matching
// Quality: stand-in (the description's size is the number 0x5C where sizeof(ControllerItemDescription) belongs)
HRESULT __stdcall CControllerItem::GetState(ControllerItemState * state) {
	if (this->description.dwSize == 0x5C) {
		if (state != NULL) {
			state->value = this->value;
			state->held = this->held;
			state->signal = this->signal;
			state->repeat = this->repeat;
			state->userData_MAYBE = this->description.userData_MAYBE;
			state->userValue_MAYBE = this->description.userValue_MAYBE;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00166020
// Status: matching
// Quality: stand-in (the description's size is the number 0x5C where sizeof(ControllerItemDescription) belongs)
// Gets what the item is made from.
HRESULT __stdcall CControllerItem::GetDescription(ControllerItemDescription * description) {
	if (this->description.dwSize == 0x5C) {
		if (description != NULL && description->dwSize == 0x5C) {
			*description = this->description;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00166060
// Status: matching
// Quality: stand-in (the description's size is the number 0x5C where sizeof(ControllerItemDescription) belongs)
// The auto-repeat test goes into a BOOL and the update without a device returns
// CO_E_NOTINITIALIZED from an else: VC7 then keeps the `signal = 1` tail at the `held == 1` test
// and jumps back to it from the repeat tests, as the original does. The separate `signal = 1`
// statements keep the constant 1 in ebp. The scaling uses jump threading into a sign test and
// abs(); the dead zone tests take the zero case first.
// Update. With a device it asks the device for the raw value and range of each object and notes
// which objects answered with a nonzero value (the first one also gives the raw value and range
// of the item). Without one (the call that ends the update) it scales the raw value of the first
// object to -10000..10000 between the dead zone and the limit, counts the frames held and
// restarts the repeat count (as the tracker of CInputTracker.cpp does), and gives the signal: 1
// on the press and on every repeat, -1 on the release, else 0.
HRESULT __stdcall CControllerItem::UpdateState(CInputDevice * device) {
	if (this->description.dwSize == 0x5C) {
		if (device != NULL) {
			for (UINT n = 0; n < this->count; n++) {
				DWORD value;
				DWORD range;
				HRESULT hr = device->GetObjectValue(this->description.objects[n], &value, &range);
				if (hr >= 0 && value != 0) {
					if (n == 0) {
						this->raw = value;
						this->rawLimit = range;
					}
					this->reported |= 1 << n;
				}
			}
			return S_OK;
		}
		int scaled;
		if (~(-1 << this->count) == this->reported) {
			int raw = this->raw;
			int range = this->rawLimit;
			if (raw == 0) {
				scaled = 0;
			} else if (raw >= range) {
				scaled = 10000;
			} else if (raw <= -range) {
				scaled = -10000;
			} else {
				scaled = raw * 10000 / range;
			}
		} else {
			scaled = 0;
		}
		if (scaled >= 0) {
			if (scaled <= this->description.deadZone) {
				this->value = 0;
			} else if (scaled >= this->description.limit) {
				this->value = 10000;
			} else {
				this->value = (scaled - this->description.deadZone) * 10000 / (this->description.limit - this->description.deadZone);
			}
		} else {
			int magnitude = abs(scaled);
			if (magnitude <= this->description.deadZone) {
				this->value = 0;
			} else if (magnitude >= this->description.limit) {
				this->value = -10000;
			} else {
				this->value = (this->description.deadZone - magnitude) * 10000 / (this->description.limit - this->description.deadZone);
			}
		}
		int held = this->held;
		if (this->value != 0) {
			if (held >= 0) {
				this->held = held + 1;
			} else {
				this->held = 1;
			}
		} else if (held > 0) {
			this->held = -held;
		} else {
			this->held = 0;
		}
		held = this->held;
		int repeat = this->repeat;
		if (held == 1) {
			if (repeat != 0) {
				this->repeat = -repeat;
			} else {
				this->repeat = 1;
			}
		} else if (repeat > 0) {
			repeat++;
			this->repeat = repeat;
			if (repeat > this->threshold) {
				this->repeat = 0;
			}
		} else {
			this->repeat = 0;
		}
		held = this->held;
		if (held != 0) {
			if (held < 0) {
				this->reported = 0;
				this->signal = -1;
				return S_OK;
			}
			if (held == 1) {
				this->signal = 1;
				this->reported = 0;
				return S_OK;
			}
			int first = this->description.repeatDelay;
			if (held < first) {
				this->signal = 0;
				this->reported = 0;
				return S_OK;
			}
			if (held == first) {
				this->signal = 1;
				this->reported = 0;
				return S_OK;
			}
			BOOL noRepeat = this->description.repeatInterval == 0 || (held - first) % (int)this->description.repeatInterval != 0;
			if (noRepeat) {
				this->signal = 0;
				this->reported = 0;
				return S_OK;
			}
			this->signal = 1;
			this->reported = 0;
			return S_OK;
		}
		this->signal = 0;
		this->reported = 0;
		return S_OK;
	} else {
		return CO_E_NOTINITIALIZED;
	}
}

// Address: 0x00166240
// Status: matching
// Quality: stand-in (the description's size is the number 0x5C where sizeof(ControllerItemDescription) belongs)
// The repeat threshold (0 gives the default, 0x14 frames).
HRESULT __stdcall CControllerItem::SetRepeatThreshold(DWORD threshold) {
	if (this->description.dwSize == 0x5C) {
		if (threshold == 0) {
			threshold = 0x14;
		}
		this->threshold = threshold;
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00166270
// Status: matching
// Quality: stand-in (the description's size is the number 0x5C where sizeof(ControllerItemDescription) belongs)
HRESULT __stdcall CControllerItem::GetRepeatThreshold(DWORD * threshold) {
	if (this->description.dwSize == 0x5C) {
		if (threshold != NULL) {
			*threshold = this->threshold;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001662A0
// Status: matching
// QueryInterface as CDeviceObject's, with this class's interface id.
HRESULT __stdcall CControllerItem::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IControllerItem)) {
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

// Address: 0x00166330
// Status: matching
CControllerItem::CControllerItem(IUnknown * owner)
 : owner(owner), refCnt(1), value(0), held(0), repeat(0), threshold(0x14), signal(0), raw(0), rawLimit(0), reported(0) {
	if (owner != NULL) {
		owner->AddRef();
	}
	memset(&this->description, 0, sizeof(this->description));
	_InterlockedIncrement(&g_inputObjectCount);
}

// Address: 0x001663A0
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it; the destructor's own copy,
// which nothing calls, is left out by the linker.
CControllerItem::~CControllerItem() {
	if (owner != NULL) {
		owner->Release();
		owner = NULL;
	}
	_InterlockedDecrement(&g_inputObjectCount);
}

// Address: 0x001663E0
// Status: matching
// Quality: stand-in (the description's size is the number 0x5C where sizeof(ControllerItemDescription) belongs)
// Makes a copy of the item: a new item with the same description, handed out with a reference.
HRESULT __stdcall CControllerItem::Clone(IUnknown * * out) {
	if (this->description.dwSize == 0x5C) {
		if (out != NULL) {
			CControllerItem * item = new CControllerItem(NULL);
			if (item == NULL) {
				return E_OUTOFMEMORY;
			}
			HRESULT hr = item->SetDescription(&this->description);
			if (hr >= 0) {
				item->AddRef();
				*out = (IUnknown *)item;
			}
			item->Release();
			return hr;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

extern const IID IID_IControllerItem;
