/* JSRF Decompilation: MUSASHI/CMemoryStream.hpp
Declarations for CMemoryStream.cpp (MUSASHI, from 0x00174C20): the memory stream of the sound
library, the object that the class factory CMemoryStreamFactory (CWave) makes.

It is a COM style object with two bases: the stream interface of 18 slots (vtable 0x001E3EA8, the
primary base, at +0) and a second interface of four slots (vtable 0x001E3E98, at +4) that hands out
the buffer. The compiler made the adjustor thunks of the second vtable for QueryInterface and
Release (0x00175BB0 and 0x00175BA0; AddRef's is the one at 0x00168FF0). Both bases are
pure interfaces, so the data starts at +8 and the 64 bit members are aligned. The methods are
__stdcall members (the object is the first stack argument).

The stream holds a buffer (+0x10) that the caller hands in or that it allocates (state 3), with the
capacity, the length of the data and the position as 64 bit numbers, loop parameters, the byte that
fills silence and a list of ranges that are silent.
*/

#ifndef CMEMORYSTREAM_HPP
#define CMEMORYSTREAM_HPP

#include "ClassFactory.hpp"
#include "Controller.hpp"
#include <list>

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

void * __cdecl operator new(size_t);

extern LONG g_memStreamCount;          // [.data] the number of memory streams alive
extern const IID IID_IMemoryStream;     // the interface id of the stream (CMemoryStream)
extern const IID IID_IMemoryBuffer;     // the interface id of the second interface

// flags of the stream (+0x30)
#define STREAM_GROWABLE 1          // the buffer may be reallocated to a larger size

// flags of the requests of Read and Write
#define XMO_LOOP    0x04           // wrap at the end of the loop and go on
#define XMO_REWIND  0x08           // read from the start
#define XMO_FILL    0x10           // fill what is not delivered with silence (read), or fill instead of copy (write)
#define XMO_STREAM  0x20           // the other side is a stream object, not a pointer

// The parameters block of SetParams and GetParams (0x28 bytes); flags select the members.
struct StreamParams {
	DWORD size;            // 0x00 0x28
	DWORD flags;           // 0x04 1 readStart, 2 limit, 4 loopCount, 8 loopStart, 0x10 loopEnd, 0x20 silence, 0x40 loopIndex, 0x80 blockAlign
	DWORD readStart_MAYBE;   // 0x08 stream +0x50
	DWORD limit;           // 0x0C stream +0x58 (the end of the readable data; zero means the length)
	DWORD loopCount;       // 0x10 stream +0x38 (-1 loops forever)
	DWORD loopStart;       // 0x14 stream +0x40
	DWORD loopEnd;         // 0x18 stream +0x48 (zero means the length)
	DWORD loopIndex;       // 0x1C stream +0x3C
	BYTE  silence;         // 0x20 stream +0x60
	DWORD blockAlign;      // 0x24 stream +0x64
};

// ---- the range list ----

// A silent range of the stream: bytes from start up to end read as the fill byte. CFileStream hands the same
// range to this class and to the looping stream, so the bounds are the union that one copies whole.
struct SilentRange {
	ULARGE_INTEGER start;  // 0x00
	ULARGE_INTEGER end;    // 0x08
	BYTE           fill;   // 0x10
};

typedef std::list<SilentRange> SilentRangeList;
typedef SilentRangeList::iterator SilentRangeIt;

// ---- the interfaces ----

// The second interface (vtable 0x001E3E98): IUnknown and the buffer.
struct __declspec(novtable) IMemoryBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;   // 0x00175BB0 thunk
	virtual ULONG __stdcall AddRef() = 0;                                               // 0x00168FF0 thunk
	virtual ULONG __stdcall Release() = 0;                                              // 0x00175BA0 thunk
	virtual HRESULT __stdcall GetBuffer(void * * data, DWORD * capacity);            // slot 3: the buffer and its size
};

