/* CInputDevice: a DirectInput device with its controls and force feedback effects */

#include "stdafx_input.h"
#include "fold_CInputDevice.h"
#include "DirectInputWrapper.hpp"
#include "InputDeviceClasses.hpp"
#include "CDeviceObject.hpp"

#pragma intrinsic(_InterlockedDecrement, _InterlockedIncrement)

// Address: 0x001636D0
CInputDevice::CInputDevice(IUnknown * owner)
	: owner(owner), refCnt(1), manager(0), window(0), tracker(NULL), native(NULL), cooperativeFlags(0) {
	if (this->owner != NULL) this->owner->AddRef();
	memset(&this->info, 0, sizeof(this->info));
	memset(&this->state, 0, sizeof(this->state));
	_InterlockedIncrement(&g_inputObjectCount);
}

// Address: 0x00163240
// Releases native twice. The second is redundant, as in the original.
CInputDevice::~CInputDevice() {
	if (this->native != NULL) this->native->Unacquire();
	RemoveObject(NULL);
	this->unused_0x3B4.clear();
	if (this->tracker != NULL) { this->tracker->Release(); this->tracker = NULL; }
	if (this->native != NULL) { this->native->Release(); this->native = NULL; }
	if (this->native != NULL) { this->native->Release(); this->native = NULL; }
	if (this->owner != NULL) { this->owner->Release(); this->owner = NULL; }
	_InterlockedDecrement(&g_inputObjectCount);
}

