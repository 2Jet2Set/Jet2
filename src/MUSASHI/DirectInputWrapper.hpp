/* JSRF Decompilation: MUSASHI/DirectInputWrapper.hpp
Declarations for DirectInputWrapper.cpp (MUSASHI, 0x00161780-0x001637A1): the input wrapper of the
library. It implements a DirectInput8 shaped interface of its own (the sizes of the structures
are those of DIDEVICEINSTANCE, DIDEVCAPS, DIDATAFORMAT, DIEFFECT and DIPROPRANGE, the slots
called on the lower device are those of IDirectInputDevice8, and the numbers are DIPROP_*,
DI8DEVTYPE_* and DIPH_* values), as COM objects with the usual three IUnknown slots.

Two classes live here: the manager CInputManager (vtable 0x001E1900, constructed by the
previous object) and the device object CInputDevice (vtable 0x001E1968, CInputDevice.hpp). The
manager is a view here with a hand vtable struct, which the other units call through. The methods
are __stdcall members, the object is the first stack argument.

The STL vectors are instances of Dinkumware's std::vector with an empty allocator at +0 (first
at +4, last at +8, end at +0xC). They are all std::vector<T>
specializations with separate element layouts:
std::vector<DIDeviceInstance> (the 0x244 byte DIDEVICEINSTANCE). The device object's lists are the real std::vector<IUnknown *>.
*/

#ifndef DIRECTINPUTWRAPPER_HPP
#define DIRECTINPUTWRAPPER_HPP

#include <string.h>
#include <stdlib.h>
#include <stddef.h>

// Layout: stand-in (every user of std::_Construct comes out one pass later in the original than with <new>'s
// placement new, as if that body were listed behind the instances of the templates; as a template it is. In
// the five objects with vectors that are out of order this puts them in place, and it moves no other function.
// The original's source for it is not known; the code is the same.)
#define __PLACEMENT_NEW_INLINE
template<class T> inline void * __cdecl operator new(size_t, T * where) { return where; }
template<class T> inline void __cdecl operator delete(void *, T *) {}

#include <vector>
#include <string>
#include <stdexcept>
#include <xtl.h>

// As declared by <new>: the deallocation function does not throw.
void __cdecl operator delete(void *) throw();

#define DIERR_OBJECTNOTFOUND    0x800710D8L

#define DIDEVTYPE_MOUSE         2
#define DIDEVTYPE_KEYBOARD      3
#define DIDEVTYPE_JOYSTICK      4
#define DI8DEVTYPE_MOUSE        0x12
#define DI8DEVTYPE_KEYBOARD     0x13
#define DI8DEVTYPE_JOYSTICK     0x14

struct CInputManager;
struct CInputDevice;

// DIDEVICEINSTANCE (ANSI): 0x244 bytes.
struct DIDeviceInstance {
	DWORD dwSize;
	IID   guidInstance;
	IID   guidProduct;
	DWORD dwDevType;
	char  tszInstanceName[260];
	char  tszProductName[260];
	IID   guidFFDriver;
	WORD  wUsagePage;
	WORD  wUsage;
};

// DIDEVCAPS: 0x2C bytes.
struct DIDeviceCaps {
	DWORD dwSize;
	DWORD dwFlags;
	DWORD dwDevType;
	DWORD dwAxes;
	DWORD dwButtons;
	DWORD dwPOVs;
	DWORD dwFFSamplePeriod;
	DWORD dwFFMinTimeResolution;
	DWORD dwFirmwareRevision;
	DWORD dwHardwareRevision;
	DWORD dwFFDriverVersion;
};

// DIDATAFORMAT: 0x18 bytes.
struct DIDataFormat {
	DWORD dwSize;
	DWORD dwObjSize;
	DWORD dwFlags;
	DWORD dwDataSize;
	DWORD dwNumObjs;
	void * rgodf;
};

// A device's state mapping: the size of the record, the number of offsets and the table of word offsets that
// PassStateToObjects reads.
struct StateMapping {
	DWORD size;
	DWORD count;
	const DWORD * offsets;
};

