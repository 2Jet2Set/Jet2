/* JSRF Decompilation: MUSASHI/CBufferedFile.cpp
MUSASHI, object from 0x001766A0: the file object of the sound library (vtable 0x001E3F84), see
CBufferedFile.hpp. This file holds the slots that live next to its constructor: Release
0x001766A0, open 0x001766D0, position 0x00176800, read 0x00176850, the name (folded into
CAsyncFile's 0x001791C0), the destructor
body 0x00176BB0, QueryInterface 0x00176C10, the constructor 0x00176CA0 and the scalar deleting
destructor 0x00176D10.

Evidence for the edges. The start: 0x00176150-0x0017669D is the class factory 0x001E3F1C with
the creation functions of four object classes and the entry points (StreamFactory.cpp); the
file object is the first one it makes (CreateInstance 0x00176280 calls the constructor
0x00176CA0, a forward call, so an object edge at the first function after the entry point
0x00176630). The vtable 0x001E3F84 has 11 slots: QueryInterface 0x00176C10, AddRef 0x00177FE0
(shared), Release 0x001766A0, 0x001766D0, 0x00176850, 0x00178D80 (outside), 0x00176800,
0x00178E00 (outside), 0x001791C0 (CAsyncFile's, into which this class's copy folds), 0x00179210
(outside) and the scalar deleting destructor 0x00176D10 (Release calls it through slot 10),
which calls the destructor body 0x00176BB0. The constructor
and the destructor body store the vtable. The next class starts at 0x00176D30 (vtable
0x001E3FB0, whose slot 2 is 0x00165E90): that function opens the stream of the 0x14C byte
object through a 0x158 byte object, and is not a method of this class. The object therefore
ends at 0x00176D2D.
*/

#include "CBufferedFile.hpp"

// Address: 0x001766A0
// Status: matching
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CBufferedFile::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		if (this != NULL) {
			delete this;
		}
		return 0;
	}
	return this->refCnt;
}

