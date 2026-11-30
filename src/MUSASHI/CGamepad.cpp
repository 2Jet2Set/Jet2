// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/CGamepad.cpp
MUSASHI, 0x00166CA0-0x00167E6B: the controller object of the input wrapper (vtable 0x001E3828),
a DirectInput8 shaped device on top of XInput, see CGamepad.hpp.

Evidence for the edges. The vtable 0x001E3828 lists 0x00166CA0 (Release) to 0x00167E20 (the
scalar deleting destructor, slot 32) and nothing else; Release is the first function that is not
the manager's (the manager's constructor and destructor group 0x00166B50-0x00166C9D comes first,
the first constructor group of an object is emitted last), and this object ends with its own
constructor 0x00167D60 and destructor 0x00167E20, after which the factory of the sound system
starts (SoundSystemFactory.cpp). The manager (0x00166800) calls the constructor 0x00167D60, a forward
call, so manager and controller are different objects. The data side agrees: the vtable
0x001E21A0 of the manager is followed by the tables of this object (the object descriptions at
0x001E21D0, 0x13C bytes each) and by the strings at 0x001E36CC-0x001E3827 that Open uses.

The vtable slots 0x00167630, 0x00167670, 0x00167C30, 0x00167C50 and 0x00167C70 are not called
directly by any function.
*/

#include "CGamepad.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The error code of a Win32 error (HRESULT_FROM_WIN32).

// Needs the device to be open and does nothing else; the body of the slots 0x1C and 0x20 too.
HRESULT __stdcall CGamepad::Unacquire() {
	return handle != NULL ? S_OK : DIERR_NOTINITIALIZED;
}

// Not implemented; folded into 0x00167CC0.
HRESULT __stdcall CGamepad::CreateEffect(DWORD a, DWORD b, DWORD c, DWORD d) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x00167CB0.
HRESULT __stdcall CGamepad::GetEffectInfo(DWORD a, DWORD b) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x001504B0.
HRESULT __stdcall CGamepad::SendForceFeedbackCommand(DWORD a) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x00167CC0.
HRESULT __stdcall CGamepad::SendDeviceData(DWORD a, DWORD b, DWORD c, DWORD d) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x001526D0.
HRESULT __stdcall CGamepad::SetActionMap(DWORD a, DWORD b, DWORD c) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x001504B0.
HRESULT __stdcall CGamepad::GetImageInfo(DWORD a) {
	return E_NOTIMPL;
}

