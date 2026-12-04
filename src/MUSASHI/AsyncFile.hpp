/* JSRF Decompilation: MUSASHI/AsyncFile.hpp
Declarations for AsyncFile.cpp (MUSASHI, from 0x00178C40): the asynchronous file object of
the sound library, vtable 0x001E406C (11 slots), and the four slots of the plain file object
CBufferedFile (CBufferedFile.hpp) that sit between its functions.

The object is the file object with overlapped reads: the same members up to +0x13C, then the
byte count of the last read (+0x13C, set by the completion routine 0x00178E40), an event object
(+0x140) and the OVERLAPPED structure of the read (+0x144, 0x14 bytes; its hEvent member is
the object itself, which the completion routine takes it back from). Its slots 5, 6, 7 and 9 and
the QueryInterface and Release are the bodies of the file object (the same code, folded by the
linker); the open (slot 3), the read (slot 4), the name (slot 8, into which the file object's
folds) and the destructor are its own.
*/

#ifndef ASYNCFILE_HPP
#define ASYNCFILE_HPP

#include "CBufferedFile.hpp"

// The event object (made by MakeNamedEvent); only the slots used here.
// Layout: stand-in (a second declaration of CEventGroup's slots, with other names and argument types)
struct __declspec(novtable) IEventGroup {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;
	virtual ULONG __stdcall AddRef() = 0;
	virtual ULONG __stdcall Release() = 0;
	virtual HRESULT __stdcall MakeEvent_MAYBE() = 0;
	virtual HRESULT __stdcall GetEvent_MAYBE() = 0;
	virtual HRESULT __stdcall Wait(DWORD timeout, DWORD b) = 0;     // 0x14 wait
	virtual HRESULT __stdcall SetEventTree(DWORD a) = 0;                    // 0x18 set
	virtual HRESULT __stdcall ResetEventTree(DWORD a) = 0;                    // 0x1C reset
};

extern "C" HRESULT __stdcall MakeNamedEvent(DWORD a, DWORD b, DWORD c, DWORD d, IEventGroup * * out, DWORD e);
extern char g_failedFileName[];        // [.data] the name of the file that could not be opened

#include "CAsyncFile.hpp"

// The completion routine of the overlapped reads (0x00178E40).
void __stdcall ReadCompleted(DWORD error, DWORD bytes, OVERLAPPED * overlapped);

#endif