// The description of a device that the wrapper keeps and hands out (0x28C bytes): a size, the
// instance, the capabilities and the data format.
struct DeviceDescription {
	DWORD                dwSize;      // 0x28C
	DIDeviceInstance instance;    // 0x004
	DIDeviceCaps        caps;        // 0x248
	DIDataFormat     format;      // 0x274
};

// ---- the lower device ----

// The device that the wrapper sits on, with the layout of IDirectInputDevice8 (only the slots
// called here are typed).
struct IDirectInputDevice8;
// The description of one object (button or axis) of a device: DIDEVICEOBJECTINSTANCE, 0x13C bytes.
struct DIDeviceObjectInstance {
	DWORD dwSize;
	IID   guidType;
	DWORD dwOfs;
	DWORD dwType;
	DWORD dwFlags;
	char  tszName[260];
	DWORD dwFFMaxForce;
	DWORD dwFFForceResolution;
	WORD  wCollectionNumber;
	WORD  wDesignatorIndex;
	WORD  wUsagePage;
	WORD  wUsage;
	DWORD dwDimension;
	WORD  wExponent;
	WORD  wReserved;
};
typedef BOOL (__stdcall * LPDIENUMDEVICEOBJECTSCALLBACK)(const DIDeviceObjectInstance * object, void * ref);
// Layout: stand-in (a hand-made vtable with padded slots, cast over the gamepad where its class belongs)
struct IDirectInputDevice8Vtbl {
	HRESULT (__stdcall * QueryInterface)(IDirectInputDevice8 * self, const IID * riid, void * * ppvObject);
	ULONG   (__stdcall * AddRef)(IDirectInputDevice8 * self);
	ULONG   (__stdcall * Release)(IDirectInputDevice8 * self);
	HRESULT (__stdcall * GetCapabilities)(IDirectInputDevice8 * self, DIDeviceCaps * caps);                    // 0x0C
	HRESULT (__stdcall * EnumObjects)(IDirectInputDevice8 * self, LPDIENUMDEVICEOBJECTSCALLBACK callback, void * ref, DWORD flags); // 0x10
	HRESULT (__stdcall * GetProperty)(IDirectInputDevice8 * self, const void * rguidProp, void * header);       // 0x14
	HRESULT (__stdcall * SetProperty)(IDirectInputDevice8 * self, const void * rguidProp, const void * header); // 0x18
	HRESULT (__stdcall * Acquire)(IDirectInputDevice8 * self);                                                  // 0x1C
	HRESULT (__stdcall * Unacquire)(IDirectInputDevice8 * self);                                                // 0x20
	HRESULT (__stdcall * GetDeviceState)(IDirectInputDevice8 * self, DWORD size, void * data);                  // 0x24
	void *  unused_0x28;                                                                                           // GetDeviceData
	HRESULT (__stdcall * SetDataFormat)(IDirectInputDevice8 * self, const DIDataFormat * format);           // 0x2C
	void *  unused_0x30;                                                                                           // SetEventNotification
	HRESULT (__stdcall * SetCooperativeLevel)(IDirectInputDevice8 * self, DWORD hwnd, DWORD flags);             // 0x34
	void *  unused_0x38;                                                                                           // GetObjectInfo
	HRESULT (__stdcall * GetDeviceInfo)(IDirectInputDevice8 * self, DIDeviceInstance * instance);           // 0x3C
	HRESULT (__stdcall * RunControlPanel)(IDirectInputDevice8 * self, DWORD hwnd, DWORD flags);                 // 0x40
	void *  unused_0x44;                                                                                           // Initialize
	HRESULT (__stdcall * CreateEffect)(IDirectInputDevice8 * self, const IID * rguid, const void * effect, IUnknown * * out, IUnknown * outer); // 0x48
	void *  pad_0x4C[6];                                                                                        // 0x4C-0x64
	HRESULT (__stdcall * Poll)(IDirectInputDevice8 * self);                                                     // 0x64
};
struct IDirectInputDevice8 {
	const IDirectInputDevice8Vtbl * vtbl;
};

