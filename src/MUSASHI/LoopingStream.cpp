/* JSRF Decompilation: MUSASHI/LoopingStream.cpp
MUSASHI, object from 0x001772C0: the looping stream CLoopingStream (vtable 0x001E3FE4) of the
sound library, see LoopingStream.hpp. This file holds the part of the object up to 0x00177DAF:
the slots 3 to 11, the helper that reads without looping, the QueryInterface, the node and the
_Incsize of its list of ranges, the destructor body 0x00177B80, the constructor 0x00177C40 and
the scalar deleting destructor 0x00177CE0. The slots 12 and 13 (0x00177DB0, 0x00177E40) follow
and end the object at 0x00177FDF: 0x00177FE0 is the shared AddRef body (the slot 1 of every
class of the library, defined inline in the classes), which the linker kept once, and is not
claimed here.

Evidence for the edges. The start: 0x001772C0 is slot 3 of the vtable 0x001E3FE4 and the
function that makes the windowed stream (0x00177318 calls the constructor 0x00177280 of the
previous object, CWindowedStream.cpp, which ends at 0x001772BF). The vtable has 15 slots:
QueryInterface 0x00177600, AddRef 0x00177FE0 (shared), Release 0x0017B6A0 (the shared body),
0x001772C0, 0x00177870, the forwarding bodies 0x001773A0 to 0x00177400 and 0x001775E0 (the
other classes of the sound library point at the same bodies: they are defined here and inline
in the headers of the others), 0x00177420, 0x001774F0, 0x00177DB0, 0x00177E40 and the scalar
deleting destructor 0x00177CE0, which calls the destructor body 0x00177B80. The constructor
0x00177C40 stores the vtable and the destructor body does too.
*/

#include "LoopingStream.hpp"

// Address: 0x001772C0
// Status: matching
// Slot 3: makes the windowed stream (no outer object) and opens it with the path. The stream
// that is already open counts as success. A failure drops the stream again. The unwind
// handler is at 0x0018AABB.
HRESULT __stdcall CLoopingStream::Open(const char * path) {
	HRESULT hr;
	if (this->inner != NULL) {
		hr = CO_E_ALREADYINITIALIZED;
	} else {
		this->inner = new CWindowedStream(NULL);
		if (this->inner == NULL) {
			hr = E_OUTOFMEMORY;
		} else {
			hr = this->inner->Open(path);
			int failed = hr < 0 && hr != CO_E_ALREADYINITIALIZED;
			if (!failed) {
				hr = S_OK;
			} else if (this->inner != NULL) {
				this->inner->Release();
				this->inner = NULL;
			}
		}
	}
	return hr;
}

