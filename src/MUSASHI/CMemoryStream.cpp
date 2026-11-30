/* JSRF Decompilation: MUSASHI/CMemoryStream.cpp
MUSASHI, from 0x00174C20: the memory stream CMemoryStream of the sound library; see
CMemoryStream.hpp.

Evidence for the edges. Start: the previous object, CWave, ends with the entry points of the
class factory CMemoryStreamFactory (the last is 0x00174BC0, ending at 0x00174C11). That factory makes the
0x78 byte object of the vtables 0x001E3EA8 and 0x001E3E98 with the constructor 0x00175BC0, and the
vtable 0x001E3EA8 starts with QueryInterface 0x001753D0 and AddRef 0x00174C20, the first function
after the entry points. The functions of the class are in slot order (AddRef, Release, the second
interface's slot 3 at 0x00174C70, then slots 3 to 13 from 0x00174CB0 to 0x00175300), then
QueryInterface, the read helpers 0x001754C0 and 0x001756E0 (called by the read at 0x00175900),
the read, the list head allocation 0x00175AD0, the destructor 0x00175AF0, the adjustor thunks
0x00175BA0 and 0x00175BB0 (generated), the constructor and the scalar deleting destructor
0x00175C90. The _Incsize of the range list, 0x00175CB0, belongs to the class too: its only caller
is slot 16 (0x00175F60), and 0x00175D60 and 0x00175DC0 (slots 14 and 15) follow it. So the object
reaches 0x00176146 (slots 14 to 16, 0x00175D60-0x00176146, are its last functions; the class
factory CStreamFactory starts at 0x00176150).

Order. The constructor is defined ahead of the destructor: the scalar deleting destructor stands
behind it, waits for the destructor and so comes out behind the constructor, a pass after the
destructor and its thunks.

The adjustor thunks of the second vtable are AddRef, Release, QueryInterface in the image (0x00175BA0 Release,
0x00175BB0 QueryInterface; the AddRef thunk is folded into 0x00168FF0). With the three members in one class the
front end makes them in that vtable's order, QueryInterface first. AddRef and Release are overridden in a novtable
base, as in the sound system (CSoundSystem.cpp), and QueryInterface in the class; the base holds no data, since
the constructor stores outer behind the vtables. The base's thunks come first here whatever the paths.
*/

#include "CMemoryStream.hpp"

// Address: 0x00174C20
// Status: matching
// Symbol: ?AddRef@CMemoryStreamBase@@UAGKXZ
ULONG __stdcall CMemoryStreamBase::AddRef() {
	return _InterlockedIncrement(&((CMemoryStream *)this)->refCnt);
}

// Address: 0x00174C40
// Status: matching
// Symbol: ?Release@CMemoryStreamBase@@UAGKXZ
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CMemoryStreamBase::Release() {
	if (_InterlockedDecrement(&((CMemoryStream *)this)->refCnt) == 0) {
		if (this != NULL) {
			delete (CMemoryStream *)this;
		}
		return 0;
	}
	return ((CMemoryStream *)this)->refCnt;
}