// Address: 0x00166CA0
// Status: matching
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CGamepad::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00166CD0
// Status: matching
// One result and one return, with the end of the failure path written in both arms. The rest of what the original needs: the
// subtype as a DWORD with `(WORD)((BYTE)subtype << 8) | 0x80` for the type, one lstrcpyA per
// case (cross-jumped), default case last, GUID_NULL copied for guidFFDriver, `& 0x80` for the
// fourth button, `(WORD)` for the axis index.
// Opens the XInput device of the port and describes it as DirectInput does: the instance (name,
// type from the XInput subtype, the manager and port as instance id), the capabilities (counts
// of the axes, buttons and hats from what the XInput capabilities offer) and the pointers from
// the axes to their objects. Failing opens give the Win32 error as an HRESULT.
HRESULT __stdcall CGamepad::OpenDevice() {
	HRESULT hr;
	if (this->handle != NULL) {
		hr = S_OK;
		return hr;
	} else {
		this->handle = XInputOpen(&XDEVICE_TYPE_GAMEPAD_TABLE, this->port, 0, NULL);
		if (this->handle != NULL) {
			DWORD error = XInputGetCapabilities(this->handle, &this->capabilities);
			if (error == 0) {
				DWORD subtype = this->capabilities.SubType;
				UINT type = (WORD)((BYTE)subtype << 8) | 0x80;
				memset(&this->instance, 0, sizeof(this->instance));
				this->instance.guidInstance.Data1 = (DWORD)this->manager;
				this->instance.dwSize = sizeof(DIDeviceInstance);
				this->instance.dwDevType = type;
				this->instance.guidInstance.Data2 = (WORD)(this->port + 1);
				this->instance.guidProduct.Data1 = subtype;
				*(DWORD *)&this->instance.guidProduct.Data2 = XDEVICE_TYPE_GAMEPAD->Reserved[0];
				switch (subtype) {
				case 1:
					sprintf(this->instance.tszInstanceName, "Gamepad %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Microsoft Xbox Standard game pad");
					break;
				case 2:
					sprintf(this->instance.tszInstanceName, "Gamepad %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Microsoft Xbox Alternative game pad");
					break;
				case 0x10:
					sprintf(this->instance.tszInstanceName, "Wheel %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Microsoft Xbox Standard Wheel");
					break;
				case 0x20:
					sprintf(this->instance.tszInstanceName, "ArcadeStick %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Microsoft Xbox Arcade Stick");
					break;
				case 0x21:
					sprintf(this->instance.tszInstanceName, "DigitalArcadeStick %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Microsoft Xbox Digital Arcade Stick");
					break;
				case 0x30:
					sprintf(this->instance.tszInstanceName, "FlightStick %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Microsoft Xbox Flight Stick");
					break;
				case 0x40:
					sprintf(this->instance.tszInstanceName, "SnowBoard %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Microsoft Xbox Snow Board");
					break;
				default:
					sprintf(this->instance.tszInstanceName, "Unknown %ld", this->port + 1);
					lstrcpyA(this->instance.tszProductName, "Unknown Device");
					break;
				}
				this->instance.guidFFDriver = GUID_NULL;
				this->instance.wUsagePage = 0;
				this->instance.wUsage = 0;
	
				memset(&this->caps, 0, sizeof(this->caps));
				WORD buttons = this->capabilities.In.Gamepad.wButtons;
				this->caps.dwSize = sizeof(DIDeviceCaps);
				this->caps.dwFlags = 0;
				this->caps.dwDevType = type;
				this->caps.dwAxes = 0;
				this->caps.dwButtons = 0;
				this->caps.dwPOVs = 0;
				this->caps.dwFFSamplePeriod = 0;
				this->caps.dwFFMinTimeResolution = 0;
				this->caps.dwFirmwareRevision = 0;
				this->caps.dwHardwareRevision = 0;
				this->caps.dwFFDriverVersion = 0;
				if ((buttons & 0xf) != 0) {
					this->caps.dwPOVs = 1;
				}
				if ((buttons & 0x10) != 0) {
					this->caps.dwButtons = 1;
				}
				if ((buttons & 0x20) != 0) {
					this->caps.dwButtons++;
				}
				if ((buttons & 0x40) != 0) {
					this->caps.dwButtons++;
				}
				if ((buttons & 0x80) != 0) {
					this->caps.dwButtons++;
				}
				for (int i = 0; i < 8; i++) {
					if (this->capabilities.In.Gamepad.bAnalogButtons[i] > 0x1e) {
						this->caps.dwButtons++;
					}
				}
				if (this->capabilities.In.Gamepad.sThumbLX != 0) {
					this->caps.dwAxes = 1;
				}
				if (this->capabilities.In.Gamepad.sThumbLY != 0) {
					this->caps.dwAxes++;
				}
				if (this->capabilities.In.Gamepad.sThumbRX != 0) {
					this->caps.dwAxes++;
				}
				if (this->capabilities.In.Gamepad.sThumbRY != 0) {
					this->caps.dwAxes++;
				}
				this->objectCount = 0x11;
				this->objects = g_gamepadObjects;
				UINT n = 0;
				int offset = 0;
				do {
					const DIDeviceObjectInstance * object = (const DIDeviceObjectInstance *)((const BYTE *)this->objects + offset);
					if ((BYTE)object->dwType == 3) {
						this->axes[(WORD)(object->dwType >> 8)].object = object;
					}
					n++;
					offset += sizeof(DIDeviceObjectInstance);
				} while (n < this->objectCount);
				hr = S_OK;
			} else {
				HRESULT ret = HRESULT_FROM_WIN32(error);
				if (ret < 0) {
					XInputClose(this->handle);
					this->handle = NULL;
				}
				hr = ret;
			}
			return hr;
		} else {
			hr = HRESULT_FROM_WIN32(GetLastError());
			return hr;
		}
	}
}