// The element types of the manager's vectors: the name stays the real one in the units that
// read this header with a view of the device class under the same name.
#ifndef DEVICEPTR_DEFINED
#define DEVICEPTR_DEFINED
struct CInputDevice;
typedef CInputDevice * DevicePtr;
#endif
struct CController;

// ---- the vectors ----

// The iterator of the vector: a class wrapping the pointer (Dinkumware's _Ptrit, derived from an
// empty base), passed by value through its copy constructor.
struct RandomAccessIterator {
};
template<class T> struct PtrIt : RandomAccessIterator {
	T * current;
	PtrIt() { }
	PtrIt(T * p) : current(p) { }
	PtrIt(const PtrIt & other) : current(other.current) { }
	T * base() const { return current; }
	PtrIt operator+(int n) const { return PtrIt(current + n); }
	PtrIt operator-(int n) const { return PtrIt(current - n); }
};

// The category tag of the pointer type: an empty class passed by value.
struct PtrCategory {
};
// std::_Uninitialized_copy of 4 byte elements (one library body for every such vector, defined in
// Thread.cpp). C++ linkage: under /GX VC7 treats an extern "C" callee as non-throwing and
// drops the try block of _Insert_n around it.
DWORD * __cdecl _Uninit_copy(PtrIt<DWORD> from, PtrIt<DWORD> to, DWORD * dest, void * alloc, PtrCategory category);
IUnknown ** __cdecl _Uninit_copy(PtrIt<IUnknown *> from, PtrIt<IUnknown *> to, IUnknown ** dest, void * alloc, PtrCategory category);

// Functions of the previous object
HRESULT __stdcall CreateDeviceObject(CInputManager * con, const IID * instance, CInputDevice * * device, IUnknown * outer);
HRESULT __stdcall ReadDevices(CInputManager * con, UINT * count);
HRESULT __stdcall ReadObjects(CInputManager * con, UINT * count);

extern "C" void __cdecl _Uninit_fill_n(void * dest, UINT count, const void * value, void * vector, PtrCategory category);

// ---- the manager ----

BOOL __stdcall AppendDeviceInstance(DIDeviceInstance * instance, std::vector<DIDeviceInstance> * list);   // 0x001618D0

struct CInputManager;
struct CInputDevice;

// The interface above the devices, as far as it is used here (the IDirectInput8 layout).
struct IDirectInput8;
typedef BOOL (__stdcall * LPDIENUMDEVICESCALLBACK)(DIDeviceInstance * instance, void * ref);
// Layout: stand-in (a hand-made vtable with padded slots, cast over the DirectInput object where its class belongs)
struct IDirectInput8Vtbl {
	void * pad_0x00[3];
	HRESULT (__stdcall * CreateDevice)(IDirectInput8 * self, const IID * rguid, IDirectInputDevice8 * * out, IUnknown * outer);         // 0x0C
	HRESULT (__stdcall * EnumDevices)(IDirectInput8 * self, DWORD devType, LPDIENUMDEVICESCALLBACK callback, void * ref, DWORD flags);   // 0x10
	void * unused_0x14;                                                                                                                  // GetDeviceStatus
	HRESULT (__stdcall * RunControlPanel)(IDirectInput8 * self, DWORD hwnd, DWORD flags);                                              // 0x18
};
struct IDirectInput8 {
	const IDirectInput8Vtbl * vtbl;
};

// A description of the controllers wanted: 0xC bytes, followed by the entries of 0x114 bytes.
struct ControllerInit;
struct ControllerSetup {
	DWORD size;      // 0x0C
	UINT  count;     // 0x04
	ControllerInit * entries;  // 0x08 count entries of 0x114 bytes
};

#include "CInputManager.hpp"

// ---- the device object (vtable 0x001E1968) ----

extern const IID IID_IInputDevice;     // the interface id of CInputDevice
extern const IID GUID_Spring;     // the ids of the effect types (the standard force feedback ones)
extern const IID GUID_SawtoothDown;
extern const IID GUID_SawtoothUp;
extern const IID GUID_Triangle;
extern const IID GUID_RampForce;
extern const IID GUID_ConstantForce;
extern const DIDataFormat g_joystickDataFormat;   // the data format of the joystick state
extern const StateMapping g_joystickStateMapping;       // a description (0xC, 0x50, table) copied to stateMapping
extern LONG g_inputObjectCount;                      // the number of device objects alive

