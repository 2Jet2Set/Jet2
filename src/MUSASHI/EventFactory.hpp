/* JSRF Decompilation: MUSASHI/EventFactory.hpp
Declarations for EventFactory.cpp (MUSASHI, from 0x00179350): the class factory of vtable
0x001E40C4 (6 slots) of the sound library, with the functions that make the two classes it
creates. QueryInterface 0x00179350 is the library body shared by all class factories
(CInputClassFactory.hpp); the factory is the first object that uses it in the image.
*/

#ifndef EVENTFACTORY_HPP
#define EVENTFACTORY_HPP

#include "CBufferedFile.hpp"

extern const IID IID_CEvent;     // the interface id of the first class made by the factory (0x10 bytes)
extern const IID IID_CEventGroup;     // the interface id of the second class (0x3C bytes)

// The two classes the factory makes.
#include "Event.hpp"
#include "CEventGroup.hpp"

HRESULT __stdcall CreateEventObject(IUnknown * outer, IUnknown * * out);
HRESULT __stdcall CreateEventGroup(IUnknown * outer, IUnknown * * out);

// The factory (vtable 0x001E40C4: QueryInterface 0x00179350, AddRef 0x00177FE0, Release
// 0x001664D0, CreateInstance 0x00179400, LockServer 0x001795E0, scalar deleting destructor
// 0x001793E0).
struct CEventFactory {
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
	virtual HRESULT __stdcall LockServer(BOOL lock);                          // LockServer, not defined here
	virtual ~CEventFactory();                                                 // 0x001793E0 scalar deleting destructor

	CEventFactory();

	IUnknown * outer;       // 0x04
	ULONG refCnt;         // 0x08
};

#endif