// The stream interface (vtable 0x001E3EA8, 18 slots).
struct __declspec(novtable) IMemoryStream {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;
	virtual ULONG __stdcall AddRef() = 0;
	virtual ULONG __stdcall Release() = 0;
	virtual HRESULT __stdcall InitStream(void * buffer, DWORD size) = 0;                                // slot 3
	virtual HRESULT __stdcall ReadData(void * dest, DWORD size, DWORD * done, DWORD flags) = 0;       // slot 4
	virtual HRESULT __stdcall WriteData(const void * source, DWORD size, DWORD * written, DWORD flags) = 0;   // slot 5
	virtual HRESULT __stdcall Seek(LONG offset, DWORD origin) = 0;                                // slot 6
	virtual HRESULT __stdcall GetPosition(ULONGLONG * position) = 0;                                     // slot 7
	virtual HRESULT __stdcall GetLength(ULONGLONG * length) = 0;                                       // slot 8
	virtual HRESULT __stdcall SetLength(ULONGLONG * length) = 0;                                       // slot 9
	virtual HRESULT __stdcall EnsureLength(ULONGLONG * length) = 0;                                       // slot 10
	virtual HRESULT __stdcall ShrinkToLength() = 0;                                                         // slot 11
	virtual HRESULT __stdcall SetStreamParams(StreamParams * params) = 0;                                // slot 12
	virtual HRESULT __stdcall GetStreamParams(StreamParams * params) = 0;                                // slot 13
	virtual HRESULT __stdcall AddRange(SilentRange * range) = 0;                                                  // slot 14
	virtual HRESULT __stdcall RemoveRange(SilentRange * range) = 0;                                                  // slot 15
	virtual HRESULT __stdcall Clone(IUnknown * * out) = 0;                                                  // slot 16
};

// The two IUnknown slots of both interfaces, as the sound system's (CSoundSystemBase). It has no
// vtable and no data of its own; the count the two slots work on is the class's.
// Layout: stand-in (a base without data whose AddRef and Release reach the derived class's count through a cast, only to order the second vtable's thunks)
struct __declspec(novtable) CMemoryStreamBase : public IMemoryStream, public IMemoryBuffer {
	virtual ULONG __stdcall AddRef();                                                 // 0x00174C20
	virtual ULONG __stdcall Release();                                                // 0x00174C40
};

// The object (0x78 bytes).
struct CMemoryStream : public CMemoryStreamBase {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x001753D0
	virtual HRESULT __stdcall InitStream(void * buffer, DWORD size);
	virtual HRESULT __stdcall ReadData(void * dest, DWORD size, DWORD * done, DWORD flags);
	virtual HRESULT __stdcall WriteData(const void * source, DWORD size, DWORD * written, DWORD flags);
	virtual HRESULT __stdcall Seek(LONG offset, DWORD origin);
	virtual HRESULT __stdcall GetPosition(ULONGLONG * position);
	virtual HRESULT __stdcall GetLength(ULONGLONG * length);
	virtual HRESULT __stdcall SetLength(ULONGLONG * length);
	virtual HRESULT __stdcall EnsureLength(ULONGLONG * length);
	virtual HRESULT __stdcall ShrinkToLength();
	virtual HRESULT __stdcall SetStreamParams(StreamParams * params);
	virtual HRESULT __stdcall GetStreamParams(StreamParams * params);
	virtual HRESULT __stdcall AddRange(SilentRange * range);
	virtual HRESULT __stdcall RemoveRange(SilentRange * range);
	virtual HRESULT __stdcall Clone(IUnknown * * out);
	virtual ~CMemoryStream();                                                          // slot 17: 0x00175C90 scalar deleting destructor

	CMemoryStream(IUnknown * outer);                                                   // 0x00175BC0

	HRESULT __stdcall ReadToMemory(void * dest, DWORD size, DWORD * done, DWORD limit);         // read into memory
	HRESULT __stdcall ReadToStream(IMemoryStream * dest, DWORD size, DWORD * done, DWORD limit);   // read into a stream

	IUnknown *    outer;            // 0x08
	LONG          refCnt;           // 0x0C
	BYTE *        data;            // 0x10 the buffer
	DWORD         unused_0x14;
	ULONGLONG     capacity;         // 0x18 the size of the buffer (all ones for a buffer of unknown size)
	ULONGLONG     length;           // 0x20 the length of the data
	ULONGLONG     position;         // 0x28
	DWORD         flags;            // 0x30 STREAM_GROWABLE
	DWORD         state;            // 0x34 0 not initialized, 1 buffer of the caller, 3 buffer made here
	DWORD         loopCount;        // 0x38 -1 loops forever
	DWORD         loopIndex;        // 0x3C
	ULONGLONG     loopStart;        // 0x40
	ULONGLONG     loopEnd;          // 0x48 zero means the length
	ULONGLONG     readStart_MAYBE;  // 0x50
	ULONGLONG     limit;            // 0x58 the end of the readable data, zero means the length
	BYTE          silence;          // 0x60 the byte that fills silence
	DWORD         blockAlign;       // 0x64
	SilentRangeList ranges;           // 0x68 the silent ranges
	DWORD         unused_0x74;
};

#endif
