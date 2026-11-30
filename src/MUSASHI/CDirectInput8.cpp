/* JSRF Decompilation: MUSASHI/CDirectInput8.cpp
MUSASHI, 0x001667D0-0x00166C9F: the manager of the input wrapper (vtable 0x001E21A0), see
CDirectInput8.hpp.

Evidence for the edges. The class factory of the input wrapper (CInputClassFactory.cpp, vtable
0x001E20A0) makes this object through its helper 0x00166590, which calls the constructor
0x00166C30; that is a forward call, so the factory and the manager are different objects. The
manager calls the CGamepad constructor 0x00167D60 (from 0x00166800), again forward: the
CGamepad (CGamepad.cpp) is a different object too. The group destructor 0x00166B50,
constructor 0x00166C30 and scalar deleting destructor 0x00166C80 comes last in the object, as
the first constructor of a unit does, and the Release of the CGamepad follows at 0x00166CA0.
*/

#include "CDirectInput8.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// Address: 0x001667D0
// Status: matching
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CDirectInput8::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00166800
// Status: matching
// Initialize: makes the four gamepads (one per port) for the DirectInput version 0x800 and
// starts the XInput devices once. A failing allocation lets go of the ones made so far.
HRESULT __stdcall CDirectInput8::MakeControllers(DWORD instance, DWORD version) {
	HRESULT hr;
	if (this->version != 0) {
		hr = CO_E_ALREADYINITIALIZED;
	} else if (version == 0x800) {
		if (!g_initDevicesDone) {
			XInitDevices(0, NULL);
			g_initDevicesDone = TRUE;
		}
		UINT n;
		for (n = 0; n < 4; n++) {
			this->gamepads[n] = new CGamepad(NULL);
			if (this->gamepads[n] != NULL) {
				hr = S_OK;
			} else {
				hr = E_OUTOFMEMORY;
			}
			if (hr < 0) {
				break;
			}
		}
		if (hr >= 0) {
			this->instance = instance;
			this->version = 0x800;
		} else {
			for (int i = 0; i < 4; i++) {
				if (this->gamepads[i] != NULL) {
					this->gamepads[i]->Release();
					this->gamepads[i] = NULL;
				}
			}
		}
	} else {
		hr = (0x800 < version) ? DIERR_OLDDIRECTINPUTVERSION : E_FAIL;
	}
	return hr;
}

// Address: 0x00166940
// Status: matching
// CreateDevice: hands out the controller of an id that this manager made (the port is the id's
// index minus one), with a reference. The third argument (the outer object of DirectInput's
// CreateDevice) is not used; `ret 0x10` shows it. The port local is kept in a register across
// the AddRef call as in the original.
HRESULT __stdcall CDirectInput8::GetController(const GamepadId * id, CGamepad * * out, IUnknown * outer) {
	if (this->version != 0) {
		if (out != NULL && id->manager == this && id->index != 0) {
			UINT port = id->index - 1;
			CGamepad * controller = this->gamepads[port];
			if (controller != NULL) {
				controller->AddRef();
				*out = this->gamepads[port];
				return S_OK;
			}
		}
		return E_INVALIDARG;
	}
	return DIERR_NOTINITIALIZED;
}

// Address: 0x001669A0
// Status: matching
// EnumDevices: calls back with the description of each controller of the connected gamepads (all
// four when bit 0 of flags is clear), initializing it first when it was not yet; a controller that
// cannot be initialized because it is gone is skipped. The argument checks nest (their failures
// are laid out at the end), the id is cleared with memset, and the gamepads are indexed by port.
HRESULT __stdcall CDirectInput8::EnumGamepads(DWORD type, LPDIENUMDEVICESCALLBACK callback, void * ref, DWORD flags) {
	DIDeviceInstance instance;
	DWORD insertions;
	DWORD removals;
	if (this->version != 0) {
		if (callback != NULL) {
			if (!XGetDeviceChanges(&XDEVICE_TYPE_GAMEPAD_TABLE, &insertions, &removals)) {
				if (type != 0 && type != 4) {
					return S_OK;
				}
				DWORD devices = XGetDevices(&XDEVICE_TYPE_GAMEPAD_TABLE);
				HRESULT hr = S_OK;
				BOOL more = TRUE;
				for (UINT port = 0; port < 4; port++) {
					if ((flags & 1) != 0 && (devices & (1 << port)) == 0) {
						continue;
					}
					memset(&instance, 0, sizeof(instance));
					instance.dwSize = sizeof(instance);
					hr = this->gamepads[port]->CopyDeviceInfo(&instance);
					if (hr < 0) {
						GamepadId id;
						memset(&id, 0, sizeof(id));
						id.manager = this;
						id.index = (WORD)(port + 1);
						hr = this->gamepads[port]->OpenWithId(this->instance, this->version, &id);
						if (hr >= 0) {
							hr = this->gamepads[port]->CopyDeviceInfo(&instance);
						}
					}
					if (hr >= 0) {
						more = callback(&instance, ref);
					} else if (hr == DIERR_NOTINITIALIZED || hr == (HRESULT)0x8007048F) {
						hr = 1;
					}
					if (hr < 0 || more == 0) {
						break;
					}
				}
				return hr;
			}
			return E_FAIL;
		}
		return E_INVALIDARG;
	}
	return DIERR_NOTINITIALIZED;
}

// Address: 0x00166B40
// Status: matching
// Not implemented (five arguments).
HRESULT __stdcall CDirectInput8::EnumDevicesBySemantics(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e) {
	return E_NOTIMPL;
}

// Address: 0x00166C30
// Status: matching
CDirectInput8::CDirectInput8(IUnknown * outer)
 : outer(outer), refCnt(1), version(0), instance(0), flags_MAYBE(0) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	memset(this->gamepads, 0, sizeof(this->gamepads));
	_InterlockedIncrement((long *)&g_directInputCount);
}

// Address: 0x00166B50
// Status: matching
// Lets go of the gamepads and the outer object and counts the object down.
CDirectInput8::~CDirectInput8() {
	CGamepad * * p = this->gamepads;
	for (int i = 4; i != 0; i--) {
		if (*p != NULL) {
			(*p)->Release();
			*p = NULL;
		}
		p++;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement((long *)&g_directInputCount);
}

// Address: 0x00166BA0
// Status: matching
// QueryInterface: IUnknown and the interface of the manager give the object itself; anything
// else goes to the outer object. One result variable and a single return (docs/compiler.md,
// SameIID).
HRESULT __stdcall CDirectInput8::QueryInterface(const IID * riid, void * * out) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IDirectInput8)) {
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

// Address: 0x00166C80
// Status: matching
// CDirectInput8::`scalar_deleting_destructor', generated with the vtable (calls the destructor).

// Address: 0x00265188
UINT g_directInputCount = 0;

// The server lock count beside the object count; the factory's LockServer counts in g_inputFactoryLocks.
// Address: 0x0026518C
LONG g_directInputServerLocks_MAYBE = 0;

// Address: 0x00265190
BOOL g_initDevicesDone = 0;