// Address: 0x001766D0
// Status: matching
// Opens the file for reading (CreateFile: read access, shared read, existing file), takes its
// size, allocates the block buffer and keeps the name. Win32 errors become HRESULTs
// (HRESULT_FROM_WIN32, which evaluates GetLastError() again for each use).
HRESULT __stdcall CBufferedFile::Open(const char * path) {
	HRESULT hr;
	if (this->file != INVALID_HANDLE_VALUE) {
		hr = CO_E_ALREADYINITIALIZED;
	} else if (path != NULL) {
		this->file = CreateFile(path, 0x80000000, 1, NULL, 3, 0x80, NULL);
		if (this->file != INVALID_HANDLE_VALUE) {
			DWORD high;
			DWORD low = GetFileSize(this->file, &high);
			if (low != (DWORD)-1) {
				this->size.low = low;
				this->size.high = high;
				this->buffer = (BYTE *)HeapAlloc(GetProcessHeap(), 0, this->blockSize);
				if (this->buffer != NULL) {
					hr = S_OK;
				} else {
					hr = E_OUTOFMEMORY;
				}
				if (hr >= 0) {
					strncpy(this->path, path, sizeof(this->path));
				}
			} else {
				hr = HRESULT_FROM_WIN32(GetLastError());
			}
			if (hr < 0) {
				CloseHandle(this->file);
				this->file = INVALID_HANDLE_VALUE;
			}
		} else {
			hr = HRESULT_FROM_WIN32(GetLastError());
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// Address: 0x00176800
// Status: matching
// Hands out the read position; the result is 1 when the position is at or past the end.
HRESULT __stdcall CBufferedFile::GetPosition(ULONGLONG * position) {
	if (this->file != INVALID_HANDLE_VALUE) {
		if (position != NULL) {
			*position = this->position.value;
		}
		if (this->position.value < this->size.value) {
			return 0;
		}
		return 1;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00176850
// Status: matching
// The refill tests SetFilePointer's failure first and the read's success first (`== (DWORD)-1`, then
// `else if (ReadFile(...))`); written the other way round the zero of the refill takes ebp instead of esi.
// Reads count bytes at the position. With flag 2 the read goes straight to the file in two
// steps (the whole blocks of 0x800 bytes, then the rest); otherwise it is served from the block
// buffer, which is refilled (aligned to the block size) when the position lies outside it. The
// read stops at the end of the file; a read that starts at the end fails with E_FAIL. The result
// is 1 when fewer bytes than asked for were read. The number of bytes read goes to *done.
HRESULT __stdcall CBufferedFile::Read(void * buffer, DWORD count, DWORD * done, DWORD flags) {
	DWORD total = 0;
	HRESULT hr;
	if (this->file != INVALID_HANDLE_VALUE) {
		if (buffer != NULL && count != 0) {
			if (flags & 2) {
				long high = this->position.high;
				if (SetFilePointer(this->file, this->position.low, &high, 0) == (DWORD)-1) {
					hr = HRESULT_FROM_WIN32(GetLastError());
				} else {
					DWORD whole = count / 0x800 * 0x800;
					DWORD rest = count % 0x800;
					DWORD got1 = 0;
					DWORD got2 = 0;
					hr = S_OK;
					if (whole != 0) {
						if (ReadFile(this->file, buffer, whole, &got1, NULL)) {
							total = got1;
						} else {
							hr = HRESULT_FROM_WIN32(GetLastError());
						}
					}
					if (hr >= 0) {
						if (rest != 0) {
							if (ReadFile(this->file, (BYTE *)buffer + got1, rest, &got2, NULL)) {
								total += got2;
							} else {
								hr = HRESULT_FROM_WIN32(GetLastError());
							}
						}
						if (hr >= 0) {
							hr = (total != count);
						}
					}
					this->position.value += total;
				}
			} else {
				ULONGLONG start = this->position.value;
				ULONGLONG end = (this->position.value + count < this->size.value) ? this->position.value + count : this->size.value;
				hr = E_FAIL;
				if (start < end) {
					while (start + total < end) {
						ULONGLONG cur = start + total;
						if (this->blockStart.value == this->blockEnd.value || cur < this->blockStart.value || !(cur < this->blockEnd.value)) {
							this->blockStart.value = cur / this->blockSize * this->blockSize;
							long high = this->blockStart.high;
							DWORD got;
							hr = S_OK;
							if (SetFilePointer(this->file, this->blockStart.low, &high, 0) == (DWORD)-1) {
								hr = HRESULT_FROM_WIN32(GetLastError());
							} else if (ReadFile(this->file, this->buffer, this->blockSize, &got, NULL)) {
								this->blockEnd.value = this->blockStart.value + got;
							} else {
								this->blockStart.value = 0;
								this->blockEnd.value = 0;
								hr = HRESULT_FROM_WIN32(GetLastError());
							}
							if (hr < 0) {
								goto finish;
							}
						}
						DWORD offset = (DWORD)cur - this->blockStart.low;
						DWORD n = count - total;
						DWORD available = this->blockSize - offset;
						if (!(n < available)) {
							n = available;
						}
						memcpy((BYTE *)buffer + total, this->buffer + offset, n);
						total += n;
					}
					this->position.value += total;
					hr = (total != count);
				}
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
finish:
	if (done != NULL) {
		*done = total;
	}
	return hr;
}

// Slot 8, the name. Folded into the identical slot of CAsyncFile (0x001791C0).
HRESULT __stdcall CBufferedFile::GetName(char * name, DWORD size) {
	if (this->file != INVALID_HANDLE_VALUE) {
		if (name != NULL && size != 0) {
			strncpy(name, this->path, size);
			name[size - 1] = 0;
			return 0;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00176CA0
// Status: matching
CBufferedFile::CBufferedFile(IUnknown * outer) : outer(outer), refCnt(1), file(INVALID_HANDLE_VALUE), buffer(NULL), blockSize(0x1000) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	this->position.value = 0;
	this->size.value = 0;
	this->blockStart.value = 0;
	this->blockEnd.value = 0;
	_InterlockedIncrement(&g_streamObjectCount);
}

// Address: 0x00176BB0
// Status: matching
// Frees the block buffer, closes the file and releases the outer object.
CBufferedFile::~CBufferedFile() {
	if (this->buffer != NULL) {
		HeapFree(GetProcessHeap(), 0, this->buffer);
		this->buffer = NULL;
	}
	if (this->file != INVALID_HANDLE_VALUE) {
		CloseHandle(this->file);
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_streamObjectCount);
}

// Address: 0x00176C10
// Status: matching
// QueryInterface: IUnknown and the interface 0x001E3F64 give the object; everything else goes
// to the outer object.
HRESULT __stdcall CBufferedFile::QueryInterface(const IID * riid, void * * ppvObject) {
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

// Address: 0x00176D10
// Status: matching
// CBufferedFile::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x002651BC
LONG g_streamObjectCount = 0;

// The server lock count beside the object count; the factory's LockServer counts in g_streamLockCount.
// Address: 0x002651C0
LONG g_streamServerLocks_MAYBE = 0;
