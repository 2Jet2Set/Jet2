/* JSRF Decompilation: MUSASHI/CInputManager.hpp
The manager of the input wrapper (vtable 0x001E1900, 0x4C bytes, CInputManager and the objects in front of it): it
enumerates the devices through IDirectInput8, makes a device object (CInputDevice) for each and a controller object
(CController) for each description it is given. The virtual functions are in slot order. Slots 5, 9 and 15 are
defined in the device's object; AddRef is the shared library body 0x00177FE0, here inline; the virtual destructor
(0x00160C30) gives the scalar deleting destructor 0x00160EA0 in slot 18. */

#ifndef CONTROLLERCOM_MAYBE_HPP
#define CONTROLLERCOM_MAYBE_HPP

#include "DirectInputWrapper.hpp"
#include "ControllerCOM_MAYBEInterface.hpp"

#pragma intrinsic(_InterlockedIncrement)

struct CController;
struct TrackerInfo;

struct CInputManager : IInputManager {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);                // 0x00160080 slot 0
	virtual ULONG   __stdcall AddRef();           // 0x00177FE0 slot 1
	virtual ULONG   __stdcall Release();                                                            // 0x0015FD40 slot 2
	virtual HRESULT __stdcall Initialize(DWORD instance, DWORD window, DWORD unused);            // slot 3
	virtual HRESULT __stdcall SetEnumInterval(UINT interval);                                          // slot 4
	virtual HRESULT __stdcall PollDevices(UINT * deviceCount, UINT * objectCount);                 // slot 5
	virtual HRESULT __stdcall FindDevice(void * key, UINT kindAndIndex, IInputDevice * * out);    // slot 6
	virtual HRESULT __stdcall RemoveDevice(IUnknown * device);                                      // slot 7
	virtual HRESULT __stdcall CreateController(void * entry, DWORD * out);                              // slot 8
	virtual HRESULT __stdcall AddObject(CController * controller);                                   // slot 9
	virtual HRESULT __stdcall GetObjectAt(UINT index, IUnknown * * out);                           // slot 10
	virtual HRESULT __stdcall RemoveObject(IUnknown * object);                                      // slot 11
	virtual HRESULT __stdcall ShowControlPanel();                                                       // slot 12
	virtual HRESULT __stdcall CountDevicesOfType(UINT type, UINT * count);                                // slot 13
	virtual HRESULT __stdcall SetDevicesRepeatThreshold(DWORD threshold);                                          // slot 14
	virtual HRESULT __stdcall CreateControllers(ControllerSetup * setup);                            // slot 15
	virtual HRESULT __stdcall Shutdown();                                                       // slot 16
	virtual HRESULT __stdcall GetTrackerInfo(DWORD index, TrackerInfo * info);                           // slot 17
	virtual ~CInputManager();                                                                 // slot 18

	CInputManager(IUnknown * owner);                                                          // 0x001616F0
	HRESULT __stdcall EnumerateDevices();
	HRESULT __stdcall Update();
	HRESULT __stdcall FindDeviceByName(char * name, BYTE index, IInputDevice * * out);                  // 0x00160200
	HRESULT __stdcall FindDeviceByProductId(const IID * guid, BYTE index, IInputDevice * * out);             // 0x00160270
	HRESULT __stdcall FindDeviceByType(UINT type, BYTE index, IInputDevice * * out);                    // 0x00160310

	IUnknown *            owner;      // 0x04 the argument of the constructor, AddRef'ed
	ULONG                 refCnt;     // 0x08
	DWORD                 instance;   // 0x0C the instance given to Initialize
	DWORD                 window;     // 0x10 the owner window given to Initialize (parent of the control panel)
	UINT                  enumInterval;   // 0x14 device re-enumeration interval, 0 = never
	UINT                  framesSinceEnum;   // 0x18 frames since the last enumeration
	DWORD                 unused_0x1C;
	DWORD                 unused_0x20;
	IDirectInput8 *       directInput;   // 0x24 the interface that enumerates the devices
	std::vector<DevicePtr> devices;    // 0x28
	std::vector<CController *> controllers;   // 0x38
	ControllerSetup * setup;   // 0x48
};

#endif