// Address: 0x00174C70
// Status: matching
// Slot 3 of the second interface (this is the interface at +4): hands out the buffer and its size.
HRESULT __stdcall IMemoryBuffer::GetBuffer(void * * data, DWORD * capacity) {
	CMemoryStream * self = (CMemoryStream *)((char *)this - 4);
	if (self->state != 0) {
		if (data != NULL) {
			*data = self->data;
		}
		if (capacity != NULL) {
			*capacity = (DWORD)self->capacity;
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00174CB0
// Status: matching
// Slot 3: sets the stream up once, with a buffer of the caller (of the given size, or of unknown
// size when the size is 0), a growable empty stream (neither) or a buffer made here.
HRESULT __stdcall CMemoryStream::InitStream(void * buffer, DWORD size) {
	HRESULT hr;
	if (this->state != 0) {
		hr = CO_E_ALREADYINITIALIZED;
	} else if (buffer != NULL && size != 0) {
		this->data = (BYTE *)buffer;
		this->state = 1;
		this->capacity = size;
		this->length = this->capacity;
		hr = S_OK;
	} else if (buffer == NULL && size == 0) {
		this->flags = 1;
		this->state = 1;
		hr = S_OK;
	} else if (buffer == NULL) {
		this->data = (BYTE *)HeapAlloc(GetProcessHeap(), 0, size);
		if (this->data != NULL) {
			hr = S_OK;
		} else {
			hr = E_OUTOFMEMORY;
		}
		if (hr >= 0) {
			this->capacity = size;
			this->length = this->capacity;
			this->state = 3;
		}
	} else {
		this->data = (BYTE *)buffer;
		this->state = 1;
		this->capacity = (ULONGLONG)-1;
		this->length = (ULONGLONG)-1;
		hr = S_OK;
	}
	return hr;
}

// Address: 0x00174D70
// Status: matching
// One result and one return (the result lives in edx, every exit is `mov eax, edx`), the failed
// calls skip the rest through nested `if (hr >= 0)`. The argument checks are two arms that both
// set E_INVALIDARG: VC7 merges them into the copy of the first arm, which the later tests jump
// back to (three arms, or one condition, put the merged block after the last test).
// Slot 5: writes size bytes at the position. The source is memory, a byte to fill with (XMO_FILL;
// a null source means the silence byte) or another stream (XMO_STREAM: read from it, or for both
// flags the silence byte that it reports). A write beyond the length grows it (STREAM_GROWABLE
// streams) or is cut at the length. As in the original, the flags parameter is reused as the
// count that the read of the other stream reports, and the fill from a stream does not move the
// position.
HRESULT __stdcall CMemoryStream::WriteData(const void * source, DWORD size, DWORD * written, DWORD flags) {
	HRESULT hr;
	if (this->state != 0) {
		if (source == NULL && (flags & XMO_STREAM)) {
			hr = E_INVALIDARG;
		} else if (size == 0 || (source == NULL && !(flags & XMO_FILL))) {
			hr = E_INVALIDARG;
		} else {
			if (this->position + size > this->length) {
				if (this->flags & STREAM_GROWABLE) {
					ULONGLONG end = this->position + size;
					hr = this->EnsureLength(&end);
				} else {
					size = (DWORD)this->length - (DWORD)this->position;
					hr = S_OK;
				}
			} else {
				hr = S_OK;
			}
			if (hr >= 0) {
				if (flags & XMO_STREAM) {
					IMemoryStream * stream = (IMemoryStream *)source;
					if (flags & XMO_FILL) {
						StreamParams params;
						memset(&params, 0, sizeof(params));
						params.size = sizeof(params);
						params.flags = 0x20;
						hr = stream->GetStreamParams(&params);
						if (hr >= 0) {
							memset(this->data + (DWORD)this->position, params.silence, size);
						}
					} else {
						flags = 0;
						hr = stream->ReadData(this->data + (DWORD)this->position, size, &flags, XMO_FILL);
						if (hr >= 0) {
							this->position += flags;
						}
					}
				} else {
					if (flags & XMO_FILL) {
						BYTE fill = source != NULL ? *(const BYTE *)source : this->silence;
						memset(this->data + (DWORD)this->position, fill, size);
					} else {
						memcpy(this->data + (DWORD)this->position, source, size);
					}
					this->position += size;
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00174F60
// Status: matching
// Slot 6: seeks (origin 0 from the start, 1 from the position); a position before the start
// clamps to 0.
HRESULT __stdcall CMemoryStream::Seek(LONG offset, DWORD origin) {
	if (this->state != 0) {
		if (origin == 0) {
			this->position = offset;
			if ((LONGLONG)this->position < 0) {
				this->position = 0;
			}
			return S_OK;
		}
		if (origin == 1) {
			this->position += offset;
			if ((LONGLONG)this->position < 0) {
				this->position = 0;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00174FE0
// Status: matching
// Slot 7: the position; S_FALSE when it is at or beyond the end of the buffer.
HRESULT __stdcall CMemoryStream::GetPosition(ULONGLONG * position) {
	if (this->state != 0) {
		if (position != NULL) {
			*position = this->position;
		}
		if ((LONGLONG)this->position < (LONGLONG)this->capacity) {
			return S_OK;
		}
		return S_FALSE;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00175030
// Status: matching
// Slot 8: the length of the data.
HRESULT __stdcall CMemoryStream::GetLength(ULONGLONG * length) {
	if (this->state != 0) {
		if (length != NULL) {
			*length = this->length;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00175070
// Status: matching
// Slot 9: sets the length. A length beyond the buffer reallocates it (growable streams only).
HRESULT __stdcall CMemoryStream::SetLength(ULONGLONG * length) {
	if (this->state != 0) {
		if (*length > this->length) {
			if (*length > this->capacity) {
				if (this->flags & STREAM_GROWABLE) {
					BYTE * grown = (BYTE *)HeapAlloc(GetProcessHeap(), 0, (DWORD)*length);
					if (grown == NULL) {
						return E_OUTOFMEMORY;
					}
					memcpy(grown, this->data, (DWORD)this->length);
					if (this->data != NULL) {
						HeapFree(GetProcessHeap(), 0, this->data);
						this->data = NULL;
					}
					this->length = this->capacity = *length;
					this->data = grown;
					return S_OK;
				}
				return E_FAIL;
			}
			this->length = *length;
		} else if (*length < this->length) {
			this->length = *length;
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00175170
// Status: matching
// Slot 10: makes sure the length is at least the given one.
HRESULT __stdcall CMemoryStream::EnsureLength(ULONGLONG * length) {
	if (this->state != 0) {
		if (*length > this->length) {
			return this->SetLength(length);
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001751B0
// Status: matching
// Slot 11: cuts the buffer of a growable stream down to the length of the data.
HRESULT __stdcall CMemoryStream::ShrinkToLength() {
	if (this->state != 0) {
		if (this->length < this->capacity && (this->flags & STREAM_GROWABLE)) {
			BYTE * copy = (BYTE *)HeapAlloc(GetProcessHeap(), 0, (DWORD)this->length);
			if (copy == NULL) {
				return E_OUTOFMEMORY;
			}
			memcpy(copy, this->data, (DWORD)this->length);
			if (this->data != NULL) {
				HeapFree(GetProcessHeap(), 0, this->data);
				this->data = NULL;
			}
			this->capacity = this->length;
			this->data = copy;
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00175250
// Status: matching
// One result variable with a single return (found by the permuter) gives the original's register
// assignment.
// Slot 12: sets the members of the parameters block that its flags select.
HRESULT __stdcall CMemoryStream::SetStreamParams(StreamParams * params) {
	HRESULT hr;
	if (this->state != 0) {
		if (params != NULL && params->size == sizeof(StreamParams)) {
			if (params->flags & 0x01) {
				this->readStart_MAYBE = params->readStart_MAYBE;
			}
			if (params->flags & 0x02) {
				this->limit = params->limit;
			}
			if (params->flags & 0x04) {
				this->loopCount = params->loopCount;
			}
			if (params->flags & 0x08) {
				this->loopStart = params->loopStart;
			}
			if (params->flags & 0x10) {
				this->loopEnd = params->loopEnd;
			}
			if (params->flags & 0x40) {
				this->loopIndex = params->loopIndex;
			}
			if (params->flags & 0x20) {
				this->silence = params->silence;
			}
			if (params->flags & 0x80) {
				this->blockAlign = params->blockAlign;
			}
			hr = S_OK;
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00175300
// Status: matching
// Slot 13: fills the members of the parameters block that its flags select (a limit or loop end
// of zero reads as the length).
HRESULT __stdcall CMemoryStream::GetStreamParams(StreamParams * params) {
	if (this->state != 0) {
		if (params != NULL && params->size == sizeof(StreamParams)) {
			DWORD flags = params->flags;
			if (flags & 0x01) {
				params->readStart_MAYBE = (DWORD)this->readStart_MAYBE;
			}
			if (flags & 0x02) {
				ULONGLONG value = this->limit ? this->limit : this->length;
				params->limit = (DWORD)value;
			}
			if (flags & 0x04) {
				params->loopCount = this->loopCount;
			}
			if (flags & 0x08) {
				params->loopStart = (DWORD)this->loopStart;
			}
			if (flags & 0x10) {
				ULONGLONG value = this->loopEnd ? this->loopEnd : this->length;
				params->loopEnd = (DWORD)value;
			}
			if (flags & 0x40) {
				params->loopIndex = this->loopIndex;
			}
			if (flags & 0x20) {
				params->silence = this->silence;
			}
			if (flags & 0x80) {
				params->blockAlign = this->blockAlign;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001753D0
// Status: matching
// Symbol: ?QueryInterface@CMemoryStream@@UAGJPBU_GUID@@PAPAX@Z
// IUnknown, the stream interface and the second interface (at +4); anything else goes to the
// outer object.
HRESULT __stdcall CMemoryStream::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_IMemoryStream)) {
		*ppvObject = (IMemoryStream *)this;
		((IMemoryStream *)this)->AddRef();
		hr = S_OK;
	} else if (SameIID(riid, &IID_IMemoryBuffer)) {
		IMemoryBuffer * second = this;
		*ppvObject = second;
		second->AddRef();
		hr = S_OK;
	} else if (this->outer != NULL) {
		hr = this->outer->QueryInterface(*riid, ppvObject);
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x001754C0
// Status: matching
// Reads limit bytes at the position into memory at *done in dest (the part that the silent
// ranges cover is overwritten with their fill byte), moves the position, pads to the block
// alignment with the silence byte and reports the new count in *done. The clipping is written
// as conditional expressions (min/max style), the end of a range as a second variable, the loop
// with the list's begin()/end() (the end node is reread each pass); the compare and add
// operands are in the original's order (`stop >= start of range`, `limit + position`).
HRESULT __stdcall CMemoryStream::ReadToMemory(void * dest, DWORD size, DWORD * done, DWORD limit) {
	if (limit > 0) {
		DWORD base = 0;
		if (done != NULL) {
			base = *done;
		}
		ULONGLONG end = this->limit != 0 ? this->limit : this->length;
		if (limit >= end - this->position) {
			limit = (DWORD)end - (DWORD)this->position;
		}
		memcpy((BYTE *)dest + base, this->data + (DWORD)this->position, limit);
		ULONGLONG start = this->position;
		ULONGLONG stop = limit + this->position;
		for (SilentRangeIt it = this->ranges.begin(); it != this->ranges.end(); ++it) {
			ULONGLONG streamEnd = this->limit != 0 ? this->limit : this->length;
			ULONGLONG rangeEnd = it->end.QuadPart != 0 ? it->end.QuadPart : streamEnd;
			if (start < rangeEnd && stop >= it->start.QuadPart) {
				ULONGLONG from = start < it->start.QuadPart ? it->start.QuadPart : start;
				ULONGLONG to = stop > rangeEnd ? rangeEnd : stop;
				if (from < to) {
					memset((BYTE *)dest + base + ((DWORD)from - (DWORD)start), it->fill, (DWORD)to - (DWORD)from);
				}
			}
		}
		this->position += limit;
		base += limit;
		if (this->blockAlign != 0 && base % this->blockAlign != 0) {
			DWORD pad = this->blockAlign - base % this->blockAlign;
			if (pad + base > size) {
				pad = size - base;
			}
			if (pad > 0) {
				memset((BYTE *)dest + base, this->silence, pad);
				base += pad;
			}
		}
		if (done != NULL) {
			*done = base;
		}
	}
	return S_OK;
}

// Address: 0x001756E0
// Status: matching
// The same read into another stream: writes the data at its current position, then the fill bytes
// of the silent ranges over the parts they cover, and pads to the block alignment. Written like
// 0x001754C0 (conditional-expression clipping, begin()/end() loop, operand order of the
// original); `written` is zeroed before the position is asked for, and the seek offset reads the
// low word of the position through memory (*(DWORD *)&destStart): with a cast VC7 adds the
// position first.
HRESULT __stdcall CMemoryStream::ReadToStream(IMemoryStream * dest, DWORD size, DWORD * done, DWORD limit) {
	if (limit > 0) {
		DWORD base = 0;
		if (done != NULL) {
			base = *done;
		}
		if (limit >= this->length - this->position) {
			limit = (DWORD)this->length - (DWORD)this->position;
		}
		ULONGLONG destStart;
		DWORD written = 0;
		dest->GetPosition(&destStart);
		dest->WriteData(this->data + (DWORD)this->position, limit, &written, 0);
		ULONGLONG start = this->position;
		ULONGLONG stop = limit + this->position;
		for (SilentRangeIt it = this->ranges.begin(); it != this->ranges.end(); ++it) {
			if (start < it->end.QuadPart && stop >= it->start.QuadPart) {
				ULONGLONG from = start < it->start.QuadPart ? it->start.QuadPart : start;
				ULONGLONG to = stop > it->end.QuadPart ? it->end.QuadPart : stop;
				if (from < to) {
					dest->Seek(*(DWORD *)&destStart + ((DWORD)from - (DWORD)start), 0);
					dest->WriteData(&it->fill, (DWORD)to - (DWORD)from, NULL, XMO_FILL);
				}
			}
		}
		dest->Seek((DWORD)destStart + limit, 0);
		this->position += limit;
		base += limit;
		if (this->blockAlign != 0 && base % this->blockAlign != 0) {
			DWORD pad = this->blockAlign - base % this->blockAlign;
			if (pad + base > size) {
				pad = size - base;
			}
			if (pad > 0) {
				dest->WriteData(&this->silence, pad, NULL, XMO_FILL);
				base += pad;
			}
		}
		if (done != NULL) {
			*done = base;
		}
	}
	return S_OK;
}

// Address: 0x00175900
// Status: matching
// Slot 4: reads size bytes at the position into memory or, with XMO_STREAM, into another stream.
// XMO_REWIND starts from 0; XMO_LOOP wraps at the end of the loop (loopEnd, or the length) as
// often as loopCount allows (-1 loops forever) and continues at loopStart; XMO_FILL fills what could
// not be delivered with the silence byte. The count reported is always size. The stream test is
// written out at each use: VC7 keeps its value in the dead size slot, computed in each branch.
// The remaining length is 64-bit ((ULONGLONG)size - got, an sbb of two zeros) before the position
// is added.
HRESULT __stdcall CMemoryStream::ReadData(void * dest, DWORD size, DWORD * done, DWORD flags) {
	if (this->state != 0) {
		if (dest != NULL && size != 0) {
			DWORD got = 0;
			if (flags & XMO_REWIND) {
				this->Seek(0, 0);
			}
			if (flags & XMO_LOOP) {
				BOOL again = TRUE;
				do {
					BOOL wrapped = FALSE;
					DWORD chunk;
					if (this->loopCount == (DWORD)-1 || this->loopIndex < this->loopCount) {
						ULONGLONG end = this->loopEnd != 0 ? this->loopEnd : this->length;
						if ((ULONGLONG)size - got + this->position >= end) {
							wrapped = TRUE;
							chunk = (DWORD)end - (DWORD)this->position;
						} else {
							chunk = size - got;
						}
					} else {
						chunk = size - got;
						again = FALSE;
					}
					if (flags & XMO_STREAM) {
						this->ReadToStream((IMemoryStream *)dest, size, &got, chunk);
					} else {
						this->ReadToMemory(dest, size, &got, chunk);
					}
					if (wrapped) {
						this->loopIndex++;
						this->position = this->loopStart;
					}
				} while (again && got < size);
			} else if (flags & XMO_STREAM) {
				this->ReadToStream((IMemoryStream *)dest, size, &got, size);
			} else {
				this->ReadToMemory(dest, size, &got, size);
			}
			if ((flags & XMO_FILL) && got < size) {
				DWORD missing = size - got;
				if (flags & XMO_STREAM) {
					((IMemoryStream *)dest)->WriteData(&this->silence, missing, NULL, XMO_FILL);
				} else {
					memset((BYTE *)dest + got, this->silence, missing);
				}
			}
			if (done != NULL) {
				*done = size;
			}
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00175AD0
// Status: matching
// Symbol: ?_Buynode@?$list@USilentRange@@V?$allocator@USilentRange@@@std@@@std@@IAEPAU_Node@?$_List_nod@USilentRange@@V?$allocator@USilentRange@@@std@@@2@XZ

// Address: 0x00175BC0
// Status: matching
CMemoryStream::CMemoryStream(IUnknown * outer)
 : outer(outer), refCnt(1), data(NULL), capacity(0), length(0), position(0), flags(0), state(0),
   loopCount((DWORD)-1), loopIndex(0), loopStart(0), loopEnd(0), readStart_MAYBE(0), limit(0), silence(0), blockAlign(0) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_memStreamCount);
}

// Address: 0x00175AF0
// Status: matching
CMemoryStream::~CMemoryStream() {
	if ((this->state & 2) && this->data != NULL) {
		HeapFree(GetProcessHeap(), 0, this->data);
		this->data = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_memStreamCount);
}

// Address: 0x00175BA0
// Symbol: ?Release@CMemoryStreamBase@@W3AGKXZ
// Status: matching
// Release adjustor thunk of the second vtable (this - 4), generated with the vtable.

// Address: 0x00175BB0
// Symbol: ?QueryInterface@CMemoryStream@@W3AGJPBU_GUID@@PAPAX@Z
// Status: matching
// QueryInterface adjustor thunk of the second vtable (this - 4), generated with the vtable.

// Address: 0x00175C90
// Status: matching
// CMemoryStream::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00175CB0
// Status: matching
// Symbol: ?_Incsize@?$list@USilentRange@@V?$allocator@USilentRange@@@std@@@std@@IAEXI@Z

// Address: 0x00175D60
// Status: matching
// Slot 14: adds a range at the end of the list.
HRESULT __stdcall CMemoryStream::AddRange(SilentRange * range) {
	if (this->state != 0) {
		if (range != NULL) {
			this->ranges.push_back(*range);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Cuts a node down to end and gives rest what lies behind the removed range. The end comes by value: it is read
// ahead of the two copies into rest and stored behind them, and nothing read for the tests is used again.
static inline void splitRange(SilentRange * node, SilentRange * rest, const SilentRange * range, ULARGE_INTEGER end) {
	rest->start = node->end;
	rest->end = range->end;
	node->end = end;
}

// Address: 0x00175DC0
// Status: matching
// Slot 15: takes a range away from the list: a node that lies inside the range is erased, one that
// overlaps its start or its end is trimmed; for a range inside a node the original makes a new node
// from the node's end to the range's end and then cuts the node itself down to its start (the new
// node is erased again by the next pass). A NULL range clears the list and fails.
HRESULT __stdcall CMemoryStream::RemoveRange(SilentRange * range) {
	if (this->state != 0) {
		if (range != NULL) {
			SilentRangeIt it = this->ranges.begin();
			while (it != this->ranges.end()) {
				if (range->start.QuadPart <= it->start.QuadPart && range->end.QuadPart >= it->end.QuadPart) {
					it = this->ranges.erase(it);
				} else if (range->start.QuadPart > it->start.QuadPart && range->end.QuadPart < it->end.QuadPart) {
					SilentRange copy;
					splitRange(&*it, &copy, range, it->start);
					it = this->ranges.insert(it, copy);
				} else {
					if (it->start.QuadPart > range->start.QuadPart && it->start.QuadPart < range->end.QuadPart) {
						it->start.QuadPart = range->end.QuadPart;
					}
					if (it->end.QuadPart > range->start.QuadPart && it->end.QuadPart < range->end.QuadPart) {
						it->end.QuadPart = range->start.QuadPart;
					}
					++it;
				}
			}
			return S_OK;
		}
		this->ranges.clear();
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00175F60
// Status: matching
// Slot 16: makes a copy of the object: a new object (constructed without an outer object) with a
// heap copy of the data, the same fields and the same ranges; the result is handed out with a
// reference of its own.
HRESULT __stdcall CMemoryStream::Clone(IUnknown * * out) {
	HRESULT hr;
	if (this->state != 0) {
		if (out != NULL) {
			CMemoryStream * copy = new CMemoryStream(NULL);
			if (copy == NULL) {
				hr = E_OUTOFMEMORY;
			} else {
				copy->data = (BYTE *)HeapAlloc(GetProcessHeap(), 0, (DWORD)this->capacity);
				if (copy->data != NULL) {
					hr = S_OK;
				} else {
					hr = E_OUTOFMEMORY;
				}
				if (hr >= 0) {
					memcpy(copy->data, this->data, (DWORD)this->capacity);
					copy->capacity = this->capacity;
					copy->length = this->length;
					copy->position = this->position;
					copy->flags = this->flags;
					copy->state = 3;
					copy->loopCount = this->loopCount;
					copy->loopIndex = this->loopIndex;
					copy->loopStart = this->loopStart;
					copy->loopEnd = this->loopEnd;
					copy->silence = this->silence;
					copy->blockAlign = this->blockAlign;
					for (SilentRangeIt it = this->ranges.begin(); it != this->ranges.end(); ++it) {
						copy->ranges.push_back(*it);
					}
					copy->AddRef();
					*out = (IUnknown *)copy;
				}
				copy->Release();
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x002651B0
LONG g_memStreamCount = 0;

// The server lock count beside the object count; the factory's LockServer counts in g_memStreamLockCount.
// Address: 0x002651B4
LONG g_memStreamServerLocks_MAYBE = 0;
