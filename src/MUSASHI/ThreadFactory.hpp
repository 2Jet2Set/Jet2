/* JSRF Decompilation: MUSASHI/ThreadFactory.hpp
Declarations for ThreadFactory.cpp (MUSASHI, 0x0017A610-0x0017A9AF): the class factory of
vtable 0x001E4190 (6 slots) of the sound library, the functions that make its two classes and
the entry points that hand the factory out.
*/

#ifndef THREADFACTORY_HPP
#define THREADFACTORY_HPP

#include "CBufferedFile.hpp"
#include "Thread.hpp"
#include "CAlertableThread.hpp"

extern const IID IID_CAlertableThread;     // the interface id of the second class (0x50 bytes, CAlertableThread)
extern const IID CLSID_ThreadFactory;     // the class id of the factory
extern LONG g_threadLockCount;          // the number of locks of the class factory


HRESULT __stdcall CreateThreadObject(IUnknown * outer, IUnknown * * out);
HRESULT __stdcall CreateAlertableThreadObject(IUnknown * outer, IUnknown * * out);

// The factory (vtable 0x001E4190: QueryInterface 0x00179350, AddRef 0x00177FE0, Release
// 0x001664D0, CreateInstance 0x0017A630, LockServer 0x0017A810, scalar deleting destructor
// 0x0017A610). Virtual functions in slot order, so the compiler emits the vtable as data with
// its relocations; the shared bodies are the same as in the other factories (see
// CInputClassFactory.hpp), the destructor has nothing to do.
struct CThreadFactory {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00179350, not defined here
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG __stdcall Release() {
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall CreateInstance(IUnknown * outer, const IID * riid, void * * out);   // CreateInstance
	virtual HRESULT __stdcall LockServer(BOOL lock);                          // LockServer
	virtual ~CThreadFactory();                                                 // 0x0017A610 scalar deleting destructor

	CThreadFactory();

	IUnknown * outer;       // 0x04
	ULONG refCnt;         // 0x08
};

HRESULT __stdcall GetThreadClassObject(const IID * clsid, const IID * riid, void * * out);
HRESULT __stdcall CreateThreadInstance(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out);
extern "C" HRESULT __stdcall StartAlertableThread(void * extra, AlertCallback callback, DWORD param, DWORD flags, IUnknown * * out, IUnknown * outer);

#endif
