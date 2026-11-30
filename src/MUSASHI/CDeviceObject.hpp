/* JSRF Decompilation: MUSASHI/CDeviceObject.hpp
The description of one object (a button or an axis) of a device of the input wrapper (vtable 0x001E1FE4, 0x150
bytes, DeviceObject): the device (CInputDevice) makes one per object that its lower device enumerates and keeps
them in its third list. */

#ifndef CDEVICEOBJECT_HPP
#define CDEVICEOBJECT_HPP

#include "DirectInputWrapper.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

struct CDeviceObject {
	// IUnknown (AddRef is the shared library body 0x00177FE0, defined in DeviceObject.cpp as the same code)
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00165450
	virtual ULONG __stdcall AddRef();
	virtual ULONG __stdcall Release();                                               // folded into the next class's 0x00165570
	virtual HRESULT __stdcall SetDescription(const DIDeviceObjectInstance * description);
	virtual HRESULT __stdcall GetValues(DWORD * first, DWORD * second);
	virtual HRESULT __stdcall CopyName(char * name, UINT size);
	virtual HRESULT __stdcall SetValues(DWORD first, DWORD second);
	virtual HRESULT __stdcall GetDescription(DIDeviceObjectInstance * description);
	virtual ~CDeviceObject();                                                         // 0x00165530 scalar deleting destructor

	CDeviceObject(IUnknown * owner);                                                  // 0x001654E0

	IUnknown * owner;                      // 0x04 the object it was made for, AddRef'ed
	ULONG refCnt;                          // 0x08
	DWORD firstValue;                      // 0x0C, the first word of GetValues and SetValues
	DWORD secondValue;                     // 0x10
	DIDeviceObjectInstance object;     // 0x14 the description (0x13C bytes)
};

#endif
