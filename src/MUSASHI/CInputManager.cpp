/* JSRF Decompilation: MUSASHI/CInputManager.cpp
The object after CManagerFactory: the manager of the input wrapper, CInputManager, up to
0x00161C60. Its two lists are vectors of different types, so _Xlen and _Insert_n are instantiated
twice; the code folds and each second exception table stays in the image, ahead of the first.
*/

#include "fold_CInputManager.h"
#include "CManagerFactory.hpp"

// SameIID: the pointers, then 16 bytes (the compiler expands the comparison to repe cmpsd)
static inline bool SameIID(const IID * a, const IID * b);

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The device whose vertical blank callback setVBlankCallback sets
#include <xtl.h>

extern UINT g_vblankCount;

// Address: 0x001616F0
// Status: matching
CInputManager::CInputManager(IUnknown * owner)
	: owner(owner), refCnt(1), instance(0), window(0), enumInterval(1), framesSinceEnum(0), directInput(NULL), setup(NULL) {
	if (this->owner != NULL) {
		this->owner->AddRef();
	}
	_InterlockedIncrement(&g_inputObjectCount);
}

// Address: 0x0015FD40
// Status: matching
// Slot 2 of the manager.
ULONG __stdcall CInputManager::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		if (this != NULL) {
			delete this;
		}
		return 0;
	}
	return this->refCnt;
}

// Address: 0x0015FD70
// Status: matching
// A single result variable gives the original's exits.
// Creates the device object for an instance of the lower input library: the lower device, then a
// CInputDevice around it that is handed out.
HRESULT __stdcall CreateDeviceObject(CInputManager * con, const IID * instance, CInputDevice * * device, IUnknown * outer) {
	HRESULT result;
	if (con->directInput) {
		IDirectInputDevice8 * lower;
		*device = NULL;
		HRESULT hr = con->directInput->vtbl->CreateDevice(con->directInput, instance, &lower, outer);
		if (hr < 0) {
			result = hr;
		} else {
			CInputDevice * object = new CInputDevice(NULL);
			if (object == NULL) {
				hr = E_OUTOFMEMORY;
			} else {
				hr = object->Initialize((DWORD)con, con->window, lower);
				if (hr >= 0) {
					object->AddRef();
					*device = object;
				}
				object->Release();
			}
			result = hr;
			if (lower) {
				lower->vtbl->Release(lower);
			}
		}
	} else {
		result = CO_E_NOTINITIALIZED;
	}
	return result;
}

