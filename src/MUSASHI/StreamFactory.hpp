/* JSRF Decompilation: MUSASHI/StreamFactory.hpp
Declarations for StreamFactory.cpp (MUSASHI, 0x00176150-0x0017669D): the class factory of the
stream objects of the sound library (vtable 0x001E3F1C) with the functions that make its four
object classes and the entry points that hand the factory out.
*/

#ifndef STREAMFACTORY_HPP
#define STREAMFACTORY_HPP

#include "CBufferedFile.hpp"
#include "CWindowedStream.hpp"
#include "LoopingStream.hpp"

extern const IID IID_CWindowedStream;     // the interface id of the second class made by the factory (0x18 bytes)
extern const IID IID_CLoopingStream;     // the interface id of the third class (0x34 bytes)
extern const IID CLSID_StreamFactory;     // the class id of the factory
extern LONG g_streamLockCount;          // the number of locks of the class factory
extern const IID IID_IFileStream;     // the interface id of the fourth class (0x14C bytes) and of the file reader of CWave

// The classes the factory makes besides the file object CBufferedFile (CBufferedFile.hpp): the
// windowed stream CWindowedStream (CWindowedStream.hpp), the looping stream CLoopingStream
// (LoopingStream.hpp) and the fourth class (vtable 0x001E4020, FileStream.hpp).
#include "FileStream.hpp"

BOOL __cdecl IsSameIID(const IID * a, const IID * b);     // 0x0015FA30, compares two interface ids

// The factory (vtable 0x001E3F1C: QueryInterface 0x00179350, AddRef 0x00177FE0, Release
// 0x001664D0, CreateInstance 0x00176170, LockServer 0x00176500, scalar deleting destructor
// 0x00176150). Virtual functions in slot order, so the compiler emits the vtable as data with
// its relocations; the shared bodies are the same as in the other factories (see
// CInputClassFactory.hpp), the destructor has nothing to do.
struct CStreamFactory {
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
	virtual ~CStreamFactory();                                                    // 0x00176150 scalar deleting destructor

	CStreamFactory();

	IUnknown * outer;       // 0x04
	ULONG refCnt;         // 0x08
};

// The creation functions CreateInstance calls (one per class).
HRESULT __stdcall CreateFileObject(IUnknown * outer, IUnknown * * out);     // the file object CBufferedFile
HRESULT __stdcall CreateWindowedStream(IUnknown * outer, IUnknown * * out);     // CWindowedStream
HRESULT __stdcall CreateLoopingStream(IUnknown * outer, IUnknown * * out);     // CLoopingStream
HRESULT __stdcall CreateStreamObject(IUnknown * outer, IUnknown * * out);     // CFileStream

HRESULT __stdcall GetClassFactory(const IID * clsid, const IID * riid, void * * out);
HRESULT __stdcall CreateInstanceOfClass(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out);
extern "C" HRESULT __stdcall OpenStream(DWORD a, const char * directory, const char * name, DWORD size, DWORD flags, IUnknown * * out, IUnknown * outer);

#endif