extern DWORD g_mouseAxisOffsets[3];      // the offsets of the axes of a mouse
extern DWORD g_joystickAxisOffsets[6];      // the offsets of the axes of a joystick

struct DIPropHeader {
	DWORD dwSize;
	DWORD dwHeaderSize;
	DWORD dwObj;
	DWORD dwHow;
};
struct DIPropDword {
	DIPropHeader diph;
	DWORD dwData;
};
struct DIPropRange {
	DIPropHeader diph;
	LONG lMin;
	LONG lMax;
};

// DIEFFECT: 0x38 bytes.
struct DIEffect {
	DWORD  dwSize;
	DWORD  dwFlags;
	DWORD  dwDuration;
	DWORD  dwSamplePeriod;
	DWORD  dwGain;
	DWORD  dwTriggerButton;
	DWORD  dwTriggerRepeatInterval;
	DWORD  cAxes;
	DWORD * rgdwAxes;
	LONG * rglDirection;
	void * lpEnvelope;
	DWORD  cbTypeSpecificParams;
	void * lpvTypeSpecificParams;
	DWORD  dwStartDelay;
};

// DICONDITION (spring, damper...): 0x18 bytes, DIPERIODIC: 0x10 bytes.
struct DICondition {
	LONG  lOffset;
	LONG  lPositiveCoefficient;
	LONG  lNegativeCoefficient;
	DWORD dwPositiveSaturation;
	DWORD dwNegativeSaturation;
	LONG  lDeadBand;
};
struct DIPeriodic {
	DWORD dwMagnitude;
	LONG  lOffset;
	DWORD dwPhase;
	DWORD dwPeriod;
};

struct ForceEffectDescription { DWORD type; DWORD params[6]; };

// Interface payload slots used while enumerating and updating device objects.
// Layout: stand-in (a padded view of CDeviceObject and its vtable, cast over the real objects)
struct DeviceObjectViewVtbl {
 HRESULT (__stdcall * QueryInterface)(IUnknown *, const IID *, void **);
 ULONG (__stdcall * AddRef)(IUnknown *);
 ULONG (__stdcall * Release)(IUnknown *);
 void * pad_0x0C[3];
 HRESULT (__stdcall * SetValues)(IUnknown *, DWORD, DWORD);
 void * pad_0x1C[3];
 HRESULT (__stdcall * Download)(IUnknown *);
};
struct DeviceObjectView { const DeviceObjectViewVtbl * vtbl; BYTE pad_0x04[0x24]; int offset; DWORD type; BYTE pad_0x30[0x116]; WORD usage; };

// The object that the device creates for itself (its tracker, InputDeviceClasses.hpp)
struct CInputTracker;

// What CopyDeviceInfo hands out is copied from here.
union DeviceState {
	BYTE keys[256];                    // keyboard: one byte per key, 0x80 = down
	struct {                           // mouse (DIMOUSESTATE2)
		LONG axes[3];
		BYTE buttons[8];
	} mouse;
	struct {                           // joystick (DIJOYSTATE2 up to the buttons)
		LONG  axes[6];
		LONG  sliders[2];
		DWORD pov[4];
		BYTE  buttons[32];
	} joystick;
};

#include "CInputDevice.hpp"

// ---- the rest of the object: the manager, the STL pieces and the exception classes ----

// The items of the manager's second list (0x3C): objects with the slot called by ReadObjects.
struct ControllerView;
// Layout: stand-in (a padded view of CController's vtable, cast over the real controllers)
struct ControllerViewVtbl {
	HRESULT (__stdcall * QueryInterface)(ControllerView * self, const IID * riid, void * * ppvObject);
	ULONG   (__stdcall * AddRef)(ControllerView * self);
	ULONG   (__stdcall * Release)(ControllerView * self);
	void *  pad_0x0C[8];
	HRESULT (__stdcall * OfferDevices)(ControllerView * self);   // 0x2C
};
struct ControllerView {
	const ControllerViewVtbl * vtbl;
};

#endif
