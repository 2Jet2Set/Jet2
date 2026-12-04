/* JSRF Decompilation: MUSASHI/Controller.cpp
MUSASHI, object 0x00163B90-0x0016534F: the controller object CController of the input wrapper
(vtable 0x001E19E0), see Controller.hpp.
*/

#include "fold_Controller.h"
#include "Controller.hpp"
#pragma intrinsic(_InterlockedDecrement)

// Address: 0x00163B90
// Status: matching
// Quality: stand-in (the last reference calls a scalar deleting destructor written out by hand where delete this is plainly meant)
ULONG __stdcall CController::Release() {
 if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
  if (this != NULL) {
   this->Destroy(1);
  }
  return 0;
 }
 return this->refCnt;
}

// Address: 0x00163BC0
// Status: matching
// Quality: stand-in (the description's controller index is read as word 1 of the record through a cast where the member has a name)
// Creates a list entry for a valid controller index and hands out its initial reference.
HRESULT __stdcall CController::CreateItem(ControllerItemDescription * entry, IUnknown ** out) {
 if (this->initialized != 0) {
  if (out != NULL && entry != NULL && ((DWORD *)entry)[1] < (UINT)this->controllerCount) {
   CControllerItem * item = new CControllerItem(NULL);
   if (item == NULL) return E_OUTOFMEMORY;
   HRESULT hr = item->SetDescription(entry);
   if (hr >= 0) { item->AddRef(); *out = (IUnknown *)item; }
   item->Release();
   return hr;
  }
  return E_INVALIDARG;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x00163CD0
// Status: matching
// Slot 15: creates one device object for each of the count entries (slot 7), hands each to
// slot 8 and drops the reference it got back. Stops at the first failure; *done is the number
// of entries that went through. hr is never set when the loop does not run (count is nonzero
// there, so the path is dead); the original reads the uninitialized value. Written with one
// result variable and a single return, which places the callee-saved pushes as the original.
HRESULT __stdcall CController::CreateItems(UINT count, ControllerItemDescription * entries, UINT * done) {
	HRESULT hr;
	UINT n;
	if (this->initialized != 0) {
		if (count != 0 && entries != NULL) {
			IUnknown * device;
			n = 0;
			for (; n < count; n++) {
				hr = this->CreateItem(&entries[n], &device);
				if (hr < 0) {
					break;
				}
				hr = this->AddItem((CControllerItem *)device);
				if (device != NULL) {
					device->Release();
					device = NULL;
				}
				if (hr < 0) {
					break;
				}
			}
			if (done != NULL) {
				*done = n;
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00163D80
// Status: matching
// Symbol: ?size@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@QBEIXZ

// SameIID: the pointers, then 16 bytes (the compiler expands the comparison to repe cmpsd)
static inline bool SameIID(const IID * a, const IID * b);

// Address: 0x00163DB0
// Status: matching
HRESULT __stdcall CController::QueryInterface(IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CController)) {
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

// Address: 0x00163E40
// Status: matching
// Symbol: ?fill@std@@YAXV?$_Ptrit@UControllerRecord@@HPAU1@AAU1@PAU1@AAU1@@1@0ABUControllerRecord@@@Z

// Address: 0x00163E70
// Status: matching
// Symbol: ?_Copy_backward_opt@std@@YA?AV?$_Ptrit@UControllerRecord@@HPAU1@AAU1@PAU1@AAU1@@1@V21@00U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x00163EB0
// Status: matching
// Finds the index-th device (counting the devices with that name) whose product name is name
// and hands it out with a reference.
HRESULT __stdcall CController::FindDeviceByName(char * name, BYTE index, CInputDevice * * out) {
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	UINT count = 0;
	*out = NULL;
	for (DeviceVector::iterator it = this->devices.begin(); it != this->devices.end(); ++it) {
		CInputDevice * device = *it;
		if (device != NULL && lstrcmpA(name, device->info.instance.tszProductName) == 0) {
			if (count == index) {
				device->AddRef();
				*out = device;
				hr = S_OK;
				break;
			}
			count++;
		}
	}
	return hr;
}

// Address: 0x00163F30
// Status: matching
// The same by the id of the product.
HRESULT __stdcall CController::FindDeviceByProductId(IID * guid, BYTE index, CInputDevice * * out) {
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	*out = NULL;
	UINT count = 0;
	for (DeviceVector::iterator it = this->devices.begin(); it != this->devices.end(); ++it) {
		CInputDevice * device = *it;
		if (device != NULL && SameIID(guid, &device->info.instance.guidProduct)) {
			if (count == index) {
				device->AddRef();
				*out = device;
				hr = S_OK;
				break;
			}
			count++;
		}
	}
	return hr;
}

// Address: 0x00163FD0
// Status: matching
// Quality: stand-in (the device types are numbers where the SDK names them, and two gotos jump over the last test)
// The same by the type of the device (the low byte of the device type): 0 any, 2 and 3 the
// mouse and the keyboard (0x12, 0x13), 4 any joystick type (0x14 and above), else the number.
HRESULT __stdcall CController::FindDeviceByType(UINT type, BYTE index, CInputDevice * * out) {
	HRESULT hr = DIERR_OBJECTNOTFOUND;
	UINT count = 0;
	*out = NULL;
	for (DeviceVector::iterator it = this->devices.begin(); it != this->devices.end(); ++it) {
		CInputDevice * device = *it;
		if (device != NULL) {
			if (type != 0) {
				if (type == 2) {
					if ((BYTE)device->info.caps.dwDevType == 0x12) goto matched;
				} else if (type == 3) {
					if ((BYTE)device->info.caps.dwDevType == 0x13) goto matched;
				} else if (type == 4) {
					if ((BYTE)device->info.caps.dwDevType >= 0x14) goto matched;
				}
				if ((BYTE)device->info.caps.dwDevType != type) continue;
			}
matched:
			if (count == index) {
				device->AddRef();
				*out = device;
				hr = S_OK;
				break;
			}
			count++;
		}
	}
	return hr;
}

// Address: 0x00164080
// Status: matching
// Slot 5: hands out a device by its position (key 0), or the index-th device matching the key
// (bits 8-15 of the index: 1 name, 2 product id, else type). The size comes from size() (the
// first pointer is read again for the lookup) and the kind byte is shifted out at each test.
HRESULT __stdcall CController::GetDevice(DWORD key, UINT kindAndIndex, CInputDevice * * out) {
	if (this->initialized != 0) {
		if (out != NULL) {
			UINT size = this->devices.size();
			UINT index = (BYTE)kindAndIndex;
			if (index < size) {
				if (key != 0) {
					if ((BYTE)(kindAndIndex >> 8) == 1) {
						return FindDeviceByName((char *)key, index, out);
					}
					if ((BYTE)(kindAndIndex >> 8) == 2) {
						return FindDeviceByProductId((IID *)key, index, out);
					}
					return FindDeviceByType(key, index, out);
				}
				CInputDevice * device = this->devices[index];
				if (device != NULL) {
					device->AddRef();
					*out = device;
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

// Address: 0x00164150
// Status: matching
// Symbol: ?begin@?$list@PAUCControllerItem@@V?$allocator@PAUCControllerItem@@@std@@@std@@QAE?AViterator@12@XZ

// Address: 0x00164170
// Status: matching
// Symbol: ?copy_backward@std@@YA?AV?$_Ptrit@UControllerRecord@@HPAU1@AAU1@PAU1@AAU1@@1@V21@00@Z

// Address: 0x001641B0
// Status: matching
// Symbol: ?_Uninit_copy@std@@YAPAUControllerRecord@@V?$_Ptrit@UControllerRecord@@HPAU1@AAU1@PAU1@AAU1@@1@0PAU2@AAV?$allocator@UControllerRecord@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x001641E0
// Status: matching
// Quality: stand-in (the list is stepped with a countdown loop where a plain loop belongs)
// Slot 9: hands out the index-th object of a controller, with a reference. A negative
// controller counts over all the objects of the list.
HRESULT __stdcall CController::GetItem(int controller, UINT index, CControllerItem * * out) {
	HRESULT hr;
	if (this->initialized != 0) {
		if (controller < this->controllerCount && index < this->items.size() && out != NULL) {
			if (controller >= 0) {
				UINT n = 0;
				hr = DIERR_OBJECTNOTFOUND;
				ItemListIt it = this->items.begin();
				for (; it != this->items.end(); ++it) {
					CControllerItem * item = *it;
					if (item != NULL && item->description.controller == controller) {
						if (n == index) {
							item->AddRef();
							*out = item;
							hr = S_OK;
							break;
						}
						n++;
					}
				}
			} else {
				ItemListIt it = this->items.begin();
				for (int n = index + 1; n > 0; n--) {
					++it;
				}
				(*it)->AddRef();
				*out = *it;
				hr = S_OK;
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x001642D0
// Status: matching
// Offers every device to each list object, followed by the null end marker.
HRESULT __stdcall CController::OfferDevices() {
 if (this->initialized != 0) {
 for (ItemListIt it = this->items.begin(); it != this->items.end(); ++it) {
  CControllerItem * item = *it;
  if (item != NULL) {
   for (DeviceVector::iterator it = this->devices.begin(); it != this->devices.end(); ++it) {
    if (*it != NULL) item->UpdateState(*it);
   }
   item->UpdateState(NULL);
  }
 }
 return S_OK;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x00164350
// Status: matching
// The first-state search leaves its loop with `break` (a `return` inside the loop makes the compiler push edi in the prologue instead of after the argument guards).
// the sign of mode is tested as a bit (jns).
// Negative mode selects the largest magnitude; otherwise the first nonzero four-field state.
HRESULT __stdcall CController::GetControllerState(int controller, ControllerRecord * out, int mode) {
 if (this->initialized != 0) {
 if (controller < 0 || controller >= this->controllerCount || out == NULL) return E_INVALIDARG;
 memset(out, 0, sizeof(*out));
 if (mode & 0x80000000) {
  ItemListIt it = this->items.begin();
  for (; it != this->items.end(); ++it) {
   CControllerItem * item = *it;
   if (item != NULL && item->description.controller == controller && abs(item->value) > abs(out->value)) {
    out->value = item->value;
    out->held = item->held;
    out->signal = item->signal;
    out->repeat = item->repeat;
    out->userData_MAYBE = item->description.userData_MAYBE;
    out->userValue_MAYBE = item->description.userValue_MAYBE;
   }
  }
 } else {
  ItemListIt it = this->items.begin();
  for (; it != this->items.end(); ++it) {
   CControllerItem * item = *it;
   if (item != NULL && item->description.controller == controller) {
    out->value = item->value;
    out->held = item->held;
    out->signal = item->signal;
    out->repeat = item->repeat;
    out->userData_MAYBE = item->description.userData_MAYBE;
    out->userValue_MAYBE = item->description.userValue_MAYBE;
    if (out->value || out->held || out->signal || out->repeat) break;
   }
  }
 }
 return S_OK;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x001644C0
// Status: matching
// The parameter check is the inner test and the walk uses the inline begin() of the list.
// Broadcasts slot 4 to all objects of the specified controller.
HRESULT __stdcall CController::SetControllerRepeat(int controller, const ControllerItemRepeat * param) {
 if (this->initialized != 0) {
  if (param != NULL) {
   for (ItemListIt it = this->items.begin(); it != this->items.end(); ++it) {
    CControllerItem * item = *it;
    if (item != NULL && item->description.controller == controller) item->SetRepeat(param);
   }
   return S_OK;
  }
  return E_INVALIDARG;
 }
 return CO_E_NOTINITIALIZED;
}

// Address: 0x00164530
// Status: matching
// Reads slot 5 from the first object of the specified controller. One result variable assigned
// on every path and a single return: this is what places push esi, push edi before the
// initialization test and push ebx after it (docs/compiler.md, callee-saved push placement).
HRESULT __stdcall CController::GetControllerRepeat(int controller, ControllerItemRepeat * param) {
 HRESULT hr;
 if (this->initialized != 0) {
  if (param != NULL) {
   hr = DIERR_OBJECTNOTFOUND;
   for (ItemListIt it = this->items.begin(); it != this->items.end(); ++it) {
    CControllerItem * item = *it;
    if (item != NULL && item->description.controller == controller) { hr = item->GetRepeat(param); break; }
   }
  } else {
   hr = E_INVALIDARG;
  }
 } else {
  hr = CO_E_NOTINITIALIZED;
 }
 return hr;
}

// Address: 0x001645B0
// Status: matching
// Quality: stand-in (the request's size is the number 0x1C where sizeof(ControllerRequest) is plainly meant)
// One result variable and a single return (hr) place the branches as the original (see 0x163CD0).
// Refreshes the per-controller records and builds requested nonzero-state masks.
HRESULT __stdcall CController::FillRequest(ControllerRequest * request) {
 HRESULT hr;
 ControllerRecord * records;
 UINT i = 0;
 if (this->initialized != 0) {
  if (request == NULL || request->size != 0x1C) {
   hr = E_INVALIDARG;
  } else {
   records = &*this->records.begin();
   request->masks[0] = 0; request->masks[1] = 0; request->masks[2] = 0; request->masks[3] = 0; request->list = NULL;
   ControllerRecord * record = records;
   for (; i < (UINT)this->controllerCount; i++, record++) {
    GetControllerState(i, record, request->flags);
    if ((request->flags & 1) && record->value) request->masks[0] |= 1 << i;
    if ((request->flags & 2) && record->held) request->masks[1] |= 1 << i;
    if ((request->flags & 4) && record->signal) request->masks[2] |= 1 << i;
    if ((request->flags & 8) && record->repeat) request->masks[3] |= 1 << i;
   }
   if (request->flags & 0x10) request->list = records;
   hr = S_OK;
  }
 } else {
  hr = CO_E_NOTINITIALIZED;
 }
 return hr;
}

// Address: 0x001646C0
// Status: matching
// Original defect: hr is never set when the list has no object; the uninitialized result
// comes back (in the original binary it happens to be the count argument's slot). One result
// variable and a single return place the pushes as the original (see 0x163CD0).
HRESULT __stdcall CController::GetItemDescriptions(UINT count, ControllerItemDescription * entries, UINT * done) {
	HRESULT hr;
	if (this->initialized != 0) {
		if (count != 0 && entries != NULL) {
			UINT n = 0;
			for (ItemListIt it = this->items.begin(); it != this->items.end(); ++it) {
				CControllerItem * item = *it;
				if (item != NULL) {
					hr = item->GetDescription(&entries[n]);
					if (hr < 0) break;
					n++;
					if (n >= count) break;
				}
			}
			if (done != NULL) *done = n;
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00164750
// Status: matching
// Symbol: ?_Uninit_fill_n@std@@YAXPAUControllerRecord@@IABU2@AAV?$allocator@UControllerRecord@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x00164780
// Status: matching
// Symbol: ?_Ucopy@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@IAEPAUControllerRecord@@V?$_Ptrit@UControllerRecord@@HPAU1@AAU1@PAU1@AAU1@@2@0PAU3@@Z

// Address: 0x001647B0
// Status: matching
// Releases a matching list entry, or releases and erases all entries for a null argument.
// Single return as RemoveDevice. The loops walk list iterators (begin()/end() members): with
// raw node pointers VC7 merges the reloads of the head that the original repeats.
HRESULT __stdcall CController::RemoveItem(CControllerItem * item) {
 HRESULT hr;
 if (item != NULL) {
  hr = DIERR_OBJECTNOTFOUND;
  ItemListIt it = this->items.begin();
  ItemListIt last = this->items.end();
  for (; it != last; ++it) {
   if (*it == item) {
    CControllerItem * value = *it;
    if (value != NULL) { value->Release(); *it = NULL; }
    hr = S_OK;
    break;
   }
  }
 } else {
  for (ItemListIt it = this->items.begin(); it != this->items.end(); ++it) {
   CControllerItem * value = *it;
   if (value != NULL) { value->Release(); *it = NULL; }
  }
  this->items.clear();
  hr = S_OK;
 }
 return hr;
}

// Address: 0x00164880
// Status: matching
// Symbol: ?erase@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@QAE?AV?$_Ptrit@UControllerRecord@@HPAU1@AAU1@PAU1@AAU1@@2@V32@0@Z

// Address: 0x001648D0
// Status: matching
// Symbol: ?_Ufill@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@IAEPAUControllerRecord@@PAU3@IABU3@@Z

// Address: 0x00164900
// Status: matching
// Releases one device slot or clears the device vector entirely. One result variable and a
// single return (docs/compiler.md, pushes); the search caches the end pointer after the start.
HRESULT __stdcall CController::RemoveDevice(CInputDevice * device) {
 HRESULT hr;
 if (device != NULL) {
  hr = DIERR_OBJECTNOTFOUND;
  DeviceVector::iterator it = this->devices.begin();
  DeviceVector::iterator last = this->devices.end();
  for (; it != last; it++) {
   if (*it == device) {
    CInputDevice * value = *it;
    if (value != NULL) { value->Release(); *it = NULL; }
    hr = S_OK;
    break;
   }
  }
 } else {
  for (DeviceVector::iterator it = this->devices.begin(); it != this->devices.end(); ++it) {
   CInputDevice * value = *it;
   if (value != NULL) { value->Release(); *it = NULL; }
  }
  this->devices.clear();
  hr = S_OK;
 }
 return hr;
}

// Address: 0x001649C0
// Status: matching
// The vtable as in the constructor (its slots 3, 4 and 8 as members). The body
// destroys the records vector itself
// and the member destructor does it again, as the original (an explicit destructor call).
CController::~CController() {
 RemoveItem(NULL);
 RemoveDevice(NULL);
 this->records.~vector();
 if (this->owner != NULL) { this->owner->Release(); this->owner = NULL; }
 _InterlockedDecrement(&g_inputObjectCount);
}

// Address: 0x00164AD0
// Status: matching
// Maximum node count is checked before increasing the list's size.
// Symbol: ?_Incsize@?$list@PAUCControllerItem@@V?$allocator@PAUCControllerItem@@@std@@@std@@IAEXI@Z

// Address: 0x00164B80
// Status: matching
// Symbol: ?_Xlen@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@IBEXXZ

// Address: 0x00164C00
// Status: matching
// Quality: stand-in (the scalar deleting destructor written out by hand as a virtual member; the class plainly has a virtual destructor)
CController * CController::Destroy(BYTE flags) {
 this->~CController();
 if (flags & 1) operator delete(this);
 return this;
}

// Address: 0x00164C20
// Status: matching
// Symbol: ?_Insert_n@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@IAEXV?$_Ptrit@UControllerRecord@@HPAU1@AAU1@PAU1@AAU1@@2@IABUControllerRecord@@@Z

// Address: 0x00164F20
// Status: matching
// Symbol: ?resize@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@QAEXIUControllerRecord@@@Z

// Address: 0x00164FD0
// Status: matching
// The vtable 0x001E19E0 comes from the class defined at the top of this unit; its slots 3, 4
// and 8 are members defined below.
CController::CController(IUnknown * owner)
 : owner(owner), refCnt(1), initialized(0), controllerCount(0) {
 if (this->owner != NULL) this->owner->AddRef();
 memset(this->name, 0, sizeof(this->name));
 _InterlockedIncrement(&g_inputObjectCount);
}

// The caller's description of the controllers (0x114 bytes): the count of controllers, the name
// and the groups of inputs wanted, each a list of item descriptions (CControllerItem.hpp).
// Layout: stand-in (the items are typed as bytes where they are item descriptions)
struct ControllerGroup {
	DWORD unused_0x00;
	DWORD key;           // the first argument of slot 6 of the device source
	DWORD kindAndIndex;           // the second
	UINT  itemCount;          // 0x0C
	BYTE * items;             // 0x10 itemCount descriptions of 0x5C bytes
};
struct ControllerInit {
	DWORD dwSize;             // 0x114
	int   controllers;        // 0x04
	UINT  groupCount;         // 0x08
	ControllerGroup * groups;   // 0x0C
	char  name[0x104];        // 0x10
};

// Address: 0x00165090
// Status: matching
// Slot 8: adds an item (with a reference of its own) to the list at the back.
HRESULT __stdcall CController::AddItem(CControllerItem * item) {
	if (this->initialized != 0) {
		if (item != NULL) {
			item->AddRef();
			this->items.push_back(item);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00165100
// Status: matching
// Symbol: ?resize@?$vector@UControllerRecord@@V?$allocator@UControllerRecord@@@std@@@std@@QAEXI@Z

// Address: 0x00165130
// Status: matching
// Quality: stand-in (the description's size and the stride of the item descriptions are numbers where sizeof is plainly meant, and an empty else stands at the end)
// One result and one return (the failures break out, the undo follows the loop): that puts source in edi after the
// already-initialized test.
// Slot 3, Initialize: takes the device source and the description of the controllers, makes
// the devices (slot 6 of the source) and from them the items (slots 4 and 7/8 of the object);
// any failure undoes it (slots 10 and 6 with NULL) and leaves the object uninitialized.
HRESULT __stdcall CController::Configure(IUnknown * source, ControllerInit * init) {
	HRESULT hr;
	if (this->initialized != 0) {
		hr = CO_E_ALREADYINITIALIZED;
	} else {
		if (source != NULL && init != NULL && init->dwSize == 0x114) {
			this->initialized = (DWORD)source;
			this->controllerCount = init->controllers;
			lstrcpyA((char *)this->name, init->name);
			this->records.resize(init->controllers);
			hr = 1;
			for (UINT group = 0; group < init->groupCount; group++) {
				IUnknown * device;
				ControllerGroup * g = &init->groups[group];
				hr = ((CInputManager *)source)->FindDevice((void *)g->key, g->kindAndIndex, (IInputDevice * *)&device);
				if (hr >= 0) {
					hr = this->AddDevice(device);
					if (device != NULL) {
						device->Release();
						device = NULL;
					}
					if (hr == 0) {
						for (UINT n = 0; n < g->itemCount; n++) {
							IUnknown * item;
							hr = this->CreateItem((ControllerItemDescription *)(g->items + n * 0x5C), &item);
							if (hr < 0) {
								break;
							}
							hr = this->AddItem((CControllerItem *)item);
							if (item != NULL) {
								item->Release();
								item = NULL;
							}
							if (hr < 0) {
								break;
							}
						}
					}
					if (hr < 0) {
						break;
					}
				} else {
					hr = 1;
				}
			}
			if (hr < 0) {
				this->RemoveItem(NULL);
				this->RemoveDevice(NULL);
				this->initialized = 0;
			} else {
			}
		} else {
			hr = E_INVALIDARG;
		}
	}
	return hr;
}

extern const IID IID_CController;

// Defined behind its first user: QueryInterface waits a pass for it and comes out behind the vector's size(), as
// in the image.
// Layout: stand-in (the inline helper is defined behind its users, only to delay the function that first calls it)
static inline bool SameIID(const IID * a, const IID * b) {
	return a == b ? true : !memcmp(a, b, sizeof(IID));
}
