/* JSRF Decompilation: MUSASHI/CInputTracker.hpp
Declarations for CInputTracker.cpp (MUSASHI, 0x00165570-0x00165E8E): the input state tracker
CInputTracker (vtable 0x001E2008) that a device of the input wrapper (CInputDevice) creates for
itself (the device's +0x20). It copies the device state (keyboard, mouse or joystick, by the
device type) each frame and keeps, per key, button and axis, how many frames it has been held
(counted up from 1, the negative of the count in the frame after release, 0 when idle) and the
same count limited by the repeat threshold.

The class is in InputDeviceClasses.hpp, which the device includes.
*/

#ifndef CINPUTTRACKER_HPP
#define CINPUTTRACKER_HPP

#include "ClassFactory.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

extern const IID IID_CInputTracker;     // the interface id of CInputTracker
extern LONG g_inputObjectCount;          // the number of device objects alive

// The size of the second buffer for a device type (GetBufferSize).
HRESULT __stdcall GetBufferSize(DWORD type, DWORD * size);

#include "InputDeviceClasses.hpp"

#endif