// Address: 0x00162A20
HRESULT __stdcall CInputDevice::QueryInterface(REFIID riid, void * * ppvObject) {
	HRESULT hr;
	if (IsSameIID(riid, IID_IUnknown) || IsSameIID(riid, IID_IInputDevice)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->owner != NULL) {
		hr = this->owner->QueryInterface(riid, ppvObject);
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x00161C60
ULONG __stdcall CInputDevice::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00161C90
// Buffer size of a device type, in units of its data format: 5 for a mouse, 6 for others
HRESULT __stdcall CInputDevice::GetCooperativeFlags(DWORD devType, DWORD * out) {
	switch (GET_DIDEVICE_TYPE(devType)) {
	case DI8DEVTYPE_MOUSE:
		*out = DISCL_FOREGROUND | DISCL_EXCLUSIVE;
		return S_OK;
	case DI8DEVTYPE_KEYBOARD:
		*out = DISCL_FOREGROUND | DISCL_NONEXCLUSIVE;
		return S_OK;
	default:
		*out = DISCL_FOREGROUND | DISCL_NONEXCLUSIVE;
		return S_OK;
	}
}

// Address: 0x00161CD0
// Data offset of an axis, from the mouse or joystick table. Keyboards have none.
HRESULT __stdcall CInputDevice::GetAxisOffset(DIDEVCAPS * caps, UINT index, DWORD * out) {
	switch (GET_DIDEVICE_TYPE(caps->dwDevType)) {
	case DI8DEVTYPE_MOUSE:
		if (index < 3) {
			*out = g_mouseAxisOffsets[index];
			return S_OK;
		}
		break;
	case DI8DEVTYPE_KEYBOARD:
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
			if (out->caps.dwSize == sizeof(DIDEVCAPS)) {
				out->caps = this->info.caps;
			}
			if (out->instance.dwSize == sizeof(DIDEVICEINSTANCE)) {
				out->instance = this->info.instance;
			}
			if (out->format.dwSize == sizeof(DIDATAFORMAT)) {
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
		if (GET_DIDEVICE_TYPE(this->info.caps.dwDevType) == DI8DEVTYPE_KEYBOARD) {
			hr = device->Acquire();
			if (hr < 0) {
				this->native->Unacquire();
				this->native->SetCooperativeLevel(this->window, this->cooperativeFlags);
				return this->native->Acquire();
			}
		} else {
			hr = device->Poll();
			if (hr < 0) {
				this->native->Unacquire();
				this->native->SetCooperativeLevel(this->window, this->cooperativeFlags);
				hr = this->native->Acquire();
				if (hr >= 0) {
					return this->native->Poll();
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
		DIPROPRANGE range;
		if (axis >= 0) {
			DWORD offset;
			hr = GetAxisOffset(&this->info.caps, axis, &offset);
			if (hr == S_OK) {
				memset(&range, 0, sizeof range);
				range.diph.dwSize = sizeof(DIPROPRANGE);
				range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
				range.diph.dwObj = offset;
				range.diph.dwHow = DIPH_BYOFFSET;
				range.lMin = min;
				range.lMax = max;
				hr = this->WriteProperty(DIPROP_RANGE, &range.diph);
			}
		} else {
			memset(&range, 0, sizeof range);
			range.diph.dwSize = sizeof(DIPROPRANGE);
			range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
			range.diph.dwObj = 0;
			range.diph.dwHow = DIPH_DEVICE;
			range.lMin = min;
			range.lMax = max;
			hr = this->WriteProperty(DIPROP_RANGE, &range.diph);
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
			DIPROPDWORD prop;
			prop.diph.dwSize = sizeof(DIPROPDWORD);
			prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
			prop.diph.dwObj = DIMOFS_Z;
			prop.diph.dwHow = DIPH_BYOFFSET;
			hr = this->ReadProperty(DIPROP_GRANULARITY, &prop.diph);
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
HRESULT __stdcall CInputDevice::CreateDeviceEffect(REFGUID rguid, const DIEFFECT * effect, IDirectInputEffect * * out,
		IUnknown * outer) {
	if (this->native != NULL) {
		return this->native->CreateEffect(rguid, effect, out, outer);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162AB0
// Creates a supported effect from its description and initializes its wrapper
HRESULT __stdcall CInputDevice::CreateEffectFromDesc(ForceEffectDescription * desc, IDirectInputEffect * * out) {
	HRESULT hr;
	if (this->native != NULL) {
		if (desc != NULL && out != NULL) {
			switch (desc->type) {
			case FORCE_EFFECT_RAMP:
				hr = this->CreateRampForce(desc->params[0], desc->params[1], desc->params[2], desc->params[3], out);
				break;
			case FORCE_EFFECT_CONSTANT:
				hr = this->CreateConstantForce(desc->params[0], desc->params[1], desc->params[2], out);
				break;
			case FORCE_EFFECT_SPRING:
				hr = this->CreateSpringEffect(desc->params[0], desc->params[1], desc->params[2], desc->params[3], out);
				break;
			case FORCE_EFFECT_SAWTOOTH:
				hr = this->CreateSawtoothEffect(desc->params[0], desc->params[1], desc->params[2], desc->params[3],
						desc->params[4], desc->params[5], out);
				break;
			case FORCE_EFFECT_TRIANGLE:
				hr = this->CreateTriangleEffect(desc->params[0], desc->params[1], desc->params[2], desc->params[3],
						desc->params[4], desc->params[5], out);
				break;
			default: *out = NULL; hr = E_NOINTERFACE; break;
			}
			if (hr >= 0) hr = (*out)->Download();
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
HRESULT __stdcall CInputDevice::CreateRampForce(DWORD duration, DWORD directionX, DWORD start, DWORD end, IDirectInputEffect * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DWORD axes[2] = { DIJOFS_X, DIJOFS_Y };
			DIRAMPFORCE ramp = { start, end };
			LONG direction[2] = { directionX, 0 };
			DIEFFECT effect;
			effect.dwSize = sizeof(DIEFFECT);
			effect.dwFlags = DIEFF_POLAR | DIEFF_OBJECTOFFSETS;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = DI_FFNOMINALMAX;
			effect.dwTriggerButton = DIEB_NOTRIGGER;
			effect.dwTriggerRepeatInterval = 0;
			effect.cAxes = 2;
			effect.rgdwAxes = axes;
			effect.rglDirection = direction;
			effect.lpEnvelope = NULL;
			effect.cbTypeSpecificParams = sizeof ramp;
			effect.lpvTypeSpecificParams = &ramp;
			return this->CreateDeviceEffect(GUID_RampForce, &effect, out, NULL);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001620F0
// Creates a constant force effect (DICONSTANTFORCE)
HRESULT __stdcall CInputDevice::CreateConstantForce(DWORD duration, DWORD directionX, DWORD force, IDirectInputEffect * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DWORD axes[2] = { DIJOFS_X, DIJOFS_Y };
			DICONSTANTFORCE magnitude = { force };
			LONG direction[2] = { directionX, 0 };
			DIEFFECT effect;
			effect.dwSize = sizeof(DIEFFECT);
			effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = DI_FFNOMINALMAX;
			effect.dwTriggerButton = DIEB_NOTRIGGER;
			effect.dwTriggerRepeatInterval = 0;
			effect.cAxes = 2;
			effect.rgdwAxes = axes;
			effect.rglDirection = direction;
			effect.lpEnvelope = NULL;
			effect.cbTypeSpecificParams = sizeof magnitude;
			effect.lpvTypeSpecificParams = &magnitude;
			return this->CreateDeviceEffect(GUID_ConstantForce, &effect, out, NULL);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001621C0
// Creates a spring effect (DICONDITION) on one axis
HRESULT __stdcall CInputDevice::CreateSpringEffect(DWORD duration, DWORD axisOffset, DWORD offset, DWORD coefficient, IDirectInputEffect * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DICONDITION condition = { offset, coefficient, coefficient, 10000, 10000, 0 };
			DWORD axis = axisOffset;
			LONG direction = 0;
			DIEFFECT effect;
			effect.dwSize = sizeof(DIEFFECT);
			effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = DI_FFNOMINALMAX;
			effect.dwTriggerButton = DIEB_NOTRIGGER;
			effect.dwTriggerRepeatInterval = 0;
			effect.cAxes = 1;
			effect.rgdwAxes = &axis;
			effect.rglDirection = &direction;
			effect.lpEnvelope = NULL;
			effect.cbTypeSpecificParams = sizeof condition;
			effect.lpvTypeSpecificParams = &condition;
			return this->CreateDeviceEffect(GUID_Spring, &effect, out, NULL);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001622A0
// The effect guid names: a force that repeats every period, angle its direction.
HRESULT __stdcall CInputDevice::CreatePeriodicEffect(REFGUID guid, DWORD duration, DWORD angle, DWORD magnitude,
		DWORD offset, DWORD phase, DWORD period, IDirectInputEffect * * out) {
	if (this->native != NULL) {
		if (out != NULL) {
			DWORD axes[2] = { DIJOFS_X, DIJOFS_Y };
			DIPERIODIC periodic = { magnitude, offset, phase, period };
			LONG direction[2] = { angle, 0 };
			DIEFFECT effect;
			effect.dwSize = sizeof(DIEFFECT);
			effect.dwFlags = DIEFF_POLAR | DIEFF_OBJECTOFFSETS;
			effect.dwDuration = duration;
			effect.dwSamplePeriod = 10000;
			effect.dwGain = DI_FFNOMINALMAX;
			effect.dwTriggerButton = DIEB_NOTRIGGER;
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
HRESULT __stdcall CInputDevice::CreateSawtoothEffect(DWORD duration, DWORD direction, DWORD magnitude, DWORD offset, BOOL downward, DWORD period, IDirectInputEffect * * out) {
	IID guid;
	if (downward) {
		guid = GUID_SawtoothDown;
	} else {
		guid = GUID_SawtoothUp;
	}
	return CreatePeriodicEffect(guid, duration, direction, magnitude, offset, 0, period, out);
}

// Address: 0x00162420
HRESULT __stdcall CInputDevice::CreateTriangleEffect(DWORD duration, DWORD direction, DWORD magnitude, DWORD offset,
		DWORD phase, DWORD period, IDirectInputEffect * * out) {
	return CreatePeriodicEffect(GUID_Triangle, duration, direction, magnitude, offset, phase, period, out);
}

// Address: 0x00162460
HRESULT __stdcall CInputDevice::OpenControlPanel() {
	if (this->native != NULL) {
		return this->native->RunControlPanel(this->window, 0);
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
		HRESULT hr = device->SetCooperativeLevel(hwnd, flags);
		if (hr < 0) {
			hr = this->native->Unacquire();
			if (hr >= 0) {
				this->native->SetCooperativeLevel(this->window, flags);
				hr = this->native->Acquire();
			}
		}
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00162520
// When the device refuses the property it is set once more with the device unacquired.
HRESULT __stdcall CInputDevice::WriteProperty(REFGUID rguidProp, const DIPROPHEADER * header) {
	HRESULT hr;
	if (this->native != NULL) {
		hr = this->native->SetProperty(rguidProp, header);
		if (hr < 0) {
			this->native->Unacquire();
			hr = this->native->SetProperty(rguidProp, header);
			this->native->Acquire();
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00162580
HRESULT __stdcall CInputDevice::ReadProperty(REFGUID rguidProp, DIPROPHEADER * header) {
	if (this->native != NULL) {
		return this->native->GetProperty(rguidProp, header);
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
	DIDEVCAPS * caps = &this->info.caps;
	if (object != 0) {
		if (object >= INPUT_MOUSE_BUTTON && object <= INPUT_MOUSE_BUTTON + 3) {
			UINT index = object - INPUT_MOUSE_BUTTON;
			if (index < caps->dwButtons) {
				BYTE button = this->state.mouse.rgbButtons[index];
				if (button != 0) {
					v = 0x80;
					r = 0x80;
					hr = S_OK;
				}
			}
		} else if (object >= INPUT_MOUSE_AXIS && object <= INPUT_MOUSE_AXIS + 2) {
			UINT index = object - INPUT_MOUSE_AXIS;
			if (index < caps->dwAxes) {
				v = (&this->state.mouse.lX)[index];
				r = 10000;
				hr = S_OK;
			}
		} else if (object >= INPUT_MOUSE_ANALOG_BUTTON && object <= INPUT_MOUSE_ANALOG_BUTTON + 3) {
			UINT index = object - INPUT_MOUSE_ANALOG_BUTTON;
			if (index < caps->dwButtons) {
				BYTE button = this->state.mouse.rgbButtons[index];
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
	DIDEVCAPS * caps = &this->info.caps;
	if (object != 0) {
		if (object >= INPUT_JOY_BUTTON && object <= INPUT_JOY_BUTTON + 31) {
			UINT index = object - INPUT_JOY_BUTTON;
			if (index < caps->dwButtons) {
				BYTE button = this->state.joystick.rgbButtons[index];
				if (button != 0) {
					v = 0x80;
					r = 0x80;
					hr = S_OK;
				}
			}
		} else if (object >= INPUT_JOY_AXIS && object <= INPUT_JOY_AXIS + 5) {
			UINT index = object - INPUT_JOY_AXIS;
			if (index < caps->dwAxes) {
				v = (&this->state.joystick.lX)[index];
				r = 10000;
				hr = S_OK;
			}
		} else if (object >= INPUT_JOY_SLIDER && object <= INPUT_JOY_SLIDER + 1) {
			UINT index = object - INPUT_JOY_SLIDER;
			if (index < 2) {
				v = this->state.joystick.rglSlider[index];
				r = 10000;
				hr = S_OK;
			}
		} else if (object >= INPUT_JOY_POV && object <= INPUT_JOY_POV + 3) {
			UINT index = object - INPUT_JOY_POV;
			if (index < caps->dwPOVs && LOWORD(this->state.joystick.rgdwPOV[index]) != 0xFFFF) {
				v = this->state.joystick.rgdwPOV[index];
				r = 360 * DI_DEGREES;
				hr = S_OK;
			}
		} else if (object >= INPUT_JOY_ANALOG_BUTTON && object <= INPUT_JOY_ANALOG_BUTTON + 31) {
			UINT index = object - INPUT_JOY_ANALOG_BUTTON;
			if (index < caps->dwButtons) {
				BYTE button = this->state.joystick.rgbButtons[index];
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
			if (object >= INPUT_JOY_AXIS_DIRECTION && object <= INPUT_JOY_AXIS_DIRECTION + 11) {
				index = (object - INPUT_JOY_AXIS_DIRECTION) / 2;
				part = (object - INPUT_JOY_AXIS_DIRECTION) & 1;
				if ((UINT)index < caps->dwAxes) {
					position = (&this->state.joystick.lX)[index];
					half = TRUE;
				}
			} else if (object >= INPUT_JOY_POV_DIRECTION && object <= INPUT_JOY_POV_DIRECTION + 15) {
				index = (object - INPUT_JOY_POV_DIRECTION) / 4;
				part = (object - INPUT_JOY_POV_DIRECTION) & 3;
				if ((UINT)index < caps->dwPOVs) {
					hat = TRUE;
				}
			} else if (object >= INPUT_JOY_SLIDER_DIRECTION && object <= INPUT_JOY_SLIDER_DIRECTION + 3) {
				index = (object - INPUT_JOY_SLIDER_DIRECTION) / 2;
				part = (object - INPUT_JOY_SLIDER_DIRECTION) & 1;
				if (index < 2) {
					position = this->state.joystick.rglSlider[index];
					half = TRUE;
				}
			}
			if (hat) {
				int angle = LOWORD(this->state.joystick.rgdwPOV[index]);
				if (angle >= part * (90 * DI_DEGREES) - 45 * DI_DEGREES &&
						angle <= part * (90 * DI_DEGREES) + 45 * DI_DEGREES) {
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
			switch (GET_DIDEVICE_TYPE(this->info.caps.dwDevType)) {
			case DI8DEVTYPE_MOUSE:
				return GetMouseValue(object, value, range);
			case DI8DEVTYPE_KEYBOARD:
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
HRESULT __stdcall CInputDevice::GetDeviceCaps(DWORD * devType, DIDEVCAPS * caps) {
	if (devType != NULL) {
		*devType = this->info.instance.dwDevType;
	}
	if (caps != NULL) {
		*caps = this->info.caps;
	}
	return S_OK;
}

// Address: 0x00162990
HRESULT __stdcall CInputDevice::GetDataFormat(DIDATAFORMAT * format) {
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
		for (std::vector<CDeviceObject *>::iterator it = this->objects.begin(); it != this->objects.end(); ++it) {
			CDeviceObject * object = *it;
			if (object != NULL && object->instance.dwOfs != -1) {
				int offset = object->instance.dwOfs;
				DWORD entry = this->stateMapping.offsets[offset];
				DWORD value, mapped;
				if ((object->instance.dwType & DIDFT_BUTTON) != 0) {
					mapped = *(DWORD *)(entry + mapping);
					value = values[offset];
				} else {
					mapped = *(DWORD *)(entry + mapping);
					value = *(DWORD *)(values + offset);
				}
				object->SetState(value, mapped);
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
		HRESULT hr = this->native->GetDeviceState(this->info.format.dwDataSize, state);
		if (hr < 0) {
			this->native->Unacquire();
			hr = this->native->SetCooperativeLevel(this->window, this->cooperativeFlags);
			this->native->Acquire();
			if (hr >= 0) hr = this->native->GetDeviceState(this->info.format.dwDataSize, state);
			else this->native->Unacquire();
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
			CDeviceObject * object;
			std::vector<CDeviceObject *>::iterator it;
			switch (how) {
			case FIND_OBJECT_BY_USAGE: {
				it = this->objects.begin();
				std::vector<CDeviceObject *>::iterator last = this->objects.end();
				for (; it != last; ++it) {
					object = *it;
					if (object != NULL && object->instance.wUsage == id) goto found;
				}
				break;
			}
			case FIND_OBJECT_BY_TYPE: {
				it = this->objects.begin();
				std::vector<CDeviceObject *>::iterator last = this->objects.end();
				for (; it != last; ++it) {
					object = *it;
					if (object != NULL && (DIDFT_GETTYPE(object->instance.dwType) & DIDFT_GETTYPE(id)) &&
							DIDFT_GETINSTANCE(object->instance.dwType) == DIDFT_GETINSTANCE(id)) goto found;
				}
				break;
			}
			case FIND_OBJECT_BY_INDEX:
				if (id >= this->objects.size()) break;
				object = this->objects[id];
			found:
				if (object != NULL) {
					object->AddRef();
					*out = (IUnknown *)object;
					return S_OK;
				}
				break;
			case FIND_OBJECT_BY_INPUT:
				switch (GET_DIDEVICE_TYPE(this->info.caps.dwDevType)) {
				default: {
					int mask;
					int index = id;
					if (id <= 0x100) break;
					if (id >= 0x200) break;
					if (id >= INPUT_JOY_BUTTON && id <= INPUT_JOY_BUTTON + 31) {
						mask = DIDFT_BUTTON;
						index -= INPUT_JOY_BUTTON;
					} else if (id >= INPUT_JOY_AXIS && id <= INPUT_JOY_AXIS + 5) {
						mask = DIDFT_AXIS;
						index -= INPUT_JOY_AXIS;
					} else if (id >= INPUT_JOY_SLIDER && id <= INPUT_JOY_SLIDER + 1) {
						mask = DIDFT_AXIS;
						index -= INPUT_JOY_SLIDER - 2;
					} else if (id >= INPUT_JOY_POV && id <= INPUT_JOY_POV + 3) {
						index -= INPUT_JOY_POV;
						mask = DIDFT_POV;
					} else if (id >= INPUT_JOY_ANALOG_BUTTON && id <= INPUT_JOY_ANALOG_BUTTON + 31) {
						mask = DIDFT_BUTTON;
						index -= INPUT_JOY_ANALOG_BUTTON;
					} else if (id >= INPUT_JOY_AXIS_DIRECTION && id <= INPUT_JOY_AXIS_DIRECTION + 11) {
						mask = DIDFT_AXIS;
						index = (UINT)(index - INPUT_JOY_AXIS_DIRECTION) >> 1;
					} else {
						if (id < INPUT_JOY_POV_DIRECTION) break;
						if (id > INPUT_JOY_POV_DIRECTION + 15) break;
						index = (UINT)(index - INPUT_JOY_POV_DIRECTION) >> 2;
						mask = DIDFT_POV;
					}
					it = this->objects.begin();
					std::vector<CDeviceObject *>::iterator last = this->objects.end();
					for (; it != last; ++it) {
						object = *it;
						if (object != NULL && (DIDFT_GETTYPE(object->instance.dwType) & mask) &&
								DIDFT_GETINSTANCE(object->instance.dwType) == (UINT)index) goto found;
					}
					break;
				}
				case DI8DEVTYPE_KEYBOARD: {
					if (id <= 0) break;
					if (id >= 0x100) break;
					it = this->objects.begin();
					std::vector<CDeviceObject *>::iterator last = this->objects.end();
					for (; it != last; ++it) {
						object = *it;
						if (object != NULL && DIDFT_GETINSTANCE(object->instance.dwType) == id) goto found;
					}
					break;
				}
				case DI8DEVTYPE_MOUSE: {
					int mask;
					UINT index;
					if (id <= 0x200) break;
					if (id >= 0x300) break;
					if (id >= INPUT_JOY_BUTTON && id <= INPUT_JOY_BUTTON + 3) {
						index = id - INPUT_JOY_BUTTON;
						mask = DIDFT_BUTTON;
					} else if (id >= INPUT_JOY_AXIS && id <= INPUT_JOY_AXIS + 2) {
						mask = DIDFT_AXIS;
						index = id - INPUT_JOY_AXIS;
					} else {
						if (id < INPUT_JOY_ANALOG_BUTTON) break;
						if (id > INPUT_JOY_ANALOG_BUTTON + 3) break;
						index = id - INPUT_JOY_ANALOG_BUTTON;
						mask = DIDFT_BUTTON;
					}
					it = this->objects.begin();
					std::vector<CDeviceObject *>::iterator last = this->objects.end();
					for (; it != last; ++it) {
						object = *it;
						if (object != NULL && (DIDFT_GETTYPE(object->instance.dwType) & mask) &&
								DIDFT_GETINSTANCE(object->instance.dwType) == index) goto found;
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
HRESULT __stdcall CInputDevice::RemoveObject(CDeviceObject * object) {
	HRESULT hr;
	if (object != NULL) {
		hr = DIERR_OBJECTNOTFOUND;
		std::vector<CDeviceObject *>::iterator it = this->objects.begin();
		std::vector<CDeviceObject *>::iterator last = this->objects.end();
		for (; it != last; ++it) {
			if (*it == object) {
				IUnknown * value = (IUnknown *)*it;
				if (value != NULL) { value->Release(); *it = 0; }
				hr = S_OK;
				break;
			}
		}
	} else {
		for (std::vector<CDeviceObject *>::iterator it = this->objects.begin(); it != this->objects.end(); ++it) {
			IUnknown * value = (IUnknown *)*it;
			if (value != NULL) { value->Release(); *it = 0; }
		}
		this->objects.clear();
		hr = S_OK;
	}
	return hr;
}

// Address: 0x00163410
// Symbol: ??_GCInputDevice@@UAEPAXI@Z

// Address: 0x00163430
// Symbol: ?_Insert_n@?$vector@PAUIUnknown@@V?$allocator@PAUIUnknown@@@std@@@std@@IAEXV?$_Ptrit@PAUIUnknown@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@2@IABQAUIUnknown@@@Z

// Address: 0x00163390
// Symbol: ?_Xlen@?$vector@PAUIUnknown@@V?$allocator@PAUIUnknown@@@std@@@std@@IBEXXZ

// Address: 0x001637B0
// Symbol: ?push_back@?$vector@PAUIUnknown@@V?$allocator@PAUIUnknown@@@std@@@std@@QAEXABQAUIUnknown@@@Z

// Address: 0x00163820
// Enumeration callback: creates a wrapper for the device object and keeps it on success
BOOL __stdcall AddDeviceObject(const DIDEVICEOBJECTINSTANCE * object, CInputDevice * device) {
	HRESULT hr;
	CDeviceObject * wrapper = new CDeviceObject(NULL);
	if (wrapper == NULL) hr = E_OUTOFMEMORY;
	else {
		hr = wrapper->SetDescription(object);
		if (hr >= 0) device->objects.push_back(wrapper);
		else wrapper->Release();
	}
	return hr >= 0;
}

// Address: 0x001638D0
// Initializes the native device and its controls. Errors after AddRef release native.
HRESULT __stdcall CInputDevice::Initialize(DWORD manager, DWORD window, IDirectInputDevice8 * device) {
 if (this->manager != 0) return CO_E_ALREADYINITIALIZED;
 DIDEVICEINSTANCE * instance = &this->info.instance;
 this->manager = manager;
 this->window = window;
 memset(instance, 0, sizeof(*instance));
 instance->dwSize = sizeof(*instance);
 HRESULT hr = device->GetDeviceInfo(instance);
 if (hr >= 0) {
  memset(&this->info.caps, 0, sizeof(this->info.caps));
  this->info.caps.dwSize = sizeof(this->info.caps);
  hr = device->GetCapabilities(&this->info.caps);
  if (hr < 0) return hr;
  device->AddRef();
  this->native = device;
  this->info.format = g_joystickDataFormat;
  this->stateMapping = g_joystickStateMapping;
  hr = device->SetDataFormat(&this->info.format);
  if (hr >= 0) {
   hr = GetCooperativeFlags(this->info.caps.dwDevType, &this->cooperativeFlags);
   if (hr >= 0) {
    hr = device->SetCooperativeLevel(this->window, this->cooperativeFlags);
    if (hr >= 0) {
     this->SetAxisRange(-1, -10000, 10000);
     DIPROPDWORD property;
     memset(&property, 0, sizeof(property));
     property.diph.dwSize = sizeof(property);
     property.diph.dwHeaderSize = sizeof(property.diph);
     property.diph.dwHow = DIPH_DEVICE;
     property.diph.dwObj = 0;
     property.dwData = 0;   // 2500 (a quarter) on the Xbox, the host has its own dead zone (StickDeadZone, host/input.cpp)
     device->SetProperty(DIPROP_DEADZONE, &property.diph);
     device->EnumObjects((LPDIENUMDEVICEOBJECTSCALLBACK)AddDeviceObject, this, DIDFT_ALL);
     hr = device->Acquire();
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
  if (this->native != NULL) { this->native->Release(); this->native = NULL; }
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
HRESULT __stdcall CInputDevice::AddObject(CDeviceObject * object) {
	if (this->native != NULL) {
		if (object != NULL) {
			object->AddRef();
			this->objects.push_back(object);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

extern DWORD g_mouseAxisOffsets[3];

extern DWORD g_joystickAxisOffsets[6];

extern const DIDATAFORMAT g_joystickDataFormat;

// Address: 0x0022EA74
DWORD g_mouseAxisOffsets[3] = { DIMOFS_X, DIMOFS_Y, DIMOFS_Z };

// Address: 0x0022EA80
DWORD g_joystickAxisOffsets[6] = { DIJOFS_X, DIJOFS_Y, DIJOFS_Z, DIJOFS_RX, DIJOFS_RY, DIJOFS_RZ };
