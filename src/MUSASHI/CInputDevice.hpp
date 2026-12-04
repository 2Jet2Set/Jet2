/* JSRF Decompilation: MUSASHI/CInputDevice.hpp
A device of the input wrapper (vtable 0x001E1968, 29 slots, CInputDevice): a DirectInput8 shaped COM object around a
lower device (IDirectInputDevice8), with the instance, capabilities and data format of the device, its last state,
the tracker it makes for itself and the lists of the objects it hands out. The manager (CInputManager) makes
one per device it finds. */

#ifndef CINPUTDEVICE_HPP
#define CINPUTDEVICE_HPP

#include "DirectInputWrapper.hpp"
#include "ControllerCOM_MAYBEInterface.hpp"

#pragma intrinsic(_InterlockedIncrement)

struct CInputTracker;
struct TrackerInfo;

struct CInputDevice : IInputDevice {
	// IUnknown (AddRef is the shared library body 0x00177FE0, defined here as the same code)
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);                  // 0x00162A20
	virtual ULONG   __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG   __stdcall Release();                                                             // 0x00161C60
	virtual HRESULT __stdcall Initialize(DWORD manager, DWORD window, IDirectInputDevice8 * device);   // 0x001638D0
	virtual HRESULT __stdcall AddEffect(IUnknown * object);                                       // 0x00163B00
	virtual HRESULT __stdcall GetEffect(int index, IUnknown * * out);                             // 0x00162D10
	virtual HRESULT __stdcall RemoveEffect(IUnknown * object);                                       // 0x001630C0
	virtual HRESULT __stdcall CreateEffectFromDesc(ForceEffectDescription * desc, IUnknown * * out);                 // 0x00162AB0
	virtual HRESULT __stdcall CreateDeviceEffect(const IID * rguid, const void * effect, IUnknown * * out, IUnknown * outer); // 0x00161FF0
	virtual HRESULT __stdcall CopyDeviceInfo(DeviceDescription * out);                                    // 0x00161D30
	virtual HRESULT __stdcall ReadDeviceState();                                                        // 0x00162C60
	virtual HRESULT __stdcall SetAxisRange(int axis, int min, int max);                              // 0x00161E70
	virtual HRESULT __stdcall ReacquireDevice();                                                        // 0x00161DC0
	// slot 13 points at the shared E_NOTIMPL stub 0x001504B0 (one argument)
	virtual HRESULT __stdcall NotImplemented(DWORD unused) { return E_NOTIMPL; }
	virtual HRESULT __stdcall GetTrackerInfo(TrackerInfo * info);                                           // 0x00162490
	virtual HRESULT __stdcall FindObject(UINT id, DWORD how, IUnknown * * out);                    // 0x00162D80
	virtual HRESULT __stdcall RemoveObject(DeviceObjectView * object);                                       // 0x00163180
	virtual HRESULT __stdcall AddObject(DeviceObjectView * object);                                    // 0x00163B40
	virtual HRESULT __stdcall ApplyCooperativeLevel(DWORD hwnd, DWORD flags);                                 // 0x001624B0
	virtual HRESULT __stdcall OpenControlPanel();                                                        // 0x00162460
	virtual HRESULT __stdcall WriteProperty(const void * rguidProp, const void * header);            // 0x00162520
	virtual HRESULT __stdcall ReadProperty(const void * rguidProp, void * header);                   // 0x00162580
	virtual HRESULT __stdcall GetObjectValue(int object, DWORD * value, DWORD * range);                // 0x00162900
	virtual HRESULT __stdcall GetDeviceCaps(DWORD * devType, DIDeviceCaps * caps);                   // 0x00162960
	virtual HRESULT __stdcall GetDataFormat(DIDataFormat * format);                               // 0x00162990
	virtual HRESULT __stdcall SetRepeatThreshold(DWORD threshold);                                           // 0x001629C0
	virtual HRESULT __stdcall GetRepeatThreshold(DWORD * threshold);                                           // 0x001629E0
	virtual HRESULT __stdcall GetGranularity(DWORD * out);                                             // 0x00161F80
	// slot 28: the scalar deleting destructor, written out
	virtual CInputDevice * Destroy(BYTE flags);                                                 // 0x00163410

	IUnknown *            owner;       // 0x04 the argument of the constructor, AddRef'ed
	ULONG                 refCnt;      // 0x008
	DWORD                 manager;     // 0x0C set by Initialize (not 0 once initialized)
	DWORD                 window;      // 0x10 the window of the cooperative level
	// Layout: stand-in (a table pointer held as a DWORD, read through casts at byte offsets)
	DWORD                 stateMapping[3];   // 0x14 three words copied from a table by Initialize; the third addresses a table of word offsets that PassStateToObjects reads
	CInputTracker *        tracker;     // 0x20
	DeviceDescription        info;        // 0x024 the instance, capabilities and data format of the device
	DeviceState       state;       // 0x2B0
	IDirectInputDevice8 * native;      // 0x3B0
	std::vector<IUnknown *>              interfaceList_MAYBE;   // 0x3B4 only cleared, by the destructor
	DWORD                 cooperativeFlags;   // 0x3C4 the flags of the cooperative level
	std::vector<IUnknown *>              effects;   // 0x3C8 the effects added with AddEffect
	std::vector<DeviceObjectView *>       objects;   // 0x3D8 the objects of the device

	CInputDevice(IUnknown * owner);                                                                  // 0x001636D0
	~CInputDevice();                                                                                 // 0x00163240

	HRESULT __stdcall GetBufferSize(DWORD devType, DWORD * out);                                      // 0x00161C90
	HRESULT __stdcall GetAxisOffset(DIDeviceCaps * caps, UINT index, DWORD * out);                   // 0x00161CD0
	HRESULT __stdcall CreateRampForce(DWORD duration, DWORD directionX, DWORD start, DWORD end, IUnknown * * out);   // 0x00162010
	HRESULT __stdcall CreateConstantForce(DWORD duration, DWORD directionX, DWORD force, IUnknown * * out);   // 0x001620F0
	HRESULT __stdcall CreateSpringEffect(DWORD duration, DWORD axisOffset, DWORD offset, DWORD coefficient, IUnknown * * out);   // 0x001621C0
	HRESULT __stdcall CreatePeriodicEffect(const IID * guid, DWORD duration, DWORD angle, DWORD magnitude, DWORD offset, DWORD phase, DWORD period, IUnknown * * out); // 0x001622A0
	HRESULT __stdcall CreateSawtoothEffect(DWORD duration, DWORD direction, DWORD magnitude, DWORD offset, BOOL downward_MAYBE, DWORD period, IUnknown * * out); // 0x00162390
	HRESULT __stdcall CreateTriangleEffect(DWORD duration, DWORD direction, DWORD magnitude, DWORD offset, DWORD phase, DWORD period, IUnknown * * out); // 0x00162420
	HRESULT __stdcall GetKeyValue(int object, DWORD * value, DWORD * range);                        // 0x001625A0
	HRESULT __stdcall GetMouseValue(int object, DWORD * value, DWORD * range);                        // 0x001625F0
	HRESULT __stdcall GetJoystickValue(int object, DWORD * value, DWORD * range);                        // 0x001626C0
	HRESULT __stdcall PassStateToObjects();                                                                // 0x00162BC0
};

#endif
