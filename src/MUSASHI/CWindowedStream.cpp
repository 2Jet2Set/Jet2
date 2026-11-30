// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/CWindowedStream.cpp
MUSASHI, object 0x00176D30-0x001772BF: the windowed stream CWindowedStream (vtable 0x001E3FB0) of
the sound library, see CWindowedStream.hpp.

Evidence for the edges. The start: the file object CBufferedFile (CBufferedFile.cpp) ends with its
scalar deleting destructor at 0x00176D2D; 0x00176D30 is slot 3 of the vtable 0x001E3FB0 (the
vtable that the constructor 0x00177280 and the scalar deleting destructor 0x00177220 store; the
class factory CStreamFactory makes the class with that constructor, 0x00176320, a forward call).
The vtable has 13 slots: QueryInterface 0x00177190, AddRef 0x00177FE0 (shared), Release
0x00165E90 (shared), 0x00176D30, 0x00176F70, 0x00176E30, 0x00176EC0, 0x001773E0 and 0x00177400
(the forwarding bodies of the next object, inline here), 0x00177120, 0x00177080, 0x001770D0
and the scalar deleting destructor 0x00177220. The constructor 0x00177280 is the last function:
the next function 0x001772C0 is slot 3 of the vtable 0x001E3FE4 (LoopingStream.cpp), whose
slot 3 makes this class (0x00177318 calls the constructor 0x00177280).

Order. The destructor is written ahead of the constructor and the object is compiled with /Ob2, as /O2 gives, so the
scalar deleting destructor has the destructor's body expanded in it; the destructor's own copy,
which nothing calls, is left out by the linker. The
destructor is the first function to store the vtable, so the scalar deleting destructor comes out
behind it and ahead of the constructor.
*/

#include "CWindowedStream.hpp"

// Address: 0x00176D30
// Status: matching
// Slot 3: makes the wrapped stream (a 0x158 byte object, outer object none) and opens it with
// the path; the window becomes the whole file (start 0, end the length of the stream). A stream
// that is already open counts as success (the window is still taken). A failure drops the
// stream again. The unwind handler is at 0x0018AA9B.
HRESULT __stdcall CWindowedStream::Open(const char * path) {
	if (this->inner != NULL) {
		return CO_E_ALREADYINITIALIZED;
	}
	this->inner = (CBufferedFile *)new CAsyncFile(NULL);
	if (this->inner == NULL) {
		return E_OUTOFMEMORY;
	}
	HRESULT hr = this->inner->Open(path);
	if (hr >= 0 || hr == CO_E_ALREADYINITIALIZED) {
		ULONGLONG length;
		hr = this->inner->GetLength(&length);
		if (hr >= 0) {
			this->start = 0;
			this->end = (DWORD)length;
		}
	}
	if (hr < 0) {
		if (this->inner != NULL) {
			this->inner->Release();
			this->inner = NULL;
		}
	}
	return hr;
}

// Address: 0x00176E30
// Status: matching
// Slot 5: seeks the wrapped stream. The offset is relative to the window start (origin 0), the
// position of the wrapped stream (1) or the window end (2); the target is clamped into the
// window.
HRESULT __stdcall CWindowedStream::Seek(int offset, DWORD origin) {
	HRESULT hr;
	if (this->inner != NULL) {
		hr = S_OK;
		if (origin == 0) {
			offset += this->start;
		} else if (origin == 1) {
			ULONGLONG position;
			hr = this->inner->GetPosition(&position);
			if (hr >= 0) {
				offset += (int)position;
			}
		} else if (origin == 2) {
			offset += this->end;
		} else {
			hr = E_INVALIDARG;
		}
		if (hr >= 0) {
			if (offset < (int)this->start) {
				offset = this->start;
			} else if (offset >= (int)this->end) {
				offset = this->end;
			}
			hr = this->inner->Seek(offset, 0);
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00176EC0
// Status: matching
// Slot 6: the position in the window, which the original reports as the window start for a
// position before it, the distance from the start inside it and the window end after it.
HRESULT __stdcall CWindowedStream::GetPosition(ULONGLONG * position) {
	HRESULT hr;
	if (this->inner != NULL) {
		if (position != NULL) {
			ULONGLONG current;
			hr = this->inner->GetPosition(&current);
			if (hr >= 0) {
				if (current < this->start) {
					*position = this->start;
				} else if (current >= this->end) {
					*position = this->end;
				} else {
					*position = current - this->start;
				}
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00176F70
// Status: matching
// Slot 4: reads from the wrapped stream. A position outside the window is moved to the nearer
// edge first, the size is cut at the window end, and nothing to read gives S_FALSE with 0 done.
HRESULT __stdcall CWindowedStream::Read(void * buffer, DWORD size, DWORD * done, DWORD flags) {
	HRESULT hr;
	if (this->inner != NULL) {
		ULONGLONG position;
		hr = this->inner->GetPosition(&position);
		if (hr >= 0) {
			if (position < this->start) {
				this->inner->Seek(this->start, 0);
				position = this->start;
			} else if (position > this->end) {
				this->inner->Seek(this->end, 0);
				position = this->end;
			}
			if (buffer != NULL && size != 0) {
				if ((ULONGLONG)size + position >= this->end) {
					size = this->end - (DWORD)position;
				}
				if (size != 0) {
					hr = this->inner->Read(buffer, size, done, flags);
				} else {
					if (done != NULL) {
						*done = 0;
					}
					hr = S_FALSE;
				}
			} else {
				hr = E_INVALIDARG;
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00177080
// Status: matching
// Slot 10: sets the window (a description of size 0x10: flag 1 the start, flag 2 the end).
HRESULT __stdcall CWindowedStream::SetWindow(StreamDesc * desc) {
	if (this->inner != NULL) {
		if (desc != NULL && desc->size == 0x10) {
			if (desc->flags & 1) {
				this->start = desc->windowStart;
			}
			if (desc->flags & 2) {
				this->end = desc->windowEnd;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001770D0
// Status: matching
// Slot 11: gets the window (see slot 10).
HRESULT __stdcall CWindowedStream::GetWindow(StreamDesc * desc) {
	if (this->inner != NULL) {
		if (desc != NULL && desc->size == 0x10) {
			if (desc->flags & 1) {
				desc->windowStart = this->start;
			}
			if (desc->flags & 2) {
				desc->windowEnd = this->end;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00177120
// Status: matching
// Slot 9: asks the wrapped stream for its length (slot 7) and for the value of its slot 9; when
// the window end is still the length it was made with, the end follows the new value.
HRESULT __stdcall CWindowedStream::SetLength(ULONGLONG * length) {
	HRESULT hr;
	if (this->inner != NULL) {
		if (length != NULL) {
			ULONGLONG size;
			hr = this->inner->GetLength(&size);
			if (hr >= 0) {
				hr = this->inner->SetLength(length);
				if (hr >= 0 && this->end == size) {
					this->end = (DWORD)*length;
				}
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00177190
// Status: matching
// Answers IUnknown and its own interface id, anything else goes to the outer object.
HRESULT __stdcall CWindowedStream::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CWindowedStream)) {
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

// Address: 0x00177220
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CWindowedStream::~CWindowedStream() {
	if (this->inner != NULL) {
		this->inner->Release();
		this->inner = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_streamObjectCount);
}

// Address: 0x00177280
// Status: matching
CWindowedStream::CWindowedStream(IUnknown * outer) : outer(outer), refCnt(1), inner(NULL), start(0), end(0) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_streamObjectCount);
}
