// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/DeviceObject.cpp
MUSASHI, object 0x00165350-0x0016556E: the description of one object (button or axis) of a
device of the input wrapper, CDeviceObject, see DeviceObject.hpp.

Evidence for the edges. The vtable 0x001E1FE4 lists 0x00165450 (QueryInterface), the shared
AddRef 0x00177FE0, Release 0x00165570 and the slots 0x00165350 to 0x00165420, ending with the
scalar deleting destructor 0x00165530; the constructor 0x001654E0 is between. Release 0x00165570
is one body for four classes. The copy the image keeps is the first function of the next object,
CInputTracker's (CInputTracker.cpp); this class's copy heads this object.
Below, 0x001652E0 is slot 4 of the controller object (Controller.cpp).

The vtable is the compiler's: the class has virtual functions in slot order and a virtual
destructor, whose scalar deleting destructor (0x00165530) holds the inlined destructor body.
*/

#include "DeviceObject.hpp"

// AddRef: the shared library body 0x00177FE0.
ULONG __stdcall CDeviceObject::AddRef() {
	return _InterlockedIncrement((long *)&refCnt);
}

// Release: the last reference deletes the object. Folded into the identical Release of the next
// object's class (0x00165570).
ULONG __stdcall CDeviceObject::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00165350
// Status: matching
// Sets the description (0x13C bytes) of the object.
HRESULT __stdcall CDeviceObject::SetDescription(const DIDeviceObjectInstance * description) {
	if (description != NULL) {
		this->object = *description;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00165380
// Status: matching
// Gives the two values at +0x0C and +0x10 (each only when asked for).
HRESULT __stdcall CDeviceObject::GetValues(DWORD * first, DWORD * second) {
	if (first != NULL) {
		*first = this->firstValue;
	}
	if (second != NULL) {
		*second = this->secondValue;
	}
	return S_OK;
}

// Address: 0x001653B0
// Status: matching
// Copies the name of the object (tszName of the description), cut to size - 1 characters.
HRESULT __stdcall CDeviceObject::CopyName(char * name, UINT size) {
	if (name != NULL && size != 0) {
		if (size > 1) {
			strncpy(name, this->object.tszName, size - 1);
		}
		name[size - 1] = '\0';
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00165400
// Status: matching
HRESULT __stdcall CDeviceObject::SetValues(DWORD first, DWORD second) {
	this->firstValue = first;
	this->secondValue = second;
	return S_OK;
}

// Address: 0x00165420
// Status: matching
// Hands out the description; the caller's dwSize must be 0x13C.
HRESULT __stdcall CDeviceObject::GetDescription(DIDeviceObjectInstance * description) {
	if (description != NULL && description->dwSize == 0x13C) {
		*description = this->object;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00165450
// Status: matching
// QueryInterface: IUnknown and the interface id of the class give the object itself, anything
// else goes to the object it was made for. One result variable and a single return, as in the
// other QueryInterface functions of the input wrapper (ClassFactory.hpp).
HRESULT __stdcall CDeviceObject::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CDeviceObject)) {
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

// Address: 0x001654E0
// Status: matching
CDeviceObject::CDeviceObject(IUnknown * owner)
 : owner(owner), refCnt(1), firstValue(0), secondValue(0) {
	if (owner != NULL) {
		owner->AddRef();
	}
	memset(&this->object, 0, sizeof(this->object));
	_InterlockedIncrement(&g_inputObjectCount);
}

// Address: 0x00165530
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it; the destructor's own copy,
// which nothing calls, is left out by the linker.
CDeviceObject::~CDeviceObject() {
	if (owner != NULL) {
		owner->Release();
		owner = NULL;
	}
	_InterlockedDecrement(&g_inputObjectCount);
}

extern const IID IID_CDeviceObject;

