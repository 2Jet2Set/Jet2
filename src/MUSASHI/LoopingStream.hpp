/* JSRF Decompilation: MUSASHI/LoopingStream.hpp
Declarations for LoopingStream.cpp (MUSASHI, from 0x001772C0): the looping stream of the sound
library, vtable 0x001E3FE4 (15 slots), the class the factory CStreamFactory makes as its third.
It wraps a windowed stream (CWindowedStream, CWindowedStream.hpp) and turns it into a stream with
loops: a count of loops, the loop start and end, a block alignment and a byte that fills what
cannot be read. It also keeps a list of ranges of the stream that are read as a fill byte each.
*/

#ifndef LOOPINGSTREAM_HPP
#define LOOPINGSTREAM_HPP

#include "CWindowedStream.hpp"
#include "Controller.hpp"

extern const IID IID_CLoopingStream;     // the interface id of the looping stream (the third class of the factory CStreamFactory)


// A position in the stream (8 bytes): the whole value, or its two halves.
union StreamPos {
	ULONGLONG QuadPart;
	struct {
		DWORD LowPart;
		DWORD HighPart;
	};
};
// A range of the stream that is read as the byte `value` (24 bytes, copied with rep movsd).
struct FillRange {
	StreamPos start;  // 0x00
	StreamPos end;    // 0x08 0 means the end of the window
	BYTE value;          // 0x10
};

typedef std::list<FillRange> FillRangeList;
// The looping stream. QueryInterface answers IUnknown and its own interface id (0x001E3F54) and
// hands everything else to the outer object. The Release (0x0017B6A0, the same body as the
// others) is outside this unit.
struct CLoopingStream {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00177600
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release() {                                         // 0x0017B6A0
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall Open(const char * path);                  // slot 3: makes and opens the wrapped stream
	virtual HRESULT __stdcall Read(void * buffer, DWORD size, DWORD * done, DWORD flags);   // slot 4: reads
	virtual HRESULT __stdcall Seek(int offset, DWORD origin);           // slot 5
	virtual HRESULT __stdcall GetPosition(ULONGLONG * position);               // slot 6
	virtual HRESULT __stdcall GetLength(ULONGLONG * length);                 // slot 7
	virtual HRESULT __stdcall GetName(char * name, DWORD size);            // slot 8
	virtual HRESULT __stdcall SetLength(ULONGLONG * length);                 // slot 9
	virtual HRESULT __stdcall SetDescription(StreamDesc * desc);              // slot 10: sets the loop description
	virtual HRESULT __stdcall GetDescription(StreamDesc * desc);              // slot 11: gets it
	virtual HRESULT __stdcall AddRange(FillRange * range);              // slot 12: adds a range
	virtual HRESULT __stdcall RemoveRange(FillRange * range);              // slot 13: removes a range
	virtual ~CLoopingStream();                                                    // slot 14: 0x00177CE0 scalar deleting destructor

	CLoopingStream(IUnknown * outer);                                             // 0x00177C40

	HRESULT __stdcall ReadWithoutLoop(void * buffer, DWORD size, DWORD * done, DWORD flags);   // reads without looping

	IUnknown * outer;        // 0x04
	ULONG refCnt;            // 0x08
	CWindowedStream * inner;    // 0x0C the wrapped stream
	DWORD maxLoops;          // 0x10 -1 loops for ever
	DWORD loopStart;         // 0x14
	DWORD loopEnd;           // 0x18 0 means the end of the window
	DWORD loopCount;         // 0x1C the loops done
	DWORD align;             // 0x20 the block alignment
	BYTE silence;            // 0x24 the byte that fills
	FillRangeList ranges;    // 0x28 the ranges that are read as `value`
};

#endif
