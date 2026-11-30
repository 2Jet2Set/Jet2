/* JSRF Decompilation: MUSASHI/CInputClassFactory.hpp
Declarations for CInputClassFactory.cpp (MUSASHI, 0x001664D0-0x001667CC): the class
factory and the entry points of the input wrapper (vtable 0x001E20A0).
*/

#ifndef CINPUTCLASSFACTORY_HPP
#define CINPUTCLASSFACTORY_HPP

#include "ClassFactory.hpp"

extern const IID CLSID_DirectInput8;     // the class id of the input wrapper
extern LONG g_inputFactoryLocks;          // the number of locks of the class factory

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The class factory of the input wrapper (vtable 0x001E20A0: QueryInterface 0x00179350, AddRef
// 0x00177FE0, Release 0x001664D0, CreateInstance 0x00166520, LockServer 0x00166630 and the
// scalar deleting destructor 0x00166500). It has virtual functions in slot order, so the
// compiler emits the vtable as data with its relocations. QueryInterface and AddRef are shared
// library bodies in the original (one for every class of this shape, also the sound factory's);
// AddRef is defined here, inline, as the same code; QueryInterface is only declared (its vtable
// entry refers to the library body). Release is one
// body with the sound factory's. The destructor has nothing to do.
struct CInputClassFactory {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00179350, not defined here
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG __stdcall Release();                                          // 0x001664D0
	virtual HRESULT __stdcall CreateInstance(IUnknown * outer, const IID * riid, void * * out);   // CreateInstance
	virtual HRESULT __stdcall LockServer(BOOL lock);                          // LockServer
	virtual ~CInputClassFactory();                                                    // 0x00166500 scalar deleting destructor

	CInputClassFactory();

	IUnknown * outer;      // 0x04 (never set: the factory is made without an outer object)
	ULONG refCnt;          // 0x08
};

// The creation function that CreateInstance calls (0x00166590): constructs the manager.
HRESULT __stdcall NewManager(IUnknown * outer, IUnknown * * out);

HRESULT __stdcall GetInputClassObject(const IID * clsid, const IID * riid, void * * out);
HRESULT __stdcall CreateInputObject(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out);
HRESULT __stdcall CreateInputWrapperManager(DWORD instance, DWORD version, const IID * riid, void * * out, IUnknown * outer);

#endif
