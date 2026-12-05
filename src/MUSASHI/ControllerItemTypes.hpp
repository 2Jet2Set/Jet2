/* JSRF Decompilation: MUSASHI/ControllerItemTypes.hpp
An input of a controller of the input wrapper (vtable 0x001E202C, CControllerItem): a button or a trigger/axis made
from one to eight device objects, which the controller object (CController) keeps in its list at +0x128 and reads
the state of. */

#ifndef CONTROLLERITEMTYPES_HPP
#define CONTROLLERITEMTYPES_HPP

#include "DirectInputWrapper.hpp"

#pragma intrinsic(_InterlockedIncrement)

// What the item is made from (0x5C bytes, copied in and out whole).
struct ControllerItemDescription {
	DWORD dwSize;           // 0x00 0x5C
	int   controller;       // 0x04 the controller index it belongs to
	DWORD repeatDelay;         // 0x08 auto repeat: frames before the first repeat
	DWORD repeatInterval;         // 0x0C auto repeat: frames between repeats
	int   deadZone;         // 0x10 scaled values up to this are 0
	int   limit;            // 0x14 scaled values from this on are 10000
	DWORD objects[8];       // 0x18 the device objects it reads (0 ends the list)
	BYTE  userData_MAYBE[0x20];   // 0x38
	DWORD userValue_MAYBE;         // 0x58
};

// The two pairs of values that SetRepeat sets and GetRepeat reads (0x18 bytes).
struct ControllerItemRepeat {
	DWORD dwSize;           // 0x18
	DWORD dwFlags;          // 1: the auto repeat times, 2: the dead zone and limit
	DWORD repeatDelay;
	DWORD repeatInterval;
	DWORD deadZone;
	DWORD limit;
};

// What GetState hands out.
struct ControllerItemState {
	int   value;            // the scaled value
	DWORD held;
	int   signal;
	DWORD repeat;
	BYTE * userData_MAYBE;
	DWORD userValue_MAYBE;
};

// The interface of CControllerItem: its virtual members without the destructor.
struct __declspec(novtable) IControllerItem {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;
	virtual ULONG __stdcall AddRef() = 0;
	virtual ULONG __stdcall Release() = 0;
	virtual HRESULT __stdcall SetDescription(const ControllerItemDescription * description) = 0;
	virtual HRESULT __stdcall SetRepeat(const ControllerItemRepeat * repeat) = 0;
	virtual HRESULT __stdcall GetRepeat(ControllerItemRepeat * repeat) = 0;
	virtual HRESULT __stdcall GetState(ControllerItemState * state) = 0;
	virtual HRESULT __stdcall GetDescription(ControllerItemDescription * description) = 0;
	virtual HRESULT __stdcall UpdateState(CInputDevice * device) = 0;
	virtual HRESULT __stdcall Clone(IUnknown * * out) = 0;
	virtual HRESULT __stdcall SetRepeatThreshold(DWORD threshold) = 0;
	virtual HRESULT __stdcall GetRepeatThreshold(DWORD * threshold) = 0;
};

struct CControllerItem : public IControllerItem {
	CControllerItem(IUnknown * owner);                                                  // 0x00166330
	virtual ~CControllerItem();                                                         // 0x001663A0 scalar deleting destructor

	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x001662A0
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG __stdcall Release();                                               // 0x00165E90
	virtual HRESULT __stdcall SetDescription(const ControllerItemDescription * description);
	virtual HRESULT __stdcall SetRepeat(const ControllerItemRepeat * repeat);
	virtual HRESULT __stdcall GetRepeat(ControllerItemRepeat * repeat);
	virtual HRESULT __stdcall GetState(ControllerItemState * state);
	virtual HRESULT __stdcall GetDescription(ControllerItemDescription * description);
	virtual HRESULT __stdcall UpdateState(CInputDevice * device);
	virtual HRESULT __stdcall Clone(IUnknown * * out);
	virtual HRESULT __stdcall SetRepeatThreshold(DWORD threshold);
	virtual HRESULT __stdcall GetRepeatThreshold(DWORD * threshold);

	IUnknown * owner;                  // 0x04 the controller object that made it, AddRef'ed
	ULONG refCnt;                      // 0x08
	int value;                         // 0x0C the scaled value, -10000 to 10000
	int held;                          // 0x10 frames held (negative in the frame after release)
	int repeat;                        // 0x14
	int threshold;                     // 0x18 the repeat threshold (default 0x14)
	int signal;                        // 0x1C 1 on a press and on a repeat, -1 on a release
	int raw;                           // 0x20 the raw value of the first object
	int rawLimit;                      // 0x24 its range
	DWORD reported;                    // 0x28 the objects that have reported in this update
	UINT count;                        // 0x2C the number of objects
	ControllerItemDescription description;   // 0x30
};

// The caller's description of the controllers (0x114 bytes): the count of controllers, the name
// and the groups of inputs wanted, each a list of item descriptions (CControllerItem.hpp).
struct ControllerGroup {
	DWORD unused_0x00;
	DWORD key;           // the first argument of slot 6 of the device source
	DWORD kindAndIndex;           // the second
	UINT  itemCount;          // 0x0C
	ControllerItemDescription * items; // 0x10 itemCount descriptions
};
struct ControllerInit {
	DWORD dwSize;             // 0x114
	int   controllers;        // 0x04
	UINT  groupCount;         // 0x08
	ControllerGroup * groups;   // 0x0C
	char  name[0x104];        // 0x10
};

#endif
