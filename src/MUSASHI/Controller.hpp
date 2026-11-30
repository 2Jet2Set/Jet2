/* JSRF Decompilation: MUSASHI/Controller.hpp
Declarations for Controller.cpp (MUSASHI, 0x00163CD0-0x0016508B): the controller object
CController (vtable 0x001E19E0, 18 slots) of the input wrapper, and the STL instances it uses.

The object sits above the device list of DirectInputWrapper (CInputDevice devices, vtable
0x001E1968) and keeps, per controller index, a list of objects of its own (the list at
+0x128) and the last states read (a vector of 0x18 byte records at +0x134). Like the rest of
the wrapper it is a COM style object: the methods are __stdcall members (the object is the
first stack argument). This header declares it as a view with a hand vtable struct, which
the other units call through; Controller.cpp defines the class with its virtual slots so
that its constructor and destructor store the vtable the compiler emits.

The STL instances are Dinkumware's: std::vector<CInputDevice *> (empty allocator at +0, first
at +4, last at +8, end at +0xC), std::list of controller objects and std::vector of ControllerRecord.
*/

#ifndef CONTROLLER_HPP
#define CONTROLLER_HPP

#include "DirectInputWrapper.hpp"
#include <list>

struct CController;
struct ControllerInit;
#include "ControllerItemTypes.hpp"
struct ControllerRecord;
typedef std::list<CControllerItem *> ItemList;
typedef ItemList::iterator ItemListIt;
typedef std::vector<ControllerRecord> RecordVector;
typedef std::vector<CInputDevice *> DeviceVector;

// ---- the STL instances ----

// A record of the state of one controller (0x18 bytes).
struct ControllerRecord {
	int   value;       // the value of largest magnitude
	DWORD held;
	DWORD signal;
	DWORD repeat;
	void * userData_MAYBE;
	DWORD userValue_MAYBE;
	// Layout: stand-in (placement new of the record's own: the vector's helpers that construct records then wait for
	// it as they do in the original, where the list's node asks for the global one first; the code is the same)
	template<class T> void * operator new(size_t, T * where) { return where; }
	template<class T> void operator delete(void *, T *) {}
};

extern const IID IID_CController;     // the IID of CController

// ---- the controller object ----

// A request handed to FillRequest: the size (0x1C), what to fetch (bits 0-3: one field of the
// records, bit 4: the list) and the masks of the controllers that have a value.
struct ControllerRequest {
	DWORD size;       // 0x1C
	DWORD flags;      // 0x04
	DWORD masks[4];   // 0x08
	void * list;      // 0x18
};

#include "CController.hpp"

// The wave format of the sound and stream objects
#include <xtl.h>

#endif
