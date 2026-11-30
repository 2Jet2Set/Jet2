/* JSRF Decompilation: MUSASHI/CDirectInput8.hpp
Declarations for CDirectInput8.cpp (MUSASHI, 0x001667D0-0x00166C9F): the manager of the input
wrapper, a DirectInput8 shaped object (vtable 0x001E21A0) that owns the four CGamepad objects
of the gamepad ports. The class has virtual functions in slot order: the compiler emits its vtable.
*/

#ifndef CDIRECTINPUT8_HPP
#define CDIRECTINPUT8_HPP

#include "CGamepad.hpp"

extern BOOL g_initDevicesDone;
extern const IID IID_IDirectInput8;     // the interface id of the manager

// The interface of CDirectInput8: its virtual members without the destructor.
struct __declspec(novtable) IDirectInput8Base {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * out) = 0;
	virtual ULONG __stdcall AddRef() = 0;
	virtual ULONG __stdcall Release() = 0;
	virtual HRESULT __stdcall GetController(const GamepadId * id, CGamepad * * out, IUnknown * outer) = 0;
	virtual HRESULT __stdcall EnumGamepads(DWORD type, LPDIENUMDEVICESCALLBACK callback, void * ref, DWORD flags) = 0;
	virtual HRESULT __stdcall GetDeviceStatus(DWORD a) = 0;
	virtual HRESULT __stdcall RunControlPanel(DWORD reserved1, DWORD reserved2) = 0;
	virtual HRESULT __stdcall MakeControllers(DWORD instance, DWORD version) = 0;
	virtual HRESULT __stdcall FindDevice(DWORD a, DWORD b, DWORD c) = 0;
	virtual HRESULT __stdcall EnumDevicesBySemantics(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e) = 0;
	virtual HRESULT __stdcall ConfigureDevices(DWORD a, DWORD b, DWORD c, DWORD d) = 0;
};

// The manager has virtual functions in slot order, so the compiler emits the vtable 0x001E21A0 as
// data with its relocations. Slots that share a body in the original (identical code folded)
// are separate functions here, defined inline as the same code (each named for its slot): the
// not-implemented stubs 0x001504B0 (one argument) and 0x001526D0 (three arguments) of other
// objects, and the CGamepad's 0x00167CB0 and 0x00167CC0. AddRef is the shared library body
// 0x00177FE0. The scalar deleting destructor 0x00166C80 is generated with the vtable and calls
// the destructor 0x00166B50.
struct CDirectInput8 : public IDirectInput8Base {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * out);              // 0x00 0x00166BA0 QueryInterface
	virtual ULONG   __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // 0x04 0x00177FE0
	virtual ULONG   __stdcall Release();                                            // 0x08 0x001667D0 Release
	virtual HRESULT __stdcall GetController(const GamepadId * id, CGamepad * * out, IUnknown * outer);   // 0x0C 0x00166940 (CreateDevice)
	virtual HRESULT __stdcall EnumGamepads(DWORD type, LPDIENUMDEVICESCALLBACK callback, void * ref, DWORD flags);   // 0x10 EnumDevices
	virtual HRESULT __stdcall GetDeviceStatus(DWORD a) { return E_NOTIMPL; }                       // 0x14 (0x001504B0)
	virtual HRESULT __stdcall RunControlPanel(DWORD reserved1, DWORD reserved2) { return E_NOTIMPL; }              // 0x18 (0x00167CB0)
	virtual HRESULT __stdcall MakeControllers(DWORD instance, DWORD version);                  // 0x1C 0x00166800 Initialize
	virtual HRESULT __stdcall FindDevice(DWORD a, DWORD b, DWORD c) { return E_NOTIMPL; }     // 0x20 (0x001526D0)
	virtual HRESULT __stdcall EnumDevicesBySemantics(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e);  // 0x24 0x00166B40 not implemented
	virtual HRESULT __stdcall ConfigureDevices(DWORD a, DWORD b, DWORD c, DWORD d) { return E_NOTIMPL; }   // 0x28 (0x00167CC0)
	virtual ~CDirectInput8();                                                             // 0x2C: 0x00166B50, scalar deleting destructor 0x00166C80

	CDirectInput8(IUnknown * outer);                                              // 0x00166C30

	IUnknown * outer;                 // 0x04 the object it was created from (AddRef'ed)
	ULONG refCnt;                     // 0x08
	DWORD version;                    // 0x0C the DirectInput version it was initialized with (0 before)
	DWORD instance;                      // 0x10 the first argument of the initialization
	DWORD flags_MAYBE;                   // 0x14 zeroed by the constructor, nothing else uses it
	CGamepad * gamepads[4];      // 0x18 one per gamepad port
};

#endif
