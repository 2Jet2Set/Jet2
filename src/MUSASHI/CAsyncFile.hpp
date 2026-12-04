/* JSRF Decompilation: MUSASHI/CAsyncFile.hpp
The asynchronous file object of the sound library (vtable 0x001E406C, 0x158 bytes, AsyncFile): the members of the
file object CBufferedFile up to +0x13C, then the byte count of the last read, an event object and the OVERLAPPED of the
read. The windowed stream (CWindowedStream) makes one for the stream it wraps. */

#ifndef CASYNCFILE_HPP
#define CASYNCFILE_HPP

#include "CBufferedFile.hpp"

// Layout: stand-in (a second spelling of E_INVALIDARG for this class's folded copies)
#define E_INVALIDARG_ 0x80070057L
#ifndef CO_E_NOTINITIALIZED
#endif

struct IEventGroup;

#pragma pack(push, 4)
// The interface of CAsyncFile: its virtual members without the destructor.
struct __declspec(novtable) IAsyncFile {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;
	virtual ULONG __stdcall AddRef() = 0;
	virtual ULONG __stdcall Release() = 0;
	virtual HRESULT __stdcall Open(const char * path) = 0;
	virtual HRESULT __stdcall Read(void * buffer, DWORD count, DWORD * done, DWORD flags) = 0;
	virtual HRESULT __stdcall Seek(int offset, DWORD origin) = 0;
	virtual HRESULT __stdcall GetPosition(ULONGLONG * position) = 0;
	virtual HRESULT __stdcall GetLength(ULONGLONG * length) = 0;
	virtual HRESULT __stdcall GetName(char * name, DWORD size) = 0;
	virtual HRESULT __stdcall SetLength(ULONGLONG * length) = 0;
};

struct CAsyncFile : public IAsyncFile {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) {          // shared body 0x00176C10
		HRESULT hr;
		if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IBufferedFile)) {
			*ppvObject = this;
			this->AddRef();
			hr = S_OK;
		} else if (this->outer != NULL) {
			hr = this->outer->QueryInterface(*riid, ppvObject);
		} else {
			*ppvObject = NULL;
			hr = E_NOINTERFACE;
		}
		return hr;
	}
	virtual ULONG __stdcall AddRef();                                    // folded into 0x00177FE0
	virtual ULONG __stdcall Release();                                   // folded into 0x001766A0
	virtual HRESULT __stdcall Open(const char * path);                  // slot 3: opens the file for overlapped reads
	virtual HRESULT __stdcall Read(void * buffer, DWORD count, DWORD * done, DWORD flags);   // slot 4: reads
	virtual HRESULT __stdcall Seek(int offset, DWORD origin);           // slot 5, folded into 0x00178D80
	virtual HRESULT __stdcall GetPosition(ULONGLONG * position);        // slot 6, folded into 0x00176800
	virtual HRESULT __stdcall GetLength(ULONGLONG * length);            // slot 7, folded into 0x00178E00
	virtual HRESULT __stdcall GetName(char * name, DWORD size);            // slot 8: 0x001791C0
	virtual HRESULT __stdcall SetLength(ULONGLONG * length);            // slot 9, folded into 0x00179210
	virtual ~CAsyncFile();                                                    // slot 10: 0x00179330 scalar deleting destructor

	CAsyncFile(IUnknown * outer);                                             // 0x001792C0
	HRESULT __stdcall ReadOverlapped(ULONGLONG * start, void * buffer, DWORD count, DWORD * done);   // starts an overlapped read

	IUnknown * outer;        // 0x04
	ULONG refCnt;            // 0x08
	HANDLE file;             // 0x0C
	Offset64 size;       // 0x10
	Offset64 position;   // 0x18
	BYTE * buffer;           // 0x20
	DWORD blockSize;         // 0x24
	Offset64 blockStart; // 0x28
	Offset64 blockEnd;   // 0x30
	char path[0x104];        // 0x38
	DWORD transferred;       // 0x13C bytes delivered by the last overlapped read
	IEventGroup * event;      // 0x140
	OVERLAPPED overlapped;   // 0x144
};
#pragma pack(pop)

#endif