// Address: 0x001670B0
// Status: matching
// One condition for the version and the id, then `else if (version > 0x800)`, one result variable
// assigned in every arm: VC7 threads the failed id test to the E_FAIL arm and reuses the flags of
// the version compare there. With direct returns `this` goes to edx; with the id tests nested
// under the version test the second compare is repeated or becomes an sbb select.
// Initialize: takes the manager and the port from the id the manager made for it, then opens
// the device. Only the DirectInput version 0x800 is served.
HRESULT __stdcall CGamepad::OpenWithId(DWORD hinst, DWORD version, const GamepadId * ident) {
	HRESULT hr;
	if (this->handle != NULL) {
		return CO_E_ALREADYINITIALIZED;
	}
	if (version == 0x800 && ident->manager != NULL && ident->index != 0) {
		this->manager = ident->manager;
		this->port = ident->index - 1;
		hr = OpenDevice();
	} else if (version > 0x800) {
		hr = DIERR_OLDDIRECTINPUTVERSION;
	} else {
		hr = E_FAIL;
	}
	return hr;
}

// Address: 0x00167110
// Status: matching
// EnumObjects: calls back for each object whose type is in the mask until the callback stops.
HRESULT __stdcall CGamepad::ListObjects(LPDIENUMDEVICEOBJECTSCALLBACK callback, void * ref, DWORD flags) {
	if (this->handle != NULL) {
		if (callback != NULL) {
			for (UINT i = 0; i < this->objectCount; i++) {
				if ((flags & this->objects[i].dwType) != 0 && callback(&this->objects[i], ref) == 0) {
					break;
				}
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return DIERR_NOTINITIALIZED;
}

// Address: 0x00167180
// Status: matching
// Poll: sends the rumble the game asked for, polls and reads the XInput state and converts it to
// the DirectInput state: the sticks (the vertical axes inverted), the analog buttons scaled above
// the threshold 0x1E to 0..255, the digital buttons to 0x80, the pad to a hat direction in
// hundredths of degrees; then the axes are cut at their deadzone and scaled to their range.
// The event is set when the first axis changed (or when the poll failed after a good one).
HRESULT __stdcall CGamepad::PollState() {
	HRESULT result;
	XINPUT_STATE xstate;
	if (this->handle != NULL) {
		if (memcmp(&this->feedback[0].Rumble, &this->feedback[1].Rumble, sizeof(XINPUT_RUMBLE)) != 0 && this->feedback[0].Header.dwStatus != 0x3e5) {
			this->feedback[0].Rumble = this->feedback[1].Rumble;
			XInputSetState(this->handle, &this->feedback[0]);
		}
		DWORD error = XInputPoll(this->handle);
		if (error == 0) {
			result = S_OK;
		} else {
			result = HRESULT_FROM_WIN32(error);
		}
		if (result >= 0) {
			error = XInputGetState(this->handle, &xstate);
			if (error == 0) {
				result = S_OK;
			} else {
				result = HRESULT_FROM_WIN32(error);
			}
		}
		if (result >= 0) {
			this->previousState = this->state;
			memset(&this->state, 0, sizeof(this->state));
			if (xstate.Gamepad.sThumbLX != 0) {
				this->state.lX = xstate.Gamepad.sThumbLX;
			}
			if (xstate.Gamepad.sThumbLY != 0) {
				this->state.lY = -xstate.Gamepad.sThumbLY;
			}
			if (xstate.Gamepad.sThumbRX != 0) {
				this->state.lRx = xstate.Gamepad.sThumbRX;
			}
			if (xstate.Gamepad.sThumbRY != 0) {
				this->state.lRy = -xstate.Gamepad.sThumbRY;
			}
			for (int i = 0; i < 8; i++) {
				if (xstate.Gamepad.bAnalogButtons[i] > 0x1e) {
					this->state.buttons[i] = ((xstate.Gamepad.bAnalogButtons[i] - 0x1e) * 0xff) / 0xe1;
				}
			}
			if ((xstate.Gamepad.wButtons & 0x10) != 0) {
				this->state.buttons[8] = 0x80;
			}
			if ((xstate.Gamepad.wButtons & 0x20) != 0) {
				this->state.buttons[9] = 0x80;
			}
			if ((xstate.Gamepad.wButtons & 0x40) != 0) {
				this->state.buttons[10] = 0x80;
			}
			if ((xstate.Gamepad.wButtons & 0x80) != 0) {
				this->state.buttons[11] = 0x80;
			}
			if ((xstate.Gamepad.wButtons & 0xf) == 1) {
				this->state.pov = 0;
			} else if ((xstate.Gamepad.wButtons & 0xf) == 2) {
				this->state.pov = 18000;
			} else if ((xstate.Gamepad.wButtons & 0xf) == 8) {
				this->state.pov = 9000;
			} else if ((xstate.Gamepad.wButtons & 0xf) == 4) {
				this->state.pov = 27000;
			} else if ((xstate.Gamepad.wButtons & 0xf) == 9) {
				this->state.pov = 4500;
			} else if ((xstate.Gamepad.wButtons & 0xf) == 10) {
				this->state.pov = 13500;
			} else if ((xstate.Gamepad.wButtons & 0xf) == 5) {
				this->state.pov = 31500;
			} else {
				this->state.pov = (xstate.Gamepad.wButtons & 0xf) == 6 ? 22500 : -1;
			}
			this->state.povUnused[0] = -1;
			this->state.povUnused[1] = -1;
			this->state.povUnused[2] = -1;
			for (int i = 0; i < 8; i++) {
				AxisInfo * axis = &this->axes[i];
				if (axis->object != NULL) {
					LONG * value = (LONG *)((BYTE *)&this->state + axis->object->dwOfs);
					LONG magnitude = abs(*value);
					if (magnitude < (LONG)((axis->deadzone * 0x7fff) / 10000)) {
						*value = 0;
					}
					if (axis->max > axis->min) {
						*value = ((axis->max - axis->min) * (*value + 0x8000)) / 0xffff + axis->min;
					}
				}
			}
			if (this->eventHandle != NULL && this->state.lX != this->previousState.lX) {
				SetEvent(this->eventHandle);
			}
		} else if (this->lastResult >= 0 && this->eventHandle != NULL) {
			SetEvent(this->eventHandle);
		}
		this->lastResult = result;
		return result;
	}
	return DIERR_NOTINITIALIZED;
}

// Not implemented; folded into 0x00167CC0.
HRESULT __stdcall CGamepad::WriteEffectToFile(DWORD a, DWORD b, DWORD c, DWORD d) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x00167CC0.
HRESULT __stdcall CGamepad::EnumEffectsInFile(DWORD a, DWORD b, DWORD c, DWORD d) {
	return E_NOTIMPL;
}

// Address: 0x001675A0
// Status: matching
// GetDeviceState: copies the state out; the size has to be the one of the data format.
HRESULT __stdcall CGamepad::CopyState(DWORD size, void * data) {
	if (this->handle != NULL) {
		UINT length = this->dataFormat.dwDataSize;
		if (size == length) {
			memcpy(data, &this->state, length);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return DIERR_NOTINITIALIZED;
}

// Address: 0x001675F0
// Status: matching
// GetCapabilities.
HRESULT __stdcall CGamepad::CopyCapabilities(DIDeviceCaps * caps) {
	if (this->handle != NULL) {
		if (caps != NULL && caps->dwSize == sizeof(DIDeviceCaps)) {
			*caps = this->caps;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return DIERR_NOTINITIALIZED;
}

// Address: 0x00167630
// Status: matching
// GetDeviceInfo.
HRESULT __stdcall CGamepad::CopyDeviceInfo(DIDeviceInstance * instance) {
	if (this->handle != NULL) {
		if (instance != NULL && instance->dwSize == sizeof(DIDeviceInstance)) {
			*instance = this->instance;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return DIERR_NOTINITIALIZED;
}

// Not implemented; folded into 0x001526D0.
HRESULT __stdcall CGamepad::EnumCreatedEffectObjects(DWORD a, DWORD b, DWORD c) {
	return E_NOTIMPL;
}

// Address: 0x00167670
// Status: matching
// SetDataFormat.
HRESULT __stdcall CGamepad::StoreDataFormat(const DIDataFormat * format) {
	if (this->handle != NULL) {
		if (format != NULL && format->dwSize == sizeof(DIDataFormat)) {
			this->dataFormat = *format;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return DIERR_NOTINITIALIZED;
}

// Address: 0x001676B0
// Status: matching
// GetProperty: the range (property 4) and the deadzone (property 5) of an axis, addressed by
// the offset (how 1) or by the id of the object (how 2), and the gain of the force feedback.
// One result variable and nested tests (the failures are laid out at the end); the object
// search breaks out with the pointer (its NULL test stays), the axis search walks a pointer.
// The motor speeds are scaled with a signed division (int promotion of the WORD).
HRESULT __stdcall CGamepad::ReadProperty(const void * rguidProp, DIPropHeader * header) {
	HRESULT hr;
	if (this->handle != NULL) {
		if (header->dwHeaderSize == sizeof(DIPropHeader)) {
			if (rguidProp == (const void *)4 && header->dwSize == sizeof(DIPropRange)) {
				DIPropRange * range = (DIPropRange *)header;
				if (header->dwHow == 0) {
					hr = E_INVALIDARG;
				} else if (header->dwHow == 2) {
					const DIDeviceObjectInstance * object = NULL;
					for (UINT i = 0; i < this->objectCount; i++) {
						if (this->objects[i].dwOfs == header->dwObj) {
							object = &this->objects[i];
							break;
						}
					}
					if (object != NULL && (BYTE)object->dwType == 3) {
						const AxisInfo * axis = &this->axes[(WORD)(object->dwType >> 8)];
						range->lMin = axis->min;
						range->lMax = axis->max;
						hr = S_OK;
					} else {
						hr = DIERR_NOTFOUND;
					}
				} else if (header->dwHow == 1) {
					DWORD obj = header->dwObj;
					hr = DIERR_NOTFOUND;
					const AxisInfo * axis;
					UINT i;
					for (i = 0, axis = this->axes; i < 8; i++, axis++) {
						if (axis->object->dwOfs == obj) {
							range->lMin = axis->min;
							range->lMax = axis->max;
							hr = S_OK;
							break;
						}
					}
				} else {
					hr = E_INVALIDARG;
				}
			} else if (rguidProp == (const void *)5 && header->dwSize == sizeof(DIPropDword)) {
				DIPropDword * prop = (DIPropDword *)header;
				if (header->dwHow == 0) {
					hr = E_INVALIDARG;
				} else if (header->dwHow == 2) {
					const DIDeviceObjectInstance * object = NULL;
					for (UINT i = 0; i < this->objectCount; i++) {
						if (this->objects[i].dwOfs == header->dwObj) {
							object = &this->objects[i];
							break;
						}
					}
					if (object != NULL && (BYTE)object->dwType == 3) {
						prop->dwData = this->axes[(WORD)(object->dwType >> 8)].deadzone;
						hr = S_OK;
					} else {
						hr = DIERR_NOTFOUND;
					}
				} else if (header->dwHow == 1) {
					DWORD obj = header->dwObj;
					hr = DIERR_NOTFOUND;
					const AxisInfo * axis;
					UINT i;
					for (i = 0, axis = this->axes; i < 8; i++, axis++) {
						if (axis->object->dwOfs == obj) {
							prop->dwData = axis->deadzone;
							hr = S_OK;
							break;
						}
					}
				} else {
					hr = E_INVALIDARG;
				}
			} else if (rguidProp == &g_rumbleProperty && header->dwSize == sizeof(DIPropRange)) {
				DIPropRange * range = (DIPropRange *)header;
				range->lMin = this->feedback[1].Rumble.wLeftMotorSpeed * 10000 / 0xffff;
				range->lMax = this->feedback[1].Rumble.wRightMotorSpeed * 10000 / 0xffff;
				hr = S_OK;
			} else {
				hr = E_INVALIDARG;
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = DIERR_NOTINITIALIZED;
	}
	return hr;
}

// Not implemented; folded into 0x001526D0.
HRESULT __stdcall CGamepad::BuildActionMap(DWORD a, DWORD b, DWORD c) {
	return E_NOTIMPL;
}

// Address: 0x001678F0
// Status: matching
// SetProperty: the counterpart of GetProperty; how 0 (the whole device) sets all eight axes.
// Written in the same shape as GetProperty (one result variable, nested tests).
HRESULT __stdcall CGamepad::WriteProperty(const void * rguidProp, const DIPropHeader * header) {
	HRESULT hr;
	if (this->handle != NULL) {
		if (header->dwHeaderSize == sizeof(DIPropHeader)) {
			if (rguidProp == (const void *)4 && header->dwSize == sizeof(DIPropRange)) {
				const DIPropRange * range = (const DIPropRange *)header;
				if (range->lMax < range->lMin) {
					hr = E_INVALIDARG;
				} else if (header->dwHow == 0) {
					if (header->dwObj != 0) {
						hr = E_INVALIDARG;
					} else {
						for (UINT i = 0; i < 8; i++) {
							this->axes[i].min = range->lMin;
							this->axes[i].max = range->lMax;
						}
						hr = S_OK;
					}
				} else if (header->dwHow == 2) {
					const DIDeviceObjectInstance * object = NULL;
					for (UINT i = 0; i < this->objectCount; i++) {
						if (this->objects[i].dwOfs == header->dwObj) {
							object = &this->objects[i];
							break;
						}
					}
					if (object != NULL && (BYTE)object->dwType == 3) {
						AxisInfo * axis = &this->axes[(WORD)(object->dwType >> 8)];
						axis->min = range->lMin;
						axis->max = range->lMax;
						hr = S_OK;
					} else {
						hr = DIERR_NOTFOUND;
					}
				} else if (header->dwHow == 1) {
					DWORD obj = header->dwObj;
					hr = DIERR_NOTFOUND;
					AxisInfo * axis;
					UINT i;
					for (i = 0, axis = this->axes; i < 8; i++, axis++) {
						if (axis->object->dwOfs == obj) {
							axis->min = range->lMin;
							axis->max = range->lMax;
							hr = S_OK;
							break;
						}
					}
				} else {
					hr = E_INVALIDARG;
				}
			} else if (rguidProp == (const void *)5 && header->dwSize == sizeof(DIPropDword)) {
				const DIPropDword * prop = (const DIPropDword *)header;
				if (header->dwHow == 0) {
					if (header->dwObj != 0) {
						hr = E_INVALIDARG;
					} else {
						for (UINT i = 0; i < 8; i++) {
							this->axes[i].deadzone = prop->dwData;
						}
						hr = S_OK;
					}
				} else if (header->dwHow == 2) {
					const DIDeviceObjectInstance * object = NULL;
					for (UINT i = 0; i < this->objectCount; i++) {
						if (this->objects[i].dwOfs == header->dwObj) {
							object = &this->objects[i];
							break;
						}
					}
					if (object != NULL && (BYTE)object->dwType == 3) {
						this->axes[(WORD)(object->dwType >> 8)].deadzone = prop->dwData;
						hr = S_OK;
					} else {
						hr = DIERR_NOTFOUND;
					}
				} else if (header->dwHow == 1) {
					DWORD obj = header->dwObj;
					hr = DIERR_NOTFOUND;
					AxisInfo * axis;
					UINT i;
					for (i = 0, axis = this->axes; i < 8; i++, axis++) {
						if (axis->object->dwOfs == obj) {
							axis->deadzone = prop->dwData;
							hr = S_OK;
							break;
						}
					}
				} else {
					hr = E_INVALIDARG;
				}
			} else if (rguidProp == &g_rumbleProperty && header->dwSize == sizeof(DIPropRange)) {
				const DIPropRange * range = (const DIPropRange *)header;
				this->feedback[1].Rumble.wLeftMotorSpeed = (WORD)((range->lMin * 0xffff) / 10000);
				this->feedback[1].Rumble.wRightMotorSpeed = (WORD)((range->lMax * 0xffff) / 10000);
				hr = S_OK;
			} else {
				hr = E_INVALIDARG;
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = DIERR_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00167C30
// Status: matching
// SetEventNotification: the event that Poll sets when the first axis changed.
HRESULT __stdcall CGamepad::SetEventHandle(HANDLE event) {
	if (this->handle != NULL) {
		this->eventHandle = event;
		return S_OK;
	}
	return DIERR_NOTINITIALIZED;
}

// Address: 0x00167C50
// Status: matching
// Needs the device to be open and does nothing else.
HRESULT __stdcall CGamepad::SetCooperativeLevel(DWORD a, DWORD b) {
	return this->handle != NULL ? S_OK : DIERR_NOTINITIALIZED;
}

// Address: 0x00167C70
// Status: matching
// Needs the device to be open and does nothing else.
HRESULT __stdcall CGamepad::GetObjectInfo(DWORD a, DWORD b, DWORD c) {
	return this->handle != NULL ? S_OK : DIERR_NOTINITIALIZED;
}

// Address: 0x00167C90
// Status: matching
// Body of the slots 0x1C and 0x20: needs the device to be open and does nothing else.
HRESULT __stdcall CGamepad::Acquire() {
	return this->handle != NULL ? S_OK : DIERR_NOTINITIALIZED;
}

// Address: 0x00167CB0
// Status: matching
// Symbol: ?RunControlPanel@CGamepad@@UAGJKK@Z
// Not implemented (two arguments). The linker keeps this copy for every class of MUSASHI that has
// the same stub, CMGameGL among them (DeviceSetup).
HRESULT __stdcall CGamepad::RunControlPanel(DWORD a, DWORD b) {
	return E_NOTIMPL;
}

// Address: 0x00167CC0
// Status: matching
// Not implemented (four arguments; the slots 0x28 and 0x48).
HRESULT __stdcall CGamepad::GetDeviceData(DWORD a, DWORD b, DWORD c, DWORD d) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x001504B0.
HRESULT __stdcall CGamepad::GetForceFeedbackState(DWORD a) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x001504B0.
HRESULT __stdcall CGamepad::Escape(DWORD a) {
	return E_NOTIMPL;
}

// Not implemented; folded into 0x001526D0.
HRESULT __stdcall CGamepad::EnumEffects(DWORD a, DWORD b, DWORD c) {
	return E_NOTIMPL;
}

// Address: 0x00167CD0
// Status: matching
// QueryInterface: IUnknown and the interface of the controller give the object itself; anything
// else goes to the outer object.
HRESULT __stdcall CGamepad::QueryInterface(const IID * riid, void * * out) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IDirectInputDevice8)) {
		*out = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->outer != NULL) {
		hr = this->outer->QueryInterface(*riid, out);
	} else {
		*out = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x00167D60
// Status: matching
CGamepad::CGamepad(IUnknown * outer)
 : outer(outer), refCnt(1), hinst_MAYBE(0), version_MAYBE(0), handle(NULL), manager(NULL), port(0), objectCount(0), objects(NULL), eventHandle(NULL), lastResult(DIERR_NOTINITIALIZED) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	memset(&this->instance, 0, sizeof(this->instance));
	memset(&this->caps, 0, sizeof(this->caps));
	memset(&this->dataFormat, 0, sizeof(this->dataFormat));
	memset(&this->capabilities, 0, sizeof(this->capabilities));
	memset(&this->state, 0, sizeof(this->state) + sizeof(this->previousState));
	memset(this->axes, 0, sizeof(this->axes));
	memset(this->feedback, 0, sizeof(this->feedback));
	_InterlockedIncrement((long *)&g_directInputCount);
}

// Address: 0x00167E20
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it: the object is compiled
// with /Ob2, as /O2 gives, and the destructor's own copy, which nothing calls, is left out by the
// linker. It waits for the destructor behind the constructor and so comes out last.
CGamepad::~CGamepad() {
	if (handle != NULL) {
		XInputClose(handle);
	}
	if (outer != NULL) {
		outer->Release();
		outer = NULL;
	}
	_InterlockedDecrement((long *)&g_directInputCount);
}

// AddRef: the shared library body 0x00177FE0.
ULONG __stdcall CGamepad::AddRef() {
	return _InterlockedIncrement((long *)&refCnt);
}

extern const IID IID_IDirectInputDevice8;

extern const IID IID_IDirectInput8;

extern const IID CLSID_DirectInput8;

extern const DIDataFormat g_joystickDataFormat;

// Address: 0x001E21D0
const DIDeviceObjectInstance g_gamepadObjects[17] = {
	{ 0x13C, { 0xa36d02e0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x0, 0x3, 0x0, "ThumbLX", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02e1, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x4, 0x103, 0x0, "ThumbLY", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02e4, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x18, 0x203, 0x0, "ThumbRX", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02e4, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x1c, 0x303, 0x0, "ThumbRY", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x30, 0xc, 0x0, "A Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x31, 0x10c, 0x0, "B Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x32, 0x20c, 0x0, "X Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x33, 0x30c, 0x0, "Y Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x34, 0x40c, 0x0, "Black Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x35, 0x50c, 0x0, "White Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x36, 0x60c, 0x0, "Left Trigger", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x37, 0x70c, 0x0, "Right Trigger", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x38, 0x80c, 0x0, "Start Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x39, 0x90c, 0x0, "Back Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x3a, 0xa0c, 0x0, "Left Thumb Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x3b, 0xb0c, 0x0, "Left Thumb Button", 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0x13C, { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }, 0x20, 0x10, 0x0, "POV", 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};
