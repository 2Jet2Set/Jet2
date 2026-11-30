/* JSRF Decompilation: MUSASHI/CGamepad.hpp
Declarations for CGamepad.cpp (MUSASHI, 0x00166CA0-0x00167E6B): the controller object of
the input wrapper. It implements a DirectInput8 device (IDirectInputDevice8's slots, as in
DirectInputWrapper.hpp) on top of the Xbox's XInput: one CGamepad per gamepad port, created by the
manager of CDirectInput8.cpp. The vtable 0x001E3828 is not defined in source (the constructor
stores its address).

The object (0x480 bytes) keeps the DirectInput descriptions of the device (capabilities,
instance, data format), the XInput handle with its capabilities, the current and the previous
state in the DirectInput layout (DIJOYSTATE shaped: two axes, four POV values and 32 buttons
among 0x50 bytes) and, per axis, the range, deadzone and the object it belongs to.
*/

#ifndef CGAMEPAD_HPP
#define CGAMEPAD_HPP

#include <stdio.h>
#include "ClassFactory.hpp"

#define DIERR_NOTINITIALIZED 0x800401F0L
#define DIERR_OLDDIRECTINPUTVERSION 0x8007047EL
#define DIERR_NOTFOUND 0x80070002L

// The id of a device that the manager makes for its Initialize (0x10 bytes).
struct GamepadId {
	void * manager;
	WORD  index;       // the port plus one
	WORD  unused;
	DWORD pad_0x08[2];
};

// The range and deadzone of one axis (8 entries, one per axis of the data format).
struct AxisInfo {
	const DIDeviceObjectInstance * object;   // 0x00
	LONG min;                                    // 0x04 range
	LONG max;                                    // 0x08
	DWORD deadzone;                              // 0x0C in hundredths of a percent
};

// The state of the device in the DirectInput layout (0x50 bytes).
struct JoystickState {
	LONG  lX;              // 0x00 left stick
	LONG  lY;              // 0x04
	LONG  pad_0x08[4];
	LONG  lRx;             // 0x18 right stick
	LONG  lRy;             // 0x1C
	DWORD pov;             // 0x20 the direction in hundredths of degrees, -1 centered (rgdwPOV[0])
	DWORD povUnused[3];    // 0x24
	BYTE  buttons[32];     // 0x30
};

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

extern UINT g_directInputCount;

