/* JSRF Decompilation: MUSASHI/InputDeviceClasses.hpp
The input state tracker (vtable 0x001E2008, 0x950 bytes, CInputTracker) that a device of the input wrapper
(CInputDevice, CInputDevice) creates for itself at its +0x20: it copies the device state each frame and counts, per
key, button and axis, the frames it has been held. */

#ifndef INPUTDEVICECLASSES_HPP
#define INPUTDEVICECLASSES_HPP

#include "DirectInputWrapper.hpp"

#pragma intrinsic(_InterlockedIncrement)

struct CInputDevice;

#include "ControllerCOM_MAYBEInterface.hpp"

struct CInputTracker {
	// IUnknown (AddRef is the shared library body 0x00177FE0, defined in CInputTracker.cpp as the same code)
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00165D30
	virtual ULONG __stdcall AddRef();
	virtual ULONG __stdcall Release();                                               // 0x00165570
	virtual HRESULT __stdcall AttachDevice(CInputDevice * device);                    // slot 3 initialize
	virtual HRESULT __stdcall GetTrackerInfo(TrackerInfo * info);                   // slot 4
	virtual HRESULT __stdcall UpdateState(const void * state);                       // slot 5 update
	virtual HRESULT __stdcall SetRepeatThreshold(DWORD threshold);                          // slot 6
	virtual HRESULT __stdcall GetRepeatThreshold(DWORD * threshold);                        // slot 7
	virtual ~CInputTracker();                                                          // slot 8: 0x00165E50 scalar deleting destructor

	CInputTracker(IUnknown * owner);                                                   // 0x00165DC0

	HRESULT __stdcall TrackJoystick();                                                 // joystick update
	HRESULT __stdcall TrackKeyboard();                                                 // keyboard update
	HRESULT __stdcall TrackMouse();                                                 // mouse update

	IUnknown * owner;                      // 0x04 the device that made it, AddRef'ed
	ULONG refCnt;                          // 0x08
	CInputDevice * device;                 // 0x0C the device it tracks (0 before initialization)
	DWORD devType;                         // 0x10
	DeviceState state;                 // 0x14 the last state of the device
	int held[256];                         // 0x114 frames held, per key/button/axis
	int repeat[256];                       // 0x514 the same, restarted past the threshold
	DWORD dataSize;                        // 0x914 the size of the state of the device
	DWORD countersSize;                       // 0x918
	DIDeviceCaps caps;                    // 0x91C
	DWORD idleFrames;                      // 0x948 frames since anything changed
	int threshold;                         // 0x94C the repeat threshold (default 0x14)
};

#endif
