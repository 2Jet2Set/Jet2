/* CInputDevice: a DirectInput device with its controls and force feedback effects */

#include "fold_CInputDevice.h"
#include "DirectInputWrapper.hpp"
#include "InputDeviceClasses.hpp"
#include "CDeviceObject.hpp"

#pragma intrinsic(_InterlockedDecrement, _InterlockedIncrement)

static inline bool SameIID(const IID * a, const IID * b);

// Address: 0x00163240
// Releases native twice. The second is redundant, as in the original.
CInputDevice::~CInputDevice() {
 if (this->native != NULL) this->native->vtbl->Unacquire(this->native);
 RemoveObject(NULL);
 this->unused_0x3B4.clear();
 if (this->tracker != NULL) { this->tracker->Release(); this->tracker = NULL; }
 if (this->native != NULL) { this->native->vtbl->Release(this->native); this->native = NULL; }
 if (this->native != NULL) { this->native->vtbl->Release(this->native); this->native = NULL; }
 if (this->owner != NULL) { this->owner->Release(); this->owner = NULL; }
 _InterlockedDecrement(&g_inputObjectCount);
}

// Address: 0x00162A20
HRESULT __stdcall CInputDevice::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IInputDevice)) {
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

// Address: 0x00161C60
ULONG __stdcall CInputDevice::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		if (this != NULL) {
			this->Destroy(1);
		}
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00161C90
// Buffer size of a device type, in units of its data format: 5 for a mouse, 6 for others
HRESULT __stdcall CInputDevice::GetCooperativeFlags(DWORD devType, DWORD * out) {
	switch ((BYTE)devType) {
	case 0x12:
		*out = 5;
		return S_OK;
	case 0x13:
		*out = 6;
		return S_OK;
	default:
		*out = 6;
		return S_OK;
	}
}

// Address: 0x00161CD0
// Data offset of an axis, from the mouse or joystick table. Keyboards have none.
HRESULT __stdcall CInputDevice::GetAxisOffset(DIDeviceCaps * caps, UINT index, DWORD * out) {
	switch ((BYTE)caps->dwDevType) {
	case 0x12:
		if (index < 3) {
			*out = g_mouseAxisOffsets[index];
			return S_OK;
		}
		break;
	case 0x13:
		return S_FALSE;
	default:
		if (index < 6) {
			*out = g_joystickAxisOffsets[index];
			return S_OK;
		}
		break;
	}
	return E_INVALIDARG;
}

// Address: 0x00161D30
// Copies the capabilities, instance and data format to the caller, each only if the caller's struct size matches ours
HRESULT __stdcall CInputDevice::CopyDeviceInfo(DeviceDescription * out) {
	if (this->native != NULL) {
		if (out != NULL && out->dwSize == sizeof(DeviceDescription)) {
			if (out->caps.dwSize == sizeof(DIDeviceCaps)) {
				out->caps = this->info.caps;
			}
			if (out->instance.dwSize == sizeof(DIDeviceInstance)) {
				out->instance = this->info.instance;
			}
			if (out->format.dwSize == sizeof(DIDataFormat)) {
				out->format = this->info.format;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00161DC0
// Reacquires the device after it was lost: polls it (acquires a keyboard) and, if that fails, unacquires it, sets its
// cooperative level again, acquires and polls once more
HRESULT __stdcall CInputDevice::ReacquireDevice() {
	IDirectInputDevice8 * device = this->native;
	if (device != NULL) {
		HRESULT hr;
		if ((BYTE)this->info.caps.dwDevType == 0x13) {
			hr = device->vtbl->Acquire(device);
			if (hr < 0) {
				this->native->vtbl->Unacquire(this->native);
				this->native->vtbl->SetCooperativeLevel(this->native, this->window, this->cooperativeFlags);
				return this->native->vtbl->Acquire(this->native);
			}
		} else {
			hr = device->vtbl->Poll(device);
			if (hr < 0) {
				this->native->vtbl->Unacquire(this->native);
				this->native->vtbl->SetCooperativeLevel(this->native, this->window, this->cooperativeFlags);
				hr = this->native->vtbl->Acquire(this->native);
				if (hr >= 0) {
					return this->native->vtbl->Poll(this->native);
				}
			}
		}
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00161E70
// Sets the range of an axis, or of all with -1. If that fails for the whole device, sets one axis at a time.
HRESULT __stdcall CInputDevice::SetAxisRange(int axis, int min, int max) {
	HRESULT hr;
	if (this->native != NULL) {
		DIPropRange range;
		if (axis >= 0) {
			DWORD offset;
			hr = GetAxisOffset(&this->info.caps, axis, &offset);
			if (hr == S_OK) {
				memset(&range, 0, sizeof range);
				range.diph.dwSize = sizeof(DIPropRange);
				range.diph.dwHeaderSize = sizeof(DIPropHeader);
				range.diph.dwObj = offset;
				range.diph.dwHow = 1;
				range.lMin = min;
				range.lMax = max;
				hr = this->WriteProperty((const void *)4, &range);
			}
		} else {
			memset(&range, 0, sizeof range);
			range.diph.dwSize = sizeof(DIPropRange);
			range.diph.dwHeaderSize = sizeof(DIPropHeader);
			range.diph.dwObj = 0;
			range.diph.dwHow = 0;
			range.lMin = min;
			range.lMax = max;
			hr = this->WriteProperty((const void *)4, &range);
			if (hr < 0) {
				for (UINT i = 0; i < this->info.caps.dwAxes; i++) {
					this->SetAxisRange(i, min, max);
				}
				hr = S_OK;
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00161F80
// Reads property 3 of the whole device
HRESULT __stdcall CInputDevice::GetGranularity(DWORD * out) {
	HRESULT hr;
	if (this->native != NULL) {
		if (out != NULL) {
			DIPropDword prop;
			prop.diph.dwSize = sizeof(DIPropDword);
			prop.diph.dwHeaderSize = sizeof(DIPropHeader);
			prop.diph.dwObj = 8;
			prop.diph.dwHow = 1;
			hr = this->ReadProperty((const void *)3, &prop);
			if (hr >= 0) {
				*out = prop.dwData;
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00161FF0
HRESULT __stdcall CInputDevice::CreateDeviceEffect(const IID * rguid, const void * effect, IUnknown * * out, IUnknown * outer) {
	if (this->native != NULL) {
		return this->native->vtbl->CreateEffect(this->native, rguid, effect, out, outer);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162AB0
// Creates a supported effect from its description and initializes its wrapper
HRESULT __stdcall CInputDevice::CreateEffectFromDesc(ForceEffectDescription * desc, IUnknown ** out) {
	HRESULT hr;
	if (this->native != NULL) {
		if (desc != NULL && out != NULL) {
			switch (desc->type) {
			case 1: hr = this->CreateRampForce(desc->params[0], desc->params[1], desc->params[2], desc->params[3], out); break;
			case 2: hr = this->CreateConstantForce(desc->params[0], desc->params[1], desc->params[2], out); break;
			case 3: hr = this->CreateSpringEffect(desc->params[0], desc->params[1], desc->params[2], desc->params[3], out); break;
			case 4: hr = this->CreateSawtoothEffect(desc->params[0], desc->params[1], desc->params[2], desc->params[3], desc->params[4], desc->params[5], out); break;
			case 5: hr = this->CreateTriangleEffect(desc->params[0], desc->params[1], desc->params[2], desc->params[3], desc->params[4], desc->params[5], out); break;
			default: *out = NULL; hr = E_NOINTERFACE; break;
			}
			if (hr >= 0) hr = ((DeviceObjectView *)*out)->vtbl->Download(*out);
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00162010
// Creates a ramp force effect (DIRAMPFORCE) with a duration and direction. dwStartDelay is left uninitialized, as in
// the original.
HRESULT __stdcall CInputDevice::CreateRampForce(DWORD duration, DWORD directionX, DWORD start, DWORD end, IUnknown * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DWORD axes[2] = { 0, 4 };
			LONG ramp[2] = { start, end };
			LONG direction[2] = { directionX, 0 };
			DIEffect effect;
			effect.dwSize = sizeof(DIEffect);
			effect.dwFlags = 0x22;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = 10000;
			effect.dwTriggerButton = 0xFFFFFFFF;
			effect.dwTriggerRepeatInterval = 0;
			effect.cAxes = 2;
			effect.rgdwAxes = axes;
			effect.rglDirection = direction;
			effect.lpEnvelope = NULL;
			effect.cbTypeSpecificParams = sizeof ramp;
			effect.lpvTypeSpecificParams = ramp;
			return this->CreateDeviceEffect(&GUID_RampForce, &effect, out, NULL);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001620F0
// Creates a constant force effect (DICONSTANTFORCE)
HRESULT __stdcall CInputDevice::CreateConstantForce(DWORD duration, DWORD directionX, DWORD force, IUnknown * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DWORD axes[2] = { 0, 4 };
			LONG magnitude = force;
			LONG direction[2] = { directionX, 0 };
			DIEffect effect;
			effect.dwSize = sizeof(DIEffect);
			effect.dwFlags = 0x12;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = 10000;
			effect.dwTriggerButton = 0xFFFFFFFF;
			effect.dwTriggerRepeatInterval = 0;
			effect.cAxes = 2;
			effect.rgdwAxes = axes;
			effect.rglDirection = direction;
			effect.lpEnvelope = NULL;
			effect.cbTypeSpecificParams = sizeof magnitude;
			effect.lpvTypeSpecificParams = &magnitude;
			return this->CreateDeviceEffect(&GUID_ConstantForce, &effect, out, NULL);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001621C0
// Creates a spring effect (DICONDITION) on one axis
HRESULT __stdcall CInputDevice::CreateSpringEffect(DWORD duration, DWORD axisOffset, DWORD offset, DWORD coefficient, IUnknown * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DICondition condition = { offset, coefficient, coefficient, 10000, 10000, 0 };
			DWORD axis = axisOffset;
			LONG direction = 0;
			DIEffect effect;
			effect.dwSize = sizeof(DIEffect);
			effect.dwFlags = 0x12;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = 10000;
			effect.dwTriggerButton = 0xFFFFFFFF;
			effect.dwTriggerRepeatInterval = 0;
			effect.cAxes = 1;
			effect.rgdwAxes = &axis;
			effect.rglDirection = &direction;
			effect.lpEnvelope = NULL;
			effect.cbTypeSpecificParams = sizeof condition;
			effect.lpvTypeSpecificParams = &condition;
			return this->CreateDeviceEffect(&GUID_Spring, &effect, out, NULL);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001622A0
// Creates a periodic effect (DIPERIODIC) of the given type with a duration and direction
HRESULT __stdcall CInputDevice::CreatePeriodicEffect(const IID * guid, DWORD duration, DWORD angle, DWORD magnitude, DWORD offset, DWORD phase, DWORD period, IUnknown * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DWORD axes[2] = { 0, 4 };
			DIPeriodic periodic = { magnitude, offset, phase, period };
			LONG direction[2] = { angle, 0 };
			DIEffect effect;
			effect.dwSize = sizeof(DIEffect);
			effect.dwFlags = 0x22;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = 10000;
			effect.dwTriggerButton = 0xFFFFFFFF;
			effect.dwTriggerRepeatInterval = 0;
			effect.cAxes = 2;
			effect.rgdwAxes = axes;
			effect.rglDirection = direction;
			effect.lpEnvelope = NULL;
			effect.cbTypeSpecificParams = sizeof periodic;
			effect.lpvTypeSpecificParams = &periodic;
			return this->CreateDeviceEffect(guid, &effect, out, NULL);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162390
// Creates a periodic effect of one of two types, by a flag
HRESULT __stdcall CInputDevice::CreateSawtoothEffect(DWORD duration, DWORD direction, DWORD magnitude, DWORD offset, BOOL downward, DWORD period, IUnknown * * out) {
	IID guid;
	if (downward) {
		guid = GUID_SawtoothDown;
	} else {
		guid = GUID_SawtoothUp;
	}
	return CreatePeriodicEffect(&guid, duration, direction, magnitude, offset, 0, period, out);
}

// Address: 0x00162420
HRESULT __stdcall CInputDevice::CreateTriangleEffect(DWORD duration, DWORD direction, DWORD magnitude, DWORD offset, DWORD phase, DWORD period, IUnknown * * out) {
	return CreatePeriodicEffect(&GUID_Triangle, duration, direction, magnitude, offset, phase, period, out);
}

// Address: 0x00162460
HRESULT __stdcall CInputDevice::OpenControlPanel() {
	if (this->native != NULL) {
		return this->native->vtbl->RunControlPanel(this->native, this->window, 0);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162490
HRESULT __stdcall CInputDevice::GetTrackerInfo(TrackerInfo * info) {
	if (this->tracker != NULL) {
		return this->tracker->GetTrackerInfo(info);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001624B0
// Sets the cooperative level. If the device refuses, unacquires it, sets the level again and acquires it.
HRESULT __stdcall CInputDevice::ApplyCooperativeLevel(DWORD hwnd, DWORD flags) {
	IDirectInputDevice8 * device = this->native;
	if (device != NULL) {
		this->window = hwnd;
		this->cooperativeFlags = flags;
		HRESULT hr = device->vtbl->SetCooperativeLevel(device, hwnd, flags);
		if (hr < 0) {
			hr = this->native->vtbl->Unacquire(this->native);
			if (hr >= 0) {
				this->native->vtbl->SetCooperativeLevel(this->native, this->window, flags);
				hr = this->native->vtbl->Acquire(this->native);
			}
		}
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162520
// Sets a property. If the device refuses, unacquires it, sets the property again and acquires it.
HRESULT __stdcall CInputDevice::WriteProperty(const void * rguidProp, const void * header) {
	HRESULT hr;
	if (this->native != NULL) {
		hr = this->native->vtbl->SetProperty(this->native, rguidProp, header);
		if (hr < 0) {
			this->native->vtbl->Unacquire(this->native);
			hr = this->native->vtbl->SetProperty(this->native, rguidProp, header);
			this->native->vtbl->Acquire(this->native);
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00162580
HRESULT __stdcall CInputDevice::ReadProperty(const void * rguidProp, void * header) {
	if (this->native != NULL) {
		return this->native->vtbl->GetProperty(this->native, rguidProp, header);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001625A0
// Value and range of a keyboard key (object 1 to 255). Pressed is 0x80 of 0x80.
HRESULT __stdcall CInputDevice::GetKeyValue(int object, DWORD * value, DWORD * range) {
	DWORD v = 0;
	DWORD r = 0;
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	if (object > 0 && object < 0x100) {
		if (this->state.keys[object] != 0) {
			v = 0x80;
			r = 0x80;
			hr = S_OK;
		}
	}
	if (value != NULL) {
		*value = v;
	}
	if (range != NULL) {
		*range = r;
	}
	return hr;
}

// Address: 0x001625F0
// Value and range of a mouse object: buttons 0x201 to 0x204 (0x80 of 0x80), axes 0x205 to 0x207 (of 10000) and analog
// buttons 0x208 to 0x20B (of 0xFF)
HRESULT __stdcall CInputDevice::GetMouseValue(int object, DWORD * value, DWORD * range) {
	DWORD v = 0;
	DWORD r = 0;
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	DIDeviceCaps * caps = &this->info.caps;
	if (object != 0) {
		if (object >= 0x201 && object <= 0x204) {
			UINT index = object - 0x201;
			if (index < caps->dwButtons) {
				BYTE button = this->state.mouse.buttons[index];
				if (button != 0) {
					v = 0x80;
					r = 0x80;
					hr = S_OK;
				}
			}
		} else if (object >= 0x205 && object <= 0x207) {
			UINT index = object - 0x205;
			if (index < caps->dwAxes) {
				v = this->state.mouse.axes[index];
				r = 10000;
				hr = S_OK;
			}
		} else if (object >= 0x208 && object <= 0x20B) {
			UINT index = object - 0x208;
			if (index < caps->dwButtons) {
				BYTE button = this->state.mouse.buttons[index];
				if (button != 0) {
					v = button;
					r = 0xFF;
					hr = S_OK;
				}
			}
		}
	}
	if (value != NULL) {
		*value = v;
	}
	if (range != NULL) {
		*range = r;
	}
	return hr;
}

// Address: 0x001626C0
// Value and range of a joystick object:
//     0x101-0x120  buttons (0x80 of 0x80)
//     0x121-0x126  axes, 0x127-0x128 sliders (of 10000)
//     0x129-0x12C  hats (angle, of 36000)
//     0x12D-0x14C  analog buttons (of 0xFF)
//     0x14D-0x158  the two directions of each axis (distance from the centre, of 10000)
//     0x159-0x168  the four directions of each hat (0x80 of 0x80 within 4500 of it)
//     0x169-0x16C  the two directions of each slider (distance from the centre, of 10000)
HRESULT __stdcall CInputDevice::GetJoystickValue(int object, DWORD * value, DWORD * range) {
	DWORD v = 0;
	DWORD r = 0;
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	DIDeviceCaps * caps = &this->info.caps;
	if (object != 0) {
		if (object >= 0x101 && object <= 0x120) {
			UINT index = object - 0x101;
			if (index < caps->dwButtons) {
				BYTE button = this->state.joystick.buttons[index];
				if (button != 0) {
					v = 0x80;
					r = 0x80;
					hr = S_OK;
				}
			}
		} else if (object >= 0x121 && object <= 0x126) {
			UINT index = object - 0x121;
			if (index < caps->dwAxes) {
				v = this->state.joystick.axes[index];
				r = 10000;
				hr = S_OK;
			}
		} else if (object >= 0x127 && object <= 0x128) {
			UINT index = object - 0x127;
			if (index < 2) {
				v = this->state.joystick.sliders[index];
				r = 10000;
				hr = S_OK;
			}
		} else if (object >= 0x129 && object <= 0x12C) {
			UINT index = object - 0x129;
			if (index < caps->dwPOVs && (WORD)this->state.joystick.pov[index] != 0xFFFF) {
				v = this->state.joystick.pov[index];
				r = 36000;
				hr = S_OK;
			}
		} else if (object >= 0x12D && object <= 0x14C) {
			UINT index = object - 0x12D;
			if (index < caps->dwButtons) {
				BYTE button = this->state.joystick.buttons[index];
				if (button != 0) {
					v = button;
					r = 0xFF;
					hr = S_OK;
				}
			}
		} else {
			BOOL half = FALSE;
			BOOL hat = FALSE;
			int index;
			int part;
			int position;
			if (object >= 0x14D && object <= 0x158) {
				index = (object - 0x14D) / 2;
				part = (object - 1) & 1;
				if ((UINT)index < caps->dwAxes) {
					position = this->state.joystick.axes[index];
					half = TRUE;
				}
			} else if (object >= 0x159 && object <= 0x168) {
				index = (object - 0x159) / 4;
				part = (object - 1) & 3;
				if ((UINT)index < caps->dwPOVs) {
					hat = TRUE;
				}
			} else if (object >= 0x169 && object <= 0x16C) {
				index = (object - 0x169) / 2;
				part = (object - 1) & 1;
				if (index < 2) {
					position = this->state.joystick.sliders[index];
					half = TRUE;
				}
			}
			if (hat) {
				int angle = (WORD)this->state.joystick.pov[index];
				if (angle >= part * 9000 - 4500 && angle <= part * 9000 + 4500) {
					v = 0x80;
					r = 0x80;
					hr = S_OK;
				}
			}
			if (half) {
				if ((part != 0 && position > 0) || (part == 0 && position < 0)) {
					v = abs(position);
					r = 10000;
					hr = S_OK;
				}
			}
		}
	}
	if (value != NULL) {
		*value = v;
	}
	if (range != NULL) {
		*range = r;
	}
	return hr;
}

// Address: 0x00162900
// Value and range of an object, by device type
HRESULT __stdcall CInputDevice::GetObjectValue(int object, DWORD * value, DWORD * range) {
	if (this->native != NULL) {
		if (object > 0) {
			switch ((BYTE)this->info.caps.dwDevType) {
			case 0x12:
				return GetMouseValue(object, value, range);
			case 0x13:
				return GetKeyValue(object, value, range);
			default:
				return GetJoystickValue(object, value, range);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162960
HRESULT __stdcall CInputDevice::GetDeviceCaps(DWORD * devType, DIDeviceCaps * caps) {
	if (devType != NULL) {
		*devType = this->info.instance.dwDevType;
	}
	if (caps != NULL) {
		*caps = this->info.caps;
	}
	return S_OK;
}

// Address: 0x00162990
HRESULT __stdcall CInputDevice::GetDataFormat(DIDataFormat * format) {
	if (format != NULL) {
		*format = this->info.format;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x001629C0
HRESULT __stdcall CInputDevice::SetDoublePressTime(DWORD doublePressTime) {
	if (this->tracker != NULL) {
		return this->tracker->SetDoublePressTime(doublePressTime);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001629E0
HRESULT __stdcall CInputDevice::GetDoublePressTime(DWORD * out) {
	if (this->tracker != NULL) {
		return this->tracker->GetDoublePressTime(out);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162BC0
// Passes each object its raw and mapped values
HRESULT __stdcall CInputDevice::PassStateToObjects() {
 TrackerInfo data;
 HRESULT hr = this->tracker->GetTrackerInfo(&data);
 if (hr >= 0) {
  BYTE * values = data.state;
  DWORD mapping = (DWORD)data.held;
  for (std::vector<DeviceObjectView *>::iterator it = this->objects.begin(); it != this->objects.end(); ++it) {
   DeviceObjectView * object = *it;
   if (object != NULL && object->offset != -1) {
    int offset = object->offset;
    DWORD entry = this->stateMapping.offsets[offset];
    DWORD value, mapped;
    if ((object->type & 0xC) != 0) {
     mapped = *(DWORD *)(entry + mapping);
     value = values[offset];
    } else {
     mapped = *(DWORD *)(entry + mapping);
     value = *(DWORD *)(values + offset);
    }
    object->vtbl->SetState((IUnknown *)object, value, mapped);
   }
  }
 }
 return hr;
}
// Address: 0x00162C60
// Reads the device, retrying once after setting the cooperative level again, then updates the wrappers
HRESULT __stdcall CInputDevice::ReadDeviceState() {
 if (this->native != NULL) {
  DeviceState * state = &this->state;
  HRESULT hr = this->native->vtbl->GetDeviceState(this->native, this->info.format.dwDataSize, state);
  if (hr < 0) {
   this->native->vtbl->Unacquire(this->native);
   hr = this->native->vtbl->SetCooperativeLevel(this->native, this->window, this->cooperativeFlags);
   this->native->vtbl->Acquire(this->native);
   if (hr >= 0) hr = this->native->vtbl->GetDeviceState(this->native, this->info.format.dwDataSize, state);
   else this->native->vtbl->Unacquire(this->native);
  }
  if (hr >= 0) {
   hr = this->tracker->UpdateState(state);
   if (hr >= 0) PassStateToObjects();
  }
  return hr;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x00162D10
// Returns the effect wrapper at index with a reference added. Empty slots are valid.
HRESULT __stdcall CInputDevice::GetEffect(int index, IUnknown ** out) {
 if (this->native != NULL) {
  if (out != NULL && index < (int)this->effects.size()) {
   IUnknown * object = this->effects[index];
   if (object != NULL) object->AddRef();
   *out = object;
   return S_OK;
  }
  return E_INVALIDARG;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x00162D80
// Looks up a control by index, object type, usage or the wrapper's controller code. Mouse codes are checked against
// 0x201 to 0x2FF but mapped from 0x101, an inconsistency of the original.
HRESULT __stdcall CInputDevice::FindObject(UINT id, DWORD how, IUnknown ** out) {
 if (this->native != NULL) {
  if (out != NULL) {
   DeviceObjectView * object;
   std::vector<DeviceObjectView *>::iterator it;
   switch (how) {
   case 2: {
    it = this->objects.begin();
    std::vector<DeviceObjectView *>::iterator last = this->objects.end();
    for (; it != last; ++it) {
     object = *it;
     if (object != NULL && object->usage == id) goto found;
    }
    break;
   }
   case 1: {
    it = this->objects.begin();
    std::vector<DeviceObjectView *>::iterator last = this->objects.end();
    for (; it != last; ++it) {
     object = *it;
     if (object != NULL && ((BYTE)object->type & (BYTE)id) && (WORD)(object->type >> 8) == (WORD)(id >> 8)) goto found;
    }
    break;
   }
   case 0:
    if (id >= this->objects.size()) break;
    object = this->objects[id];
   found:
    if (object != NULL) {
     object->vtbl->AddRef((IUnknown *)object);
     *out = (IUnknown *)object;
     return S_OK;
    }
    break;
   case 3:
    switch ((BYTE)this->info.caps.dwDevType) {
    default: {
     int mask;
     int index = id;
     if (id <= 0x100) break;
     if (id >= 0x200) break;
     if (id >= 0x101 && id <= 0x120) { mask = 0xC; index -= 0x101; }
     else if (id >= 0x121 && id <= 0x126) { mask = 3; index -= 0x121; }
     else if (id >= 0x127 && id <= 0x128) { mask = 3; index -= 0x125; }
     else if (id >= 0x129 && id <= 0x12C) { index -= 0x129; mask = 0x10; }
     else if (id >= 0x12D && id <= 0x14C) { mask = 0xC; index -= 0x12D; }
     else if (id >= 0x14D && id <= 0x158) { mask = 3; index = (UINT)(index - 0x14D) >> 1; }
     else {
      if (id < 0x159) break;
      if (id > 0x168) break;
      index = (UINT)(index - 0x159) >> 2;
      mask = 0x10;
     }
     it = this->objects.begin();
     std::vector<DeviceObjectView *>::iterator last = this->objects.end();
     for (; it != last; ++it) {
      object = *it;
      if (object != NULL && ((BYTE)object->type & mask) && (WORD)(object->type >> 8) == (UINT)index) goto found;
     }
     break;
    }
    case 0x13: {
     if (id <= 0) break;
     if (id >= 0x100) break;
     it = this->objects.begin();
     std::vector<DeviceObjectView *>::iterator last = this->objects.end();
     for (; it != last; ++it) {
      object = *it;
      if (object != NULL && (WORD)(object->type >> 8) == id) goto found;
     }
     break;
    }
    case 0x12: {
     int mask;
     UINT index;
     if (id <= 0x200) break;
     if (id >= 0x300) break;
     if (id >= 0x101 && id <= 0x104) { index = id - 0x101; mask = 0xC; }
     else if (id >= 0x121 && id <= 0x123) { mask = 3; index = id - 0x121; }
     else {
      if (id < 0x12D) break;
      if (id > 0x130) break;
      index = id - 0x12D;
      mask = 0xC;
     }
     it = this->objects.begin();
     std::vector<DeviceObjectView *>::iterator last = this->objects.end();
     for (; it != last; ++it) {
      object = *it;
      if (object != NULL && ((BYTE)object->type & mask) && (WORD)(object->type >> 8) == index) goto found;
     }
     break;
    }
    }
    break;
   }
  }
  return E_INVALIDARG;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x001630C0
// Releases a matching effect, or all of them and their storage for NULL
HRESULT __stdcall CInputDevice::RemoveEffect(IUnknown * object) {
 HRESULT hr;
 if (object != NULL) {
  hr = DIERR_OBJECTNOTFOUND;
  std::vector<IUnknown *>::iterator it = this->effects.begin();
  std::vector<IUnknown *>::iterator last = this->effects.end();
  for (; it != last; ++it) {
   if (*it == object) {
    IUnknown * value = *it;
    if (value != NULL) { value->Release(); *it = 0; }
    hr = S_OK;
    break;
   }
  }
 } else {
  for (std::vector<IUnknown *>::iterator it = this->effects.begin(); it != this->effects.end(); ++it) {
   IUnknown * value = *it;
   if (value != NULL) { value->Release(); *it = 0; }
  }
  this->effects.clear();
  hr = S_OK;
 }
 return hr;
}

// Address: 0x00163180
// Releases a matching object, or all of them and their storage for NULL
HRESULT __stdcall CInputDevice::RemoveObject(DeviceObjectView * object) {
 HRESULT hr;
 if (object != NULL) {
  hr = DIERR_OBJECTNOTFOUND;
  std::vector<DeviceObjectView *>::iterator it = this->objects.begin();
  std::vector<DeviceObjectView *>::iterator last = this->objects.end();
  for (; it != last; ++it) {
   if (*it == object) {
    IUnknown * value = (IUnknown *)*it;
    if (value != NULL) { value->Release(); *it = 0; }
    hr = S_OK;
    break;
   }
  }
 } else {
  for (std::vector<DeviceObjectView *>::iterator it = this->objects.begin(); it != this->objects.end(); ++it) {
   IUnknown * value = (IUnknown *)*it;
   if (value != NULL) { value->Release(); *it = 0; }
  }
  this->objects.clear();
  hr = S_OK;
 }
 return hr;
}

// Address: 0x00163410
CInputDevice * CInputDevice::Destroy(BYTE flags) {
 this->~CInputDevice();
 if (flags & 1) operator delete(this);
 return this;
}

// Address: 0x001636D0
CInputDevice::CInputDevice(IUnknown * owner)
 : owner(owner), refCnt(1), manager(0), window(0), tracker(NULL), native(NULL), cooperativeFlags(0) {
 if (this->owner != NULL) this->owner->AddRef();
 memset(&this->info, 0, sizeof(this->info));
 memset(&this->state, 0, sizeof(this->state));
 _InterlockedIncrement(&g_inputObjectCount);
}

// Address: 0x00163820
// Enumeration callback: creates a wrapper for the device object and keeps it on success
BOOL __stdcall AddDeviceObject(const DIDeviceObjectInstance * object, CInputDevice * device) {
 HRESULT hr;
 CDeviceObject * wrapper = new CDeviceObject(NULL);
 DeviceObjectView * kept = (DeviceObjectView *)wrapper;
 if (wrapper == NULL) hr = E_OUTOFMEMORY;
 else {
  hr = wrapper->SetDescription(object);
  if (hr >= 0) device->objects.push_back(kept);
  else wrapper->Release();
 }
 return hr >= 0;
}

// Address: 0x001638D0
// Initializes the native device and its controls. Errors after AddRef release native.
HRESULT __stdcall CInputDevice::Initialize(DWORD manager, DWORD window, IDirectInputDevice8 * device) {
 if (this->manager != 0) return CO_E_ALREADYINITIALIZED;
 DIDeviceInstance * instance = &this->info.instance;
 this->manager = manager;
 this->window = window;
 memset(instance, 0, sizeof(*instance));
 instance->dwSize = sizeof(*instance);
 HRESULT hr = device->vtbl->GetDeviceInfo(device, instance);
 if (hr >= 0) {
  memset(&this->info.caps, 0, sizeof(this->info.caps));
  this->info.caps.dwSize = sizeof(this->info.caps);
  hr = device->vtbl->GetCapabilities(device, &this->info.caps);
  if (hr < 0) return hr;
  device->vtbl->AddRef(device);
  this->native = device;
  this->info.format = g_joystickDataFormat;
  this->stateMapping = g_joystickStateMapping;
  hr = device->vtbl->SetDataFormat(device, &this->info.format);
  if (hr >= 0) {
   hr = GetCooperativeFlags(this->info.caps.dwDevType, &this->cooperativeFlags);
   if (hr >= 0) {
    hr = device->vtbl->SetCooperativeLevel(device, this->window, this->cooperativeFlags);
    if (hr >= 0) {
     this->SetAxisRange(-1, -10000, 10000);
     DIPropDword property;
     memset(&property, 0, sizeof(property));
     property.diph.dwSize = sizeof(property);
     property.diph.dwHeaderSize = sizeof(property.diph);
     property.diph.dwHow = 0;
     property.diph.dwObj = 0;
     property.dwData = 0;   // 2500 (a quarter) on the Xbox, the host has its own dead zone (StickDeadZone, host/input.cpp)
     device->vtbl->SetProperty(device, (const void *)5, &property);
     device->vtbl->EnumObjects(device, (LPDIENUMDEVICEOBJECTSCALLBACK)AddDeviceObject, this, 0);
     hr = device->vtbl->Acquire(device);
     if (hr >= 0) {
      this->tracker = new CInputTracker(NULL);
      if (this->tracker == NULL) hr = E_OUTOFMEMORY;
      else {
       hr = this->tracker->AttachDevice(this);
       if (hr >= 0) return hr;
       if (this->tracker != NULL) { this->tracker->Release(); this->tracker = NULL; }
      }
     }
    }
   }
  }
  if (this->native != NULL) { this->native->vtbl->Release(this->native); this->native = NULL; }
  return hr;
 }
 return hr;
}

// Address: 0x00163B00
// Adds an effect slot, with a reference if not NULL
HRESULT __stdcall CInputDevice::AddEffect(IUnknown * object) {
 if (this->native != NULL) {
  if (object != NULL) object->AddRef();
  this->effects.push_back(object);
  return S_OK;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x00163B40
HRESULT __stdcall CInputDevice::AddObject(DeviceObjectView * object) {
 if (this->native != NULL) {
  if (object != NULL) {
   object->vtbl->AddRef((IUnknown *)object);
   this->objects.push_back(object);
   return S_OK;
  }
  return E_INVALIDARG;
 }
 return CO_E_NOTINITIALIZED;
}

static inline bool SameIID(const IID * a, const IID * b) {
	return a == b ? true : !memcmp(a, b, sizeof(IID));
}

extern const IID IID_IInputDevice;

extern const IID GUID_Spring;

extern const IID GUID_SawtoothDown;

extern const IID GUID_SawtoothUp;

extern const IID GUID_Triangle;

extern const IID GUID_RampForce;

extern const IID GUID_ConstantForce;

extern DWORD g_mouseAxisOffsets[3];

extern DWORD g_joystickAxisOffsets[6];

extern const DIDataFormat g_joystickDataFormat;

// Address: 0x0022EA74
DWORD g_mouseAxisOffsets[3] = { 0, 4, 8 };

// Address: 0x0022EA80
DWORD g_joystickAxisOffsets[6] = { 0, 4, 8, 12, 16, 20 };