// Address: 0x0015FE60
// Status: matching
// Slot 8 of the manager: makes the controller object (CController) for a description.
HRESULT __stdcall CInputManager::CreateController(void * entry, DWORD * out) {
	HRESULT hr;
	if (this->directInput != NULL) {
		if (entry != NULL && out != NULL) {
			*out = 0;
			CController * object = new CController(NULL);
			if (object == NULL) {
				hr = E_OUTOFMEMORY;
			} else {
				hr = object->Configure((IUnknown *)this, (ControllerInit *)entry);
				if (hr >= 0) {
					object->AddRef();
					*out = (DWORD)object;
				}
				object->Release();
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0015FF10
// Status: matching
// Slot 3 of the manager: creates the lower input interface once.
HRESULT __stdcall CInputManager::Initialize(DWORD instance, DWORD window, DWORD unused) {
	if (this->directInput != NULL) {
		return CO_E_ALREADYINITIALIZED;
	}
	HRESULT hr = CreateInputWrapperManager(instance, 0x800, &IID_IDirectInput8, (void * *)&this->directInput, NULL);
	if (hr >= 0) {
		this->instance = instance;
		this->window = window;
	}
	return hr;
}

// Address: 0x0015FF60
// Status: matching
// Slot 4 of the manager: sets the re-enumeration interval.
HRESULT __stdcall CInputManager::SetEnumInterval(UINT interval) {
	this->enumInterval = interval;
	this->framesSinceEnum = 0;
	return S_OK;
}

// Address: 0x0015FF80
// Status: matching
// Slot 12 of the manager: shows the control panel of the lower library.
HRESULT __stdcall CInputManager::ShowControlPanel() {
	if (this->directInput != NULL) {
		return this->directInput->vtbl->RunControlPanel(this->directInput, this->window, 0);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0015FFB0
// Status: matching
// Slot 16 of the manager: shuts down.
inline HRESULT __stdcall CInputManager::Shutdown() {
	this->RemoveObject(NULL);
	this->RemoveDevice(NULL);
	this->setup = NULL;
	return S_OK;
}

// Address: 0x0015FFE0
// Status: matching
// Slot 17 of the manager: asks the device with the index for its slot 14.
HRESULT __stdcall CInputManager::GetTrackerInfo(DWORD index, TrackerInfo * info) {
	CInputDevice * device;
	HRESULT hr = this->GetObjectAt(index, (IUnknown * *)&device);
	if (hr >= 0) {
		hr = device->GetTrackerInfo(info);
		if (device != NULL) {
			device->Release();
		}
	}
	return hr;
}

// Address: 0x00160020
// Status: matching
// Symbol: ?size@?$vector@UDIDeviceInstance@@V?$allocator@UDIDeviceInstance@@@std@@@std@@QBEIXZ

// Address: 0x00160050
// Status: matching
// Symbol: ?empty@?$vector@UDIDeviceInstance@@V?$allocator@UDIDeviceInstance@@@std@@@std@@QBE_NXZ

// Address: 0x00160080
// Status: matching
// Slot 0 of the manager: itself for its interface ids, else the object it was made for.
HRESULT __stdcall CInputManager::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IInputManager)) {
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

// Address: 0x00160110
// Status: matching
// Symbol: ?fill@std@@YAXV?$_Ptrit@UDIDeviceInstance@@HPAU1@AAU1@PAU1@AAU1@@1@0ABUDIDeviceInstance@@@Z

// Address: 0x00160140
// Status: matching
// Symbol: ?_Copy_backward_opt@std@@YA?AV?$_Ptrit@UDIDeviceInstance@@HPAU1@AAU1@PAU1@AAU1@@1@V21@00U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x00160190
// Status: matching
// The first of the two parts of PollDevices (the count of devices is handed out through count): slot 10 of every device. The iterator is stepped with ++device: the post-increment is ready a pass
// later and puts the function behind the next slots.
HRESULT __stdcall ReadDevices(CInputManager * con, UINT * count) {
	HRESULT hr;
	if (con->directInput != NULL) {
		std::vector<DevicePtr>::iterator device = con->devices.begin();
		hr = S_OK;
		for (; device != con->devices.end(); ++device) {
			CInputDevice * object = *device;
			if (object != NULL) {
				hr = object->ReadDeviceState();
				if (hr < 0) {
					break;
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	if (count != NULL) {
		*count = con->devices.size();
	}
	return hr;
}

// Address: 0x00160200
// Status: matching
// The index-th device whose product name is `name` (the same code as FindDeviceByName).
HRESULT __stdcall CInputManager::FindDeviceByName(char * name, BYTE index, IInputDevice * * out) {
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	UINT n = 0;
	*out = NULL;
	for (std::vector<DevicePtr>::iterator device = this->devices.begin(); device != this->devices.end(); ++device) {
		CInputDevice * object = *device;
		if (object != NULL && lstrcmpA(name, object->info.instance.tszProductName) == 0) {
			if (n == index) {
				object->AddRef();
				*out = object;
				hr = S_OK;
				break;
			}
			n++;
		}
	}
	return hr;
}

// Address: 0x00160270
// Status: matching
// The index-th device whose product id is `guid` (the same code as FindDeviceByProductId).
HRESULT __stdcall CInputManager::FindDeviceByProductId(const IID * guid, BYTE index, IInputDevice * * out) {
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	*out = NULL;
	UINT n = 0;
	for (std::vector<DevicePtr>::iterator device = this->devices.begin(); device != this->devices.end(); ++device) {
		CInputDevice * object = *device;
		if (object != NULL && SameIID(guid, &object->info.instance.guidProduct)) {
			if (n == index) {
				object->AddRef();
				*out = object;
				hr = S_OK;
				break;
			}
			n++;
		}
	}
	return hr;
}

// Address: 0x00160310
// Status: matching
// Quality: stand-in (the type tests jump to a label inside the loop, where one condition belongs)
// The index-th device of a type (the same code as FindDeviceByType): 0 any, 2 and 3 the mouse and
// the keyboard (0x12, 0x13), 4 any joystick type (0x14 and above), else the number.
HRESULT __stdcall CInputManager::FindDeviceByType(UINT type, BYTE index, IInputDevice * * out) {
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	UINT n = 0;
	*out = NULL;
	for (std::vector<DevicePtr>::iterator device = this->devices.begin(); device != this->devices.end(); ++device) {
		CInputDevice * object = *device;
		if (object != NULL) {
			if (type != 0) {
				if (type == 2) {
					if ((BYTE)object->info.caps.dwDevType == 0x12) goto matched;
				} else if (type == 3) {
					if ((BYTE)object->info.caps.dwDevType == 0x13) goto matched;
				} else if (type == 4) {
					if ((BYTE)object->info.caps.dwDevType >= 0x14) goto matched;
				}
				if ((BYTE)object->info.caps.dwDevType != type) continue;
			}
matched:
			if (n == index) {
				object->AddRef();
				*out = object;
				hr = S_OK;
				break;
			}
			n++;
		}
	}
	return hr;
}

// Address: 0x001603B0
// Status: matching
// Slot 6 of the manager: a device by name (kind 1), product id (kind 2) or type (any other kind),
// each with its index; without a key, the device at the index (the same code as GetDevice).
HRESULT __stdcall CInputManager::FindDevice(void * key, UINT kindAndIndex, IInputDevice * * out) {
	if (this->directInput != NULL) {
		if (out != NULL) {
			UINT size = this->devices.size();
			UINT index = (BYTE)kindAndIndex;
			if (index < size) {
				if (key != NULL) {
					if ((BYTE)(kindAndIndex >> 8) == 1) {
						return FindDeviceByName((char *)key, index, out);
					}
					if ((BYTE)(kindAndIndex >> 8) == 2) {
						return FindDeviceByProductId((const IID *)key, index, out);
					}
					return FindDeviceByType((UINT)key, index, out);
				}
				CInputDevice * object = (CInputDevice *)this->devices[index];
				if (object != NULL) {
					object->AddRef();
					*out = object;
					return S_OK;
				}
				*out = NULL;
				return DIERR_OBJECTNOTFOUND;
			}
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00160470
// Status: matching
// Slot 10 of the manager: the object of the second list at the index. The bounds test is size()
// alone (its null test included).
HRESULT __stdcall CInputManager::GetObjectAt(UINT index, IUnknown * * out) {
	if (this->directInput != NULL) {
		if (out != NULL && index < this->controllers.size()) {
			IUnknown * object = (IUnknown *)this->controllers[index];
			if (object != NULL) {
				object->AddRef();
				*out = object;
				return S_OK;
			}
			*out = NULL;
			return DIERR_OBJECTNOTFOUND;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001604E0
// Status: matching
// The second of the two parts of PollDevices (the count of objects is handed out through count): slot 11 of every object of the second list.
HRESULT __stdcall ReadObjects(CInputManager * con, UINT * count) {
	HRESULT hr;
	if (con->directInput != NULL) {
		std::vector<CController *>::iterator item = con->controllers.begin();
		hr = S_OK;
		for (; item != con->controllers.end(); ++item) {
			ControllerView * object = (ControllerView *)*item;
			if (object != NULL) {
				hr = object->vtbl->OfferDevices(object);
				if (hr < 0) {
					break;
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	if (count != NULL) {
		*count = con->controllers.size();
	}
	return hr;
}

// Address: 0x00160550
// Status: matching
// Quality: stand-in (the type tests jump to a label inside the loop, where one condition belongs)
// Slot 13 of the manager: the number of devices of a type.
HRESULT __stdcall CInputManager::CountDevicesOfType(UINT type, UINT * count) {
	if (this->directInput != NULL) {
		if (count != NULL) {
			if (type != 0) {
				UINT n = 0;
				std::vector<DevicePtr>::iterator device = this->devices.begin();
				std::vector<DevicePtr>::iterator last = this->devices.end();
				for (; device != last; ++device) {
					CInputDevice * object = *device;
					if (object != NULL) {
						if (type == 2) {
							if ((BYTE)object->info.caps.dwDevType == 0x12) goto counted;
						} else if (type == 3) {
							if ((BYTE)object->info.caps.dwDevType == 0x13) goto counted;
						} else if (type == 4) {
							if ((BYTE)object->info.caps.dwDevType >= 0x14) goto counted;
						}
						if ((BYTE)object->info.caps.dwDevType != type) continue;
counted:
						n++;
					}
				}
				*count = n;
			} else {
				*count = this->devices.size();
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00160610
// Status: matching
// Slot 14 of the manager: slot 25 of every device with the argument.
HRESULT __stdcall CInputManager::SetDevicesRepeatThreshold(DWORD threshold) {
	if (this->directInput != NULL) {
		for (std::vector<DevicePtr>::iterator device = this->devices.begin(); device != this->devices.end(); ++device) {
			CInputDevice * object = *device;
			if (object != NULL) {
				object->SetRepeatThreshold(threshold);
			}
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00160660
// Status: matching
// Symbol: ?copy_backward@std@@YA?AV?$_Ptrit@UDIDeviceInstance@@HPAU1@AAU1@PAU1@AAU1@@1@V21@00@Z

// Address: 0x001606A0
// Status: matching
// Symbol: ?_Uninit_copy@std@@YAPAUDIDeviceInstance@@V?$_Ptrit@UDIDeviceInstance@@HPAU1@AAU1@PAU1@AAU1@@1@0PAU2@AAV?$allocator@UDIDeviceInstance@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x001606E0
// Status: matching
// Symbol: ??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ

// Address: 0x00160710
// Status: matching
// Symbol: ?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXII@Z

// Address: 0x00160830
// Status: matching
// Symbol: ?_Uninit_fill_n@std@@YAXPAUDIDeviceInstance@@IABU2@AAV?$allocator@UDIDeviceInstance@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x00160860
// Status: matching
// Symbol: ??1logic_error@std@@UAE@XZ
// The length_error destructor expands to the same body and the linker folds the two to this one.

// Address: 0x001608A0
// Status: matching
// Symbol: ?what@logic_error@std@@UBEPBDXZ

// Address: 0x001608B0
// Status: matching
// Symbol: ?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z

// Address: 0x00160980
// Status: matching
// Symbol: ?_Ucopy@?$vector@UDIDeviceInstance@@V?$allocator@UDIDeviceInstance@@@std@@@std@@IAEPAUDIDeviceInstance@@V?$_Ptrit@UDIDeviceInstance@@HPAU1@AAU1@PAU1@AAU1@@2@0PAU3@@Z

// Address: 0x001609B0
// Status: matching
// Symbol: ?_Ufill@?$vector@UDIDeviceInstance@@V?$allocator@UDIDeviceInstance@@@std@@@std@@IAEPAUDIDeviceInstance@@PAU3@IABU3@@Z

// Address: 0x001609E0
// Status: matching
// Symbol: ?erase@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@II@Z

// Address: 0x00160AA0
// Status: matching
// Symbol: ?erase@?$vector@PAUCController@@V?$allocator@PAUCController@@@std@@@std@@QAE?AV?$_Ptrit@PAUCController@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@2@V32@0@Z

// Address: 0x00160AE0
// Status: matching
// Symbol: ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z

// Address: 0x00160B90
// Status: matching
// Symbol: ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z

// Address: 0x00160C30
// Status: matching
// ~CInputManager: empties both lists by slot 16 (bound directly in the destructor and
// expanded, its own calls stay virtual), releases what it holds; the members' destructors free the
// lists.
CInputManager::~CInputManager() {
	this->Shutdown();
	if (this->directInput != NULL) {
		((IUnknown *)this->directInput)->Release();
		this->directInput = NULL;
	}
	if (this->owner != NULL) {
		this->owner->Release();
		this->owner = NULL;
	}
	_InterlockedDecrement(&g_inputObjectCount);
}

// Address: 0x00160CE0
// Status: matching
// Slot 7 of the manager: drops one device from the first list, or all of them. One result variable and a single
// return; the search caches the end pointer after the start (as CInputDevice::RemoveObject).
HRESULT __stdcall CInputManager::RemoveDevice(IUnknown * device) {
	HRESULT hr;
	if (device != NULL) {
		hr = DIERR_OBJECTNOTFOUND;
		std::vector<DevicePtr>::iterator it = this->devices.begin();
		std::vector<DevicePtr>::iterator last = this->devices.end();
		for (; it != last; it++) {
			if (*it == (CInputDevice *)device) {
				IUnknown * value = (IUnknown *)*it;
				if (value != NULL) {
					value->Release();
					*it = 0;
				}
				hr = S_OK;
				break;
			}
		}
	} else {
		for (std::vector<DevicePtr>::iterator it = this->devices.begin(); it != this->devices.end(); ++it) {
			IUnknown * value = (IUnknown *)*it;
			if (value != NULL) {
				value->Release();
				*it = 0;
			}
		}
		this->devices.clear();
		hr = S_OK;
	}
	return hr;
}

// Address: 0x00160D80
// Status: matching
// Slot 11 of the manager: the same for the second list. One result variable and a single
// return; the search caches the end pointer after the start (as CInputDevice::RemoveObject).
HRESULT __stdcall CInputManager::RemoveObject(IUnknown * object) {
	HRESULT hr;
	if (object != NULL) {
		hr = DIERR_OBJECTNOTFOUND;
		std::vector<CController *>::iterator it = this->controllers.begin();
		std::vector<CController *>::iterator last = this->controllers.end();
		for (; it != last; it++) {
			if (*it == (CController *)object) {
				IUnknown * value = (IUnknown *)*it;
				if (value != NULL) {
					value->Release();
					*it = 0;
				}
				hr = S_OK;
				break;
			}
		}
	} else {
		for (std::vector<CController *>::iterator it = this->controllers.begin(); it != this->controllers.end(); ++it) {
			IUnknown * value = (IUnknown *)*it;
			if (value != NULL) {
				value->Release();
				*it = 0;
			}
		}
		this->controllers.clear();
		hr = S_OK;
	}
	return hr;
}

// Address: 0x00160E20
// Status: matching
// Symbol: ??0logic_error@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z

// Address: 0x00160E80
// Symbol: ??_Glength_error@std@@UAEPAXI@Z
// Status: matching
// std::logic_error::`scalar_deleting_destructor'.

// Address: 0x00160EA0
// Status: matching
// Slot 18 of the manager: the scalar deleting destructor, generated with the vtable.

// Address: 0x00160EC0
// Status: matching
// Symbol: ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z

// Address: 0x00160F00
// Status: matching
// Symbol: ?_Xlen@?$vector@PAUCInputDevice@@V?$allocator@PAUCInputDevice@@@std@@@std@@IBEXXZ

// Address: 0x00160F80
// Status: matching
// Symbol: ??0logic_error@std@@QAE@ABV01@@Z

// Address: 0x00160FF0
// Status: matching
// Symbol: ??0length_error@std@@QAE@ABV01@@Z
// Generated by the throw in _Xlen above.

// Address: 0x00161010
// Status: matching
// Symbol: ?_Insert_n@?$vector@PAUCInputDevice@@V?$allocator@PAUCInputDevice@@@std@@@std@@IAEXV?$_Ptrit@PAUCInputDevice@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@2@IABQAUCInputDevice@@@Z

// Address: 0x001612B0
// Status: matching
// Symbol: ?_Insert_n@?$vector@UDIDeviceInstance@@V?$allocator@UDIDeviceInstance@@@std@@@std@@IAEXV?$_Ptrit@UDIDeviceInstance@@HPAU1@AAU1@PAU1@AAU1@@2@IABUDIDeviceInstance@@@Z

// Address: 0x001615F0
// Status: matching
// Symbol: ?resize@?$vector@PAUCController@@V?$allocator@PAUCController@@@std@@@std@@QAEXIPAUCController@@@Z

// Address: 0x00161670
// Status: matching
// Symbol: ?insert@?$vector@UDIDeviceInstance@@V?$allocator@UDIDeviceInstance@@@std@@@std@@QAE?AV?$_Ptrit@UDIDeviceInstance@@HPAU1@AAU1@PAU1@AAU1@@2@V32@ABUDIDeviceInstance@@@Z

// The library's shared AddRef body: the image keeps CFileStream's copy (0x00177FE0, FileStream.cpp)
// and folds this one into it.
inline ULONG __stdcall CInputManager::AddRef() {
	return _InterlockedIncrement((long *)&refCnt);
}

extern const IID IID_IControllerItem;

extern const IID IID_CController;

extern const IID IID_CInputTracker;

extern const IID IID_IInputDevice;

extern const IID IID_IInputManager;

extern const IID IID_IDirectInput8;

extern int g_linearCurveCount;

extern int g_cubicCurveCount;

extern float g_weightScratch;

extern LONG g_inputLockCount;

extern LONG g_inputObjectCount;

extern const IID IID_CDeviceObject;

extern const IID CLSID_CInputManager;

extern float * g_cubicWeights;

extern UINT g_vblankCount;

extern const IID IID_IControllerItem;
extern const IID g_rumbleProperty;
// Address: 0x001E1874
const IID g_rumbleProperty = { 0x5784b952, 0xf4bc, 0x11d1, { 0xa4, 0x96, 0x00, 0x00, 0xc0, 0x2d, 0xb0, 0xf3 } };

// Address: 0x001E1884
const IID IID_IControllerItem = { 0x588211e6, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

extern const IID IID_CController;
// Address: 0x001E1894
const IID IID_CController = { 0x588211e5, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

extern const IID IID_CInputTracker;
// Address: 0x001E18A4
const IID IID_CInputTracker = { 0x588211e4, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

extern const IID IID_IInputDevice;
// Address: 0x001E18B4
const IID IID_IInputDevice = { 0x588211e3, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E18C4
const IID IID_IInputManager = { 0x588211e2, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

extern const IID IID_CDeviceObject;
// Address: 0x001E18D4
const IID IID_CDeviceObject = { 0x588211e1, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E18E4
const IID CLSID_CInputManager = { 0x588211e0, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x0026517C
LONG g_inputObjectCount = {0};

// The server lock count beside the object count; the factory's LockServer counts in g_inputLockCount.
// Address: 0x00265180
LONG g_inputServerLocks_MAYBE = 0;

// Address: 0x00161780
// Status: matching
// Symbol: ?push_back@?$vector@PAUCInputDevice@@V?$allocator@PAUCInputDevice@@@std@@@std@@QAEXABQAUCInputDevice@@@Z

// Address: 0x001617F0
// Status: matching
// Symbol: ?push_back@?$vector@UDIDeviceInstance@@V?$allocator@UDIDeviceInstance@@@std@@@std@@QAEXABUDIDeviceInstance@@@Z

// Address: 0x00161890
// Status: matching
// Quality: stand-in (the interface is pushed through a reference cast to CController *&)
// Adds a device to the second list, taking a reference.
HRESULT __stdcall CInputManager::AddObject(IUnknown * device) {
	if (this->directInput != NULL) {
		if (device != NULL) {
			device->AddRef();
			this->controllers.push_back((CController * &)device);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001618D0
// Status: matching
// The callback of the device enumeration: appends a copy of the instance to the vector.
BOOL __stdcall AppendDeviceInstance(DIDeviceInstance * instance, std::vector<DIDeviceInstance> * list) {
	if (list != NULL) {
		DIDeviceInstance copy;
		if (instance != NULL) {
			copy = *instance;
		} else {
			memset(&copy, 0, sizeof copy);
		}
		list->push_back(copy);
	}
	return TRUE;
}

// Address: 0x00161920
// Status: matching
// Enumerates the devices (callback AppendDeviceInstance) and, when the manager has none yet, creates a
// device object for each instance (a null instance id gives a null entry). Otherwise it only
// checks that the number of devices is unchanged. Returns S_FALSE after creating them.
HRESULT __stdcall CInputManager::EnumerateDevices() {
	if (this->directInput != NULL) {
		std::vector<DIDeviceInstance> list;
		this->framesSinceEnum = 0;
		HRESULT hr = this->directInput->vtbl->EnumDevices(this->directInput, 0, (LPDIENUMDEVICESCALLBACK)AppendDeviceInstance, &list, 1);
		if (hr >= 0) {
			if (this->devices.empty() && !list.empty()) {
				for (std::vector<DIDeviceInstance>::iterator instance = list.begin(); instance != list.end(); ++instance) {
					CInputDevice * device = NULL;
					if (memcmp(&instance->guidInstance, &GUID_NULL, sizeof(IID)) != 0) {
						CreateDeviceObject(this, &instance->guidInstance, &device, NULL);
					}
					this->devices.push_back(device);
				}
				hr = S_FALSE;
			} else {
				hr = this->devices.size() == list.size() ? S_OK : E_FAIL;
			}
		}
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00161A90
// Status: matching
// The loop only breaks on a device that fails, and hr takes the result in a test of its own behind the loop. With
// `hr = result; break;` in the loop both pushes come behind the first test; this way edi is pushed in the entry
// block and popped unused on the failure path, as in the original.
// The per-frame update: re-enumerates the devices every enumInterval calls, then updates each one
// (slot 12, CInputDevice::ReacquireDevice, which reacquires a lost device).
HRESULT __stdcall CInputManager::Update() {
	HRESULT hr;
	if (this->directInput != NULL) {
		hr = S_OK;
		if (this->enumInterval != 0) {
			this->framesSinceEnum++;
			if (this->framesSinceEnum >= this->enumInterval) {
				this->framesSinceEnum = 0;
				hr = EnumerateDevices();
			}
		}
		if (hr >= 0) {
			HRESULT result = S_OK;
			for (std::vector<DevicePtr>::iterator device = this->devices.begin(); device != this->devices.end(); ++device) {
				CInputDevice * object = (CInputDevice *)*device;
				if (object != NULL) {
					result = object->ReacquireDevice();
				}
				if (result < 0) {
					break;
				}
			}
			if (result < 0) {
				hr = result;
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00161B00
// Status: matching
// Quality: stand-in (the setup's size is the number 0xC where sizeof(ControllerSetup) belongs)
// Takes a description of the controllers wanted (once) and creates a device for each entry, then
// drops the references of the enumerated devices.
HRESULT __stdcall CInputManager::CreateControllers(ControllerSetup * setup) {
	HRESULT hr;
	if (this->directInput != NULL) {
		if (this->controllers.size() != 0) {
			hr = CO_E_ALREADYINITIALIZED;
		} else if (setup != NULL && setup->size == 0xC) {
			this->setup = setup;
			hr = S_OK;
			this->controllers.resize(setup->count);
			for (std::vector<DevicePtr>::iterator device = this->devices.begin(); device != this->devices.end(); ++device) {
				IUnknown * object = (IUnknown *)*device;
				if (object != NULL) {
					object->AddRef();
				}
			}
			for (UINT i = 0; i < setup->count; i++) {
				hr = this->CreateController(setup->entries + i * 0x114, (DWORD *)&this->controllers[i]);
				if (hr < 0) {
					break;
				}
			}
			if (hr >= 0) {
				for (std::vector<DevicePtr>::iterator device = this->devices.begin(); device != this->devices.end(); ++device) {
					IUnknown * object = (IUnknown *)*device;
					if (object != NULL && object->Release() == 1) {
						if ((IUnknown *)*device != NULL) {
							((IUnknown *)*device)->Release();
							*device = 0;
						}
					}
				}
			} else {
				this->Shutdown();
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00161C20
// Status: matching
HRESULT __stdcall CInputManager::PollDevices(UINT * deviceCount, UINT * objectCount) {
	if (this->directInput != NULL) {
		HRESULT hr = ReadDevices(this, deviceCount);
		if (hr >= 0) {
			hr = ReadObjects(this, objectCount);
			if (hr >= 0) {
				hr = Update();
			}
		}
		return hr;
	}
	return CO_E_ALREADYINITIALIZED;
}

// Defined behind its first user: QueryInterface waits a pass for it and comes out behind the vector's size() and
// empty(), as in the image (Controller the same).
// Layout: stand-in (the inline helper is defined behind its users, only to delay the function that first calls it)
static inline bool SameIID(const IID * a, const IID * b) {
	return a == b ? true : !memcmp(a, b, sizeof(IID));
}
