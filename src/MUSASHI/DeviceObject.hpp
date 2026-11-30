/* JSRF Decompilation: MUSASHI/DeviceObject.hpp
Declarations for DeviceObject.cpp (MUSASHI, 0x00165350-0x0016556E): the description of one
object (a button or an axis) of a device of the input wrapper, CDeviceObject (vtable 0x001E1FE4).

The class is in CDeviceObject.hpp, which the device includes.
*/

#ifndef DEVICEOBJECT_HPP
#define DEVICEOBJECT_HPP

#include <string.h>
#include "CGamepad.hpp"

extern const IID IID_CDeviceObject;     // the interface id of CDeviceObject
extern LONG g_inputObjectCount;          // the number of device objects alive

#include "CDeviceObject.hpp"

#endif
