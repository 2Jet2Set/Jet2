/* JSRF Decompilation: MUSASHI/CEventGroup.hpp
Declarations for CEventGroup.cpp (MUSASHI, 0x00179A20-0x0017A5BF and the slot 8 function
0x0017A5C0 that lies beyond this unit): the named event group of the sound library, vtable
0x001E4130 (13 slots), made by the entry point MakeNamedEvent (unit_001795E0.cpp).

The object owns an event (like CEvent, Event.hpp), a name and a list of child
groups. The event is created by slot 3, the name is the optional event name; setting and
resetting the event can be passed on to the children (slots 6 and 7), the wait (slot 5)
collects the events of the whole tree and waits for any of them.
*/

#ifndef CEVENTGROUP_HPP
#define CEVENTGROUP_HPP

#include "Event.hpp"

extern const IID IID_CEventGroup;     // the interface id of the event group

struct CEventGroup;

struct CEventGroup {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00179A50
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release() {                                         // shared body 0x00165E90
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall MakeEvent(void * attributes, BOOL manualReset, BOOL initialState, const char * eventName);   // slot 3: creates the event
	virtual HRESULT __stdcall GetEvent(HANDLE * out);                       // slot 4: the handle
	virtual HRESULT __stdcall Wait(DWORD milliseconds, DWORD * which);  // slot 5: waits for the event or any event of the children
	virtual HRESULT __stdcall SetEventTree(DWORD recurse);                      // slot 6: sets the event (and the children's)
	virtual HRESULT __stdcall ResetEventTree(DWORD recurse);                      // slot 7: resets the event (and the children's)
	virtual HRESULT __stdcall AddChild(CEventGroup * child);                       // slot 8: adds a child (beyond this unit)
	virtual HRESULT __stdcall GetChild(const char * name, UINT index, CEventGroup * * out);   // slot 9: finds a child
	virtual HRESULT __stdcall RemoveChild(CEventGroup * child);               // slot 10: removes a child (all of them for NULL)
	virtual HRESULT __stdcall GetName(char * buffer, UINT size);           // slot 11: copies the name out
	virtual ~CEventGroup();                                                    // slot 12: 0x00179F80 scalar deleting destructor, 0x00179E50 destructor

	CEventGroup(IUnknown * outer);                                             // 0x0017A2A0
	void CollectHandles(std::vector<void *> * handles);                                   // 0x0017A3A0 collects the events of the tree

	IUnknown * outer;                // 0x04
	ULONG refCnt;                    // 0x08
	HANDLE event;                    // 0x0C
	std::vector<CEventGroup *> children;    // 0x10
	std::string name;                // 0x20
};

#endif