// The gamepad: IDirectInputDevice8's slots as virtual functions in slot order, so the compiler
// emits the vtable 0x001E3828 as data with its relocations. Slots that share a body in the
// original (identical code folded by the linker) are separate functions here, defined in
// CGamepad.cpp as the same code (each named for its slot): the slots 0x1C and 0x20 share the body
// 0x00167C90, the other not-implemented slots are 0x00167CB0/0x00167CC0 of this object or the
// stubs 0x001504B0 (one argument) and 0x001526D0 (three arguments) of other objects. AddRef is
// the shared library body 0x00177FE0. The scalar deleting destructor 0x00167E20 is generated
// with the vtable and holds the inline destructor.
struct CGamepad {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * out);                 // 0x00 0x00167CD0
	virtual ULONG   __stdcall AddRef();                                                       // 0x04 0x00177FE0
	virtual ULONG   __stdcall Release();                                                      // 0x08 0x00166CA0
	virtual HRESULT __stdcall CopyCapabilities(DIDeviceCaps * caps);                             // 0x0C GetCapabilities
	virtual HRESULT __stdcall ListObjects(LPDIENUMDEVICEOBJECTSCALLBACK callback, void * ref, DWORD flags);   // 0x10 EnumObjects
	virtual HRESULT __stdcall ReadProperty(const void * rguidProp, DIPropHeader * header);         // 0x14 GetProperty
	virtual HRESULT __stdcall WriteProperty(const void * rguidProp, const DIPropHeader * header);   // 0x18 SetProperty
	virtual HRESULT __stdcall Acquire();                                                 // 0x1C
	virtual HRESULT __stdcall Unacquire();                                                     // 0x20 Unacquire (0x00167C90)
	virtual HRESULT __stdcall CopyState(DWORD size, void * data);                          // 0x24 GetDeviceState
	virtual HRESULT __stdcall GetDeviceData(DWORD a, DWORD b, DWORD c, DWORD d);               // 0x28 not implemented
	virtual HRESULT __stdcall StoreDataFormat(const DIDataFormat * format);                  // 0x2C SetDataFormat
	virtual HRESULT __stdcall SetEventHandle(HANDLE event);                                     // 0x30 SetEventNotification
	virtual HRESULT __stdcall SetCooperativeLevel(DWORD a, DWORD b);                                 // 0x34
	virtual HRESULT __stdcall GetObjectInfo(DWORD a, DWORD b, DWORD c);                        // 0x38
	virtual HRESULT __stdcall CopyDeviceInfo(DIDeviceInstance * instance);                  // 0x3C GetDeviceInfo
	virtual HRESULT __stdcall RunControlPanel(DWORD reserved1, DWORD reserved2);                                 // 0x40 not implemented
	virtual HRESULT __stdcall OpenWithId(DWORD hinst, DWORD version, const GamepadId * id);   // 0x44 Initialize
	virtual HRESULT __stdcall CreateEffect(DWORD a, DWORD b, DWORD c, DWORD d);                   // 0x48 (0x00167CC0)
	virtual HRESULT __stdcall EnumEffects(DWORD a, DWORD b, DWORD c);                            // 0x4C (0x001526D0)
	virtual HRESULT __stdcall GetEffectInfo(DWORD a, DWORD b);                                     // 0x50 (0x00167CB0)
	virtual HRESULT __stdcall GetForceFeedbackState(DWORD a);                                              // 0x54 (0x001504B0)
	virtual HRESULT __stdcall SendForceFeedbackCommand(DWORD a);                                              // 0x58 (0x001504B0)
	virtual HRESULT __stdcall EnumCreatedEffectObjects(DWORD a, DWORD b, DWORD c);                            // 0x5C (0x001526D0)
	virtual HRESULT __stdcall Escape(DWORD a);                                              // 0x60 (0x001504B0)
	virtual HRESULT __stdcall PollState();                                                 // 0x64 Poll
	virtual HRESULT __stdcall SendDeviceData(DWORD a, DWORD b, DWORD c, DWORD d);                   // 0x68 (0x00167CC0)
	virtual HRESULT __stdcall EnumEffectsInFile(DWORD a, DWORD b, DWORD c, DWORD d);                   // 0x6C (0x00167CC0)
	virtual HRESULT __stdcall WriteEffectToFile(DWORD a, DWORD b, DWORD c, DWORD d);                   // 0x70 (0x00167CC0)
	virtual HRESULT __stdcall BuildActionMap(DWORD a, DWORD b, DWORD c);                            // 0x74 (0x001526D0)
	virtual HRESULT __stdcall SetActionMap(DWORD a, DWORD b, DWORD c);                            // 0x78 (0x001526D0)
	virtual HRESULT __stdcall GetImageInfo(DWORD a);                                              // 0x7C (0x001504B0)
	// 0x80: the scalar deleting destructor 0x00167E20. The destructor closes the XInput device,
	// lets go of the outer object and counts the object down.
	virtual ~CGamepad();

	CGamepad(IUnknown * outer);                                                   // 0x00167D60
	HRESULT __stdcall OpenDevice();                                               // 0x00166CD0 opens the device (not a slot)

	IUnknown * outer;                     // 0x04
	ULONG refCnt;                         // 0x08
	DWORD hinst_MAYBE;                       // 0x0C zeroed by the constructor, nothing else uses it
	DWORD version_MAYBE;                       // 0x10 zeroed by the constructor, nothing else uses it
	HANDLE handle;                        // 0x14 the XInput device (0 until the controller is opened)
	void * manager;                       // 0x18 the manager it belongs to (from the id passed to Initialize)
	UINT port;                            // 0x1C the gamepad port (index of the id minus one)
	UINT objectCount;                     // 0x20
	const DIDeviceObjectInstance * objects;   // 0x24 the table at 0x001E21D0
	HANDLE eventHandle;                   // 0x28
	HRESULT lastResult;                   // 0x2C
	DIDeviceCaps caps;                   // 0x30
	DIDeviceInstance instance;        // 0x5C
	DIDataFormat dataFormat;          // 0x2A0
	XINPUT_CAPABILITIES capabilities; // 0x2B8
	BYTE pad_0x2D1[3];
	JoystickState state;            // 0x2D4
	JoystickState previousState;    // 0x324
	AxisInfo axes[8];                 // 0x374
	XINPUT_FEEDBACK feedback[2];      // 0x3F4 [0] what was sent last, [1] what the game asks for (its rumble is at 0x47C)
};

extern const IID IID_IDirectInputDevice8;     // the interface id of the controller
extern const DIDeviceObjectInstance g_gamepadObjects[17];   // the objects of the device
extern const IID g_rumbleProperty;     // the property that the force feedback gain is set with

#endif
