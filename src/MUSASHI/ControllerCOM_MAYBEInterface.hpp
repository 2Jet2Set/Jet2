/* JSRF Decompilation: MUSASHI/ControllerCOM_MAYBEInterface.hpp
The interfaces of the input wrapper's manager (CInputManager) and of its device objects (CInputDevice): their
virtual members without the destructor slot each class adds. The game makes the manager with CreateInputManager, opens a
device for each connected pad and reads its state through the tracker's description. */

#ifndef CONTROLLERCOM_MAYBEINTERFACE_HPP
#define CONTROLLERCOM_MAYBEINTERFACE_HPP

#include <xtl.h>

struct IDirectInputDevice8;
struct ForceEffectDescription;
struct DeviceDescription;
struct DeviceObjectView;
struct DIDeviceCaps;
struct DIDataFormat;
struct ControllerSetup;
struct CController;

// What GetTrackerInfo hands out: the type of the device, the size of the state and of the
// second buffer, and the arrays of the tracker.
struct TrackerInfo {
	DWORD devType;
	DWORD dataSize;
	DWORD countersSize;
	BYTE * state;
	int * held;
	int * repeat;
	DWORD idleFrames;
};

struct __declspec(novtable) IInputDevice {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;
	virtual ULONG   __stdcall AddRef() = 0;
	virtual ULONG   __stdcall Release() = 0;
	virtual HRESULT __stdcall Initialize(DWORD manager, DWORD window, IDirectInputDevice8 * device) = 0;
	virtual HRESULT __stdcall AddEffect(IUnknown * object) = 0;
	virtual HRESULT __stdcall GetEffect(int index, IUnknown * * out) = 0;
	virtual HRESULT __stdcall RemoveEffect(IUnknown * object) = 0;
	virtual HRESULT __stdcall CreateEffectFromDesc(ForceEffectDescription * desc, IUnknown * * out) = 0;
	virtual HRESULT __stdcall CreateDeviceEffect(const IID * rguid, const void * effect, IUnknown * * out, IUnknown * outer) = 0;
	virtual HRESULT __stdcall CopyDeviceInfo(DeviceDescription * out) = 0;
	virtual HRESULT __stdcall ReadDeviceState() = 0;
	virtual HRESULT __stdcall SetAxisRange(int axis, int min, int max) = 0;
	virtual HRESULT __stdcall ReacquireDevice() = 0;
	virtual HRESULT __stdcall NotImplemented(DWORD unused) = 0;
	virtual HRESULT __stdcall GetTrackerInfo(TrackerInfo * info) = 0;               // slot 14: the state
	virtual HRESULT __stdcall FindObject(UINT id, DWORD how, IUnknown * * out) = 0;
	virtual HRESULT __stdcall RemoveObject(DeviceObjectView * object) = 0;
	virtual HRESULT __stdcall AddObject(DeviceObjectView * object) = 0;
	virtual HRESULT __stdcall ApplyCooperativeLevel(DWORD hwnd, DWORD flags) = 0;
	virtual HRESULT __stdcall OpenControlPanel() = 0;
	virtual HRESULT __stdcall WriteProperty(const void * rguidProp, const void * header) = 0;   // slot 20: sets a property
	virtual HRESULT __stdcall ReadProperty(const void * rguidProp, void * header) = 0;
	virtual HRESULT __stdcall GetObjectValue(int object, DWORD * value, DWORD * range) = 0;
	virtual HRESULT __stdcall GetDeviceCaps(DWORD * devType, DIDeviceCaps * caps) = 0;
	virtual HRESULT __stdcall GetDataFormat(DIDataFormat * format) = 0;
	virtual HRESULT __stdcall SetRepeatThreshold(DWORD threshold) = 0;
	virtual HRESULT __stdcall GetRepeatThreshold(DWORD * threshold) = 0;
	virtual HRESULT __stdcall GetGranularity(DWORD * out) = 0;
};

struct __declspec(novtable) IInputManager {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;
	virtual ULONG   __stdcall AddRef() = 0;
	virtual ULONG   __stdcall Release() = 0;
	virtual HRESULT __stdcall Initialize(DWORD instance, DWORD window, DWORD unused) = 0;
	virtual HRESULT __stdcall SetEnumInterval(UINT interval) = 0;
	virtual HRESULT __stdcall PollDevices(UINT * deviceCount, UINT * objectCount) = 0;   // slot 5
	virtual HRESULT __stdcall FindDevice(void * key, UINT kindAndIndex, IInputDevice * * out) = 0;   // slot 6: a device
	virtual HRESULT __stdcall RemoveDevice(IUnknown * device) = 0;
	virtual HRESULT __stdcall CreateController(void * entry, DWORD * out) = 0;
	virtual HRESULT __stdcall AddObject(CController * controller) = 0;
	virtual HRESULT __stdcall GetObjectAt(UINT index, IUnknown * * out) = 0;
	virtual HRESULT __stdcall RemoveObject(IUnknown * object) = 0;
	virtual HRESULT __stdcall ShowControlPanel() = 0;
	virtual HRESULT __stdcall CountDevicesOfType(UINT type, UINT * count) = 0;
	virtual HRESULT __stdcall SetDevicesRepeatThreshold(DWORD threshold) = 0;
	virtual HRESULT __stdcall CreateControllers(ControllerSetup * setup) = 0;
	virtual HRESULT __stdcall Shutdown() = 0;
	virtual HRESULT __stdcall GetTrackerInfo(DWORD index, TrackerInfo * info) = 0;
};

// The entry point of the wrapper (DirectInput8Create shaped): makes the manager and initializes it.
HRESULT __stdcall CreateInputManager(DWORD instance, DWORD window, DWORD unused, IInputManager * * out, IUnknown * outer);   // 0x0015FCC0

#endif