// Address: 0x001773A0
// Status: matching
// Slot 5: forwards to the windowed stream.
HRESULT __stdcall CLoopingStream::Seek(int offset, DWORD origin) {
	if (this->inner != NULL) {
		return this->inner->Seek(offset, origin);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001773C0
// Status: matching
// Slot 6: forwards to the windowed stream.
HRESULT __stdcall CLoopingStream::GetPosition(ULONGLONG * position) {
	if (this->inner != NULL) {
		return this->inner->GetPosition(position);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001773E0
// Status: matching
// Slot 7: forwards to the windowed stream.
HRESULT __stdcall CLoopingStream::GetLength(ULONGLONG * length) {
	if (this->inner != NULL) {
		return this->inner->GetLength(length);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00177400
// Status: matching
// Slot 8: forwards to the windowed stream.
HRESULT __stdcall CLoopingStream::GetName(char * name, DWORD size) {
	if (this->inner != NULL) {
		return this->inner->GetName(name, size);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00177420
// Status: matching
// Slot 10: sets the description. A description of size 0x10 (the window) goes to the windowed
// stream as it is; one of size 0x28 sets the loop members of this stream for the flags that
// are set and hands the window part on.
HRESULT __stdcall CLoopingStream::SetDescription(StreamDesc * desc) {
	if (this->inner != NULL) {
		if (desc != NULL) {
			if (desc->size == 0x10) {
				return this->inner->SetWindow(desc);
			}
			if (desc->size == 0x28) {
				if (desc->flags & 4) {
					this->maxLoops = desc->maxLoops;
				}
				if (desc->flags & 8) {
					this->loopStart = desc->loopStart;
				}
				if (desc->flags & 0x10) {
					this->loopEnd = desc->loopEnd;
				}
				if (desc->flags & 0x40) {
					this->loopCount = desc->loopCount;
				}
				if (desc->flags & 0x20) {
					this->silence = desc->silence;
				}
				if (desc->flags & 0x80) {
					this->align = desc->align;
				}
				WindowDesc window;
				window.size = 0x10;
				window.flags = desc->flags;
				window.windowStart = desc->windowStart;
				window.windowEnd = desc->windowEnd;
				return this->inner->SetWindow((StreamDesc *)&window);
			}
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001774F0
// Status: matching
// Slot 11: gets the description (see slot 10). The window comes from the windowed stream; a
// loop end of 0 is reported as the window end.
HRESULT __stdcall CLoopingStream::GetDescription(StreamDesc * desc) {
	HRESULT hr;
	if (this->inner != NULL) {
		if (desc != NULL && (desc->size == 0x10 || desc->size == 0x28)) {
			WindowDesc window;
			memset(&window, 0, sizeof(window));
			window.size = 0x10;
			window.flags = 3;
			hr = this->inner->GetWindow((StreamDesc *)&window);
			if (hr >= 0) {
				if (desc->flags & 1) {
					desc->windowStart = window.windowStart;
				}
				if (desc->flags & 2) {
					desc->windowEnd = window.windowEnd;
				}
				if (desc->flags & 4) {
					desc->maxLoops = this->maxLoops;
				}
				if (desc->flags & 8) {
					desc->loopStart = this->loopStart;
				}
				if (desc->flags & 0x10) {
					DWORD loopEnd = this->loopEnd;
					if (loopEnd == 0) {
						loopEnd = window.windowEnd;
					}
					desc->loopEnd = loopEnd;
				}
				if (desc->flags & 0x40) {
					desc->loopCount = this->loopCount;
				}
				if (desc->flags & 0x20) {
					desc->silence = this->silence;
				}
				if (desc->flags & 0x80) {
					desc->align = this->align;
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

// Address: 0x001775E0
// Status: matching
// Slot 9: forwards to the windowed stream.
HRESULT __stdcall CLoopingStream::SetLength(ULONGLONG * length) {
	if (this->inner != NULL) {
		return this->inner->SetLength(length);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00177600
// Status: matching
// Answers IUnknown and its own interface id, anything else goes to the outer object.
HRESULT __stdcall CLoopingStream::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CLoopingStream)) {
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

// Address: 0x00177690
// Status: matching
// The range end is a conditional
// expression (the nonzero end is the fall-through), the clamps are written `position < start ?
// start : position` and `readEnd > end ? end : readEnd` (the order of the 64 bit jumps follows
// the comparison), and the fill adds the rest to the count (`got += rest`, not `got = size`).
// Reads without looping: the read of the windowed stream, then every range of the list that
// overlaps the bytes read is overwritten with its value (a range that ends at 0 ends at the
// window end), and with flag 0x10 the bytes that could not be read are filled with the silence
// byte (the count read is then the count asked for).
HRESULT __stdcall CLoopingStream::ReadWithoutLoop(void * buffer, DWORD size, DWORD * done, DWORD flags) {
	HRESULT hr;
	if (this->inner != NULL) {
		WindowDesc window;
		memset(&window, 0, sizeof(window));
		window.size = 0x10;
		window.flags = 2;
		hr = this->inner->GetWindow((StreamDesc *)&window);
		if (hr >= 0) {
			ULONGLONG position;
			hr = this->inner->GetPosition(&position);
			if (hr >= 0) {
				DWORD got = 0;
				hr = this->inner->Read(buffer, size, &got, flags);
				if (hr >= 0) {
					ULONGLONG readEnd = position + size;
					for (FillRangeList::iterator it = this->ranges.begin(); it != this->ranges.end(); ++it) {
						ULONGLONG end = it->end.QuadPart != 0 ? it->end.QuadPart : window.windowEnd;
						if (position < end && readEnd >= it->start.QuadPart) {
							ULONGLONG from = position < it->start.QuadPart ? it->start.QuadPart : position;
							ULONGLONG to = readEnd > end ? end : readEnd;
							if (from < to) {
								memset((BYTE *)buffer + ((DWORD)from - (DWORD)position), it->value, (DWORD)to - (DWORD)from);
							}
						}
					}
				}
				if ((flags & 0x10) && got < size) {
					DWORD rest = size - got;
					memset((BYTE *)buffer + got, this->silence, rest);
					got += rest;
				}
				if (done != NULL) {
					*done = got;
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00177870
// Status: matching
// One result and one return: any return inside the wrapped-stream test pushes ebx at entry
// (the original pushes it after the test). A failed position read goes to the loop condition
// (nested `if (hr >= 0)`, not `break`), which puts the condition after the return. The pad test
// and the else arms are in the original's order (`offset + pad <= size` first, the loop end as
// a conditional expression, chunk before more), `loopEnd >= position` orders the 64 bit jumps,
// and the final fill adds the rest (`offset += left`).
// Slot 4: reads. Flag 8 rewinds first. Without flag 4 it is the plain read above. With flag 4
// the read loops: a read that would pass the loop end (the loop end, or the window end for 0) is
// cut there and, after the loop count was raised and the stream sought to the loop start, goes
// on with the rest of the buffer, until the maximum of loops is reached (-1 never). Reads that
// are not a multiple of 0x800 bytes at a position that is not a multiple of 0x20 lose flag 2.
// After a read the position is padded with the silence byte to the block alignment; if the pad
// does not fit into the buffer the result is 0x8007046C. Flag 0x40 fills the rest of the buffer
// with the silence byte after a loop and stops.
HRESULT __stdcall CLoopingStream::Read(void * buffer, DWORD size, DWORD * done, DWORD flags) {
	HRESULT hr;
	if (this->inner != NULL) {
		hr = S_OK;
		if (flags & 8) {
			hr = this->Seek(0, 0);
		}
		if (hr >= 0) {
			if (flags & 4) {
				WindowDesc window;
				memset(&window, 0, sizeof(window));
				window.size = 0x10;
				window.flags = 2;
				hr = this->inner->GetWindow((StreamDesc *)&window);
				if (hr >= 0) {
					BOOL more = TRUE;
					DWORD offset = 0;
					do {
						ULONGLONG position;
						hr = this->inner->GetPosition(&position);
						if (hr >= 0) {
							DWORD readFlags = flags;
							DWORD got = 0;
							BOOL again = FALSE;
							DWORD chunk = 0;
							if (this->maxLoops == (DWORD)-1 || this->loopCount < this->maxLoops) {
								DWORD loopEnd = this->loopEnd != 0 ? this->loopEnd : window.windowEnd;
								ULONGLONG readEnd = (ULONGLONG)size - offset + position;
								if (readEnd >= loopEnd) {
									if (loopEnd >= position) {
										chunk = loopEnd - (DWORD)position;
									}
									again = TRUE;
								} else {
									chunk = size - offset;
								}
							} else {
								chunk = size - offset;
								more = FALSE;
							}
							if ((chunk & 0x7FF) != 0 || (offset & 0x1F) != 0) {
								readFlags = flags & ~2;
							}
							if (chunk != 0) {
								hr = this->ReadWithoutLoop((BYTE *)buffer + offset, chunk, &got, readFlags);
							} else {
								hr = S_OK;
							}
							if (hr >= 0) {
								offset += got;
								if (this->align != 0 && offset < size) {
									DWORD rest = offset % this->align;
									if (rest != 0) {
										DWORD pad = this->align - rest;
										if (offset + pad <= size) {
											memset((BYTE *)buffer + offset, this->silence, pad);
											offset += pad;
										} else {
											hr = (HRESULT)0x8007046C;
										}
									}
								}
								if (hr >= 0 && again) {
									this->loopCount++;
									hr = this->inner->Seek(this->loopStart, 0);
									if (flags & 0x40) {
										if (offset < size) {
											DWORD left = size - offset;
											memset((BYTE *)buffer + offset, this->silence, left);
											offset += left;
										}
										break;
									}
								}
							}
						}
					} while (more && hr >= 0 && offset < size);
					if (done != NULL) {
						*done = offset;
					}
				}
			} else {
				hr = this->ReadWithoutLoop(buffer, size, done, flags);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00177B10
// Status: matching
// Symbol: ??1?$list@UFillRange@@V?$allocator@UFillRange@@@std@@@std@@QAE@XZ

// Address: 0x00177B50
// Status: matching
// Symbol: ?_Buynode@?$list@UFillRange@@V?$allocator@UFillRange@@@std@@@std@@IAEPAU_Node@?$_List_nod@UFillRange@@V?$allocator@UFillRange@@@std@@@2@PAU342@0ABUFillRange@@@Z

// Address: 0x00177C40
// Status: matching
CLoopingStream::CLoopingStream(IUnknown * outer)
 : outer(outer), refCnt(1), inner(NULL), maxLoops(-1), loopStart(0), loopEnd(0), loopCount(0), align(0), silence(0) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_streamObjectCount);
}

// Address: 0x00177B80
// Status: matching
// Removes the ranges, releases the wrapped stream and the outer object; the list goes with the
// members.
CLoopingStream::~CLoopingStream() {
	this->ranges.clear();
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

// Address: 0x00177CE0
// Status: matching
// CLoopingStream::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00177D00
// Status: matching
// Symbol: ?_Incsize@?$list@UFillRange@@V?$allocator@UFillRange@@@std@@@std@@IAEXI@Z

// Address: 0x00177DB0
// Status: matching
// Slot 12: appends a range (copied) to the list; a range that ends at 0 is first given the end
// of the window. No range, or no wrapped stream, fails.
HRESULT __stdcall CLoopingStream::AddRange(FillRange * range) {
	if (this->inner != NULL) {
		if (range != NULL) {
			FillRange copy = *range;
			if (copy.end.QuadPart == 0) {
				this->inner->GetLength(&copy.end.QuadPart);
			}
			this->ranges.push_back(copy);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00177E40
// Status: matching
// The node's start is saved in a union by QuadPart and copied whole into the node's end. With the cut read straight
// from the node, the low half of range->end kept the test's register into the rest; with the saved start live from
// the top of the split, the low half is cut there and read again for the rest, as in the original.
// Slot 13: removes a range from the list. No range empties the list (and fails). Every stored
// range that the removed one covers goes; one that covers it (from inside, on both sides) is
// cut at its start and the rest, a node from its old end to the removed end, is linked in
// before it (the original stores the start of the range as its new end there and keeps going
// from the new node); one that overlaps on a side is trimmed on that side.
HRESULT __stdcall CLoopingStream::RemoveRange(FillRange * range) {
	if (this->inner != NULL) {
		if (range != NULL) {
			FillRangeList::iterator it = this->ranges.begin();
			while (it != this->ranges.end()) {
				if (range->start.QuadPart <= it->start.QuadPart && range->end.QuadPart >= it->end.QuadPart) {
					it = this->ranges.erase(it);
				} else if (range->start.QuadPart > it->start.QuadPart && range->end.QuadPart < it->end.QuadPart) {
					FillRange rest;
					StreamPos start;
					start.QuadPart = it->start.QuadPart;
					rest.start.QuadPart = it->end.QuadPart;
					rest.end.QuadPart = range->end.QuadPart;
					it->end = start;
					it = this->ranges.insert(it, rest);
				} else {
					if (it->start.QuadPart > range->start.QuadPart) {
						if (it->start.QuadPart < range->end.QuadPart) {
							it->start = range->end;
						}
					}
					if (it->end.QuadPart > range->start.QuadPart && it->end.QuadPart < range->end.QuadPart) {
						it->end = range->start;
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
