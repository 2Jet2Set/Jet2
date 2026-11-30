/* JSRF Decompilation: MUSASHI/CWindowedStream.hpp
Declarations for CWindowedStream.cpp (MUSASHI, 0x00176D30-0x001772BF): the windowed stream of the
sound library, vtable 0x001E3FB0 (13 slots). It wraps a stream of the file object kind (the
0x158 byte object of the vtable 0x001E406C, made by the constructor of CAsyncFile, which has the slots of
CBufferedFile) and shows a part of it: the window [start, end) in bytes. Reads, seeks and the
position are clipped to the window. The looping stream CLoopingStream (LoopingStream.hpp) wraps
this class in turn.
*/

#ifndef CWINDOWEDSTREAM_HPP
#define CWINDOWEDSTREAM_HPP

#include "CBufferedFile.hpp"

extern const IID IID_CWindowedStream;     // the interface id of the windowed stream (the second class of the factory CStreamFactory)

// The object that holds the stream a windowed stream wraps
#include "CAsyncFile.hpp"

// The description handed to slots 10 and 11 of the windowed and the looping stream. Slots 10
// and 11 of the windowed stream accept the first 0x10 bytes only; the looping stream accepts
// both sizes. The flags say which members are valid.
struct StreamDesc {
	DWORD size;          // 0x00 0x10 or 0x28
	DWORD flags;         // 0x04 1 window start, 2 window end, 4 max loops, 8 loop start, 0x10 loop end, 0x20 silence, 0x40 loop count, 0x80 align
	DWORD windowStart;   // 0x08
	DWORD windowEnd;     // 0x0C
	DWORD maxLoops;      // 0x10
	DWORD loopStart;     // 0x14
	DWORD loopEnd;       // 0x18
	DWORD loopCount;     // 0x1C
	BYTE  silence;       // 0x20
	BYTE  pad_0x21[3];
	DWORD align;         // 0x24
};

// The first 0x10 bytes of the description, as the windowed stream takes them.
struct WindowDesc {
	DWORD size;          // 0x00 0x10
	DWORD flags;         // 0x04
	DWORD windowStart;   // 0x08
	DWORD windowEnd;     // 0x0C
};

// The windowed stream. QueryInterface answers IUnknown and its own interface id (0x001E3F34) and
// hands everything else to the outer object. The slots 7 and 8 are bodies shared with the
// looping stream, the file reader and the wave (CWave.hpp); here they are inline.
struct CWindowedStream {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00177190
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release() {                                         // shared body 0x00165E90
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall Open(const char * path);                  // slot 3: makes and opens the wrapped stream
	virtual HRESULT __stdcall Read(void * buffer, DWORD size, DWORD * done, DWORD flags);   // slot 4: reads
	virtual HRESULT __stdcall Seek(int offset, DWORD origin);           // slot 5: seeks
	virtual HRESULT __stdcall GetPosition(ULONGLONG * position);               // slot 6: position in the window
	virtual HRESULT __stdcall GetLength(ULONGLONG * length) { if (inner != NULL) return inner->GetLength(length); return CO_E_NOTINITIALIZED; }   // 0x001773E0
	virtual HRESULT __stdcall GetName(char * name, DWORD size) { if (inner != NULL) return inner->GetName(name, size); return CO_E_NOTINITIALIZED; }   // 0x00177400
	virtual HRESULT __stdcall SetLength(ULONGLONG * length);                 // slot 9
	virtual HRESULT __stdcall SetWindow(StreamDesc * desc);              // slot 10: sets the window
	virtual HRESULT __stdcall GetWindow(StreamDesc * desc);              // slot 11: gets the window
	virtual ~CWindowedStream();                                                    // slot 12: 0x00177220 scalar deleting destructor

	CWindowedStream(IUnknown * outer);                                             // 0x00177280

	IUnknown * outer;        // 0x04
	ULONG refCnt;            // 0x08
	CBufferedFile * inner;    // 0x0C the wrapped stream
	DWORD start;             // 0x10 the window start
	DWORD end;               // 0x14 the window end
};

#endif
