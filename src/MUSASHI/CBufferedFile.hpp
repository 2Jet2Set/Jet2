/* JSRF Decompilation: MUSASHI/CBufferedFile.hpp
Declarations for CBufferedFile.cpp (MUSASHI, from 0x001766A0): the file object of the sound
library, vtable 0x001E3F84 (11 slots), the class the wave file reader (CWave) reads its
RIFF file through. OpenStream (StreamFactory.cpp) makes it.

The object opens a file of the title (CreateFile, read only) and serves reads from a heap
buffer of one block (0x1000 bytes by default): a read inside the block is copied from it, any
other block is fetched with SetFilePointer and ReadFile first. Positions and sizes are 64 bit.
The slots 5, 7 and 9 (0x00178D80, 0x00178E00, 0x00179210) are elsewhere in the image, outside
this unit; they are declared here only so that the compiler emits the vtable.
*/

#ifndef CBUFFEREDFILE_HPP
#define CBUFFEREDFILE_HPP

#include <string.h>
#include "ClassFactory.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

extern LONG g_streamObjectCount;          // [.data] the number of file objects alive (all four classes of the factory)
extern const IID IID_IBufferedFile;     // the interface id of the file object

// The file object. QueryInterface answers IUnknown and its own interface id (0x001E3F64) and
// hands everything else to the outer object.
// A 64 bit offset that is also seen as its two halves.
union Offset64 {
	ULONGLONG value;
	struct {
		DWORD low;
		DWORD high;
	};
};

// The 64 bit members sit at 4 byte alignment (the object has a 4 byte vtable pointer at 0).
#pragma pack(push, 4)
// The interface of CBufferedFile: its virtual members without the destructor.
struct __declspec(novtable) IBufferedFile {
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

struct CBufferedFile : public IBufferedFile {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00176C10
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release();                                          // 0x001766A0
	virtual HRESULT __stdcall Open(const char * path);                  // slot 3: opens the file
	virtual HRESULT __stdcall Read(void * buffer, DWORD count, DWORD * done, DWORD flags);   // slot 4: reads
	virtual HRESULT __stdcall Seek(int offset, DWORD origin);           // slot 5, outside this unit
	virtual HRESULT __stdcall GetPosition(ULONGLONG * position);               // slot 6
	virtual HRESULT __stdcall GetLength(ULONGLONG * length);                 // slot 7, outside this unit
	virtual HRESULT __stdcall GetName(char * name, DWORD size);            // slot 8, folded into 0x001791C0
	virtual HRESULT __stdcall SetLength(ULONGLONG * length);                 // slot 9, outside this unit
	virtual ~CBufferedFile();                                                    // slot 10: 0x00176D10 scalar deleting destructor

	CBufferedFile(IUnknown * outer);                                             // 0x00176CA0

	IUnknown * outer;        // 0x04
	ULONG refCnt;            // 0x08
	HANDLE file;             // 0x0C -1 before the file is opened
	Offset64 size;       // 0x10 the size of the file
	Offset64 position;   // 0x18 the read position
	BYTE * buffer;           // 0x20 the block buffer (heap)
	DWORD blockSize;         // 0x24 0x1000
	Offset64 blockStart; // 0x28 the file offset of the block in the buffer
	Offset64 blockEnd;   // 0x30 the offset after the last byte read into it (0 when empty)
	char path[0x104];        // 0x38 the name the file was opened with
	DWORD unused_0x13C;         // 0x13C (never written by the code seen)
};
#pragma pack(pop)

#endif
