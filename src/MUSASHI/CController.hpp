/* JSRF Decompilation: MUSASHI/CController.hpp
The controller object of the input wrapper (vtable 0x001E19E0, 18 slots, Controller): the manager
(CInputManager) makes one per description it is given; it keeps the devices, the list items and the records of
the controllers. */

#ifndef CCONTROLLER_HPP
#define CCONTROLLER_HPP

#include "Controller.hpp"

#pragma intrinsic(_InterlockedIncrement)

struct ControllerInit;

struct CController {
	// IUnknown (AddRef is the shared library body 0x00177FE0, defined here as the same code)
	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);                      // 0x00163DB0
	virtual ULONG   __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG   __stdcall Release();                                                           // 0x00163B90
	virtual HRESULT __stdcall Configure(IUnknown * source, ControllerInit * init);          // 0x00165130
	virtual HRESULT __stdcall AddDevice(CInputDevice * device);                                  // 0x001652E0
	virtual HRESULT __stdcall GetDevice(DWORD key, UINT kindAndIndex, CInputDevice * * out);    // 0x00164080
	virtual HRESULT __stdcall RemoveDevice(CInputDevice * device);                                 // 0x00164900
	virtual HRESULT __stdcall CreateItem(ControllerItemDescription * entry, IUnknown ** out);                    // 0x00163BC0
	virtual HRESULT __stdcall AddItem(CControllerItem * item);                                   // 0x00165090
	virtual HRESULT __stdcall GetItem(int controller, UINT index, CControllerItem * * out);      // 0x001641E0
	virtual HRESULT __stdcall RemoveItem(CControllerItem * item);                                   // 0x001647B0
	virtual HRESULT __stdcall OfferDevices();                                                      // 0x001642D0
	virtual HRESULT __stdcall SetControllerRepeat(int controller, const ControllerItemRepeat * param);                          // 0x001644C0
	virtual HRESULT __stdcall GetControllerRepeat(int controller, ControllerItemRepeat * param);                          // 0x00164530
	virtual HRESULT __stdcall FillRequest(ControllerRequest * request);                                 // 0x001645B0
	virtual HRESULT __stdcall CreateItems(UINT count, ControllerItemDescription * entries, UINT * done);           // 0x00163CD0
	virtual HRESULT __stdcall GetItemDescriptions(UINT count, ControllerItemDescription * entries, UINT * done);           // 0x001646C0
	// slot 17: the scalar deleting destructor, written out
	virtual CController * Destroy(BYTE flags);                                               // 0x00164C00

	IUnknown *      owner;              // 0x004 the argument of the constructor, AddRef'ed
	ULONG           refCnt;             // 0x008
	DWORD           initialized;        // 0x00C not 0 once initialized
	BYTE            name[0x104];        // 0x010 the name of the controller set, from the init
	int             controllerCount;    // 0x114 the number of controllers
	DeviceVector devices;           // 0x118
	ItemList    items;              // 0x128
	RecordVector records;           // 0x134

	CController(IUnknown * owner);                                                                // 0x00164FD0
	~CController();                                                                               // 0x001649C0
	HRESULT __stdcall FindDeviceByName(char * name, BYTE index, CInputDevice * * out);                  // 0x00163EB0
	HRESULT __stdcall FindDeviceByProductId(IID * guid, BYTE index, CInputDevice * * out);                   // 0x00163F30
	HRESULT __stdcall FindDeviceByType(UINT type, BYTE index, CInputDevice * * out);                    // 0x00163FD0
	HRESULT __stdcall GetControllerState(int controller, ControllerRecord * out, int mode);                     // 0x00164350
};

#endif
