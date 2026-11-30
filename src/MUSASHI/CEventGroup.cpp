/* JSRF Decompilation: MUSASHI/CEventGroup.cpp
MUSASHI, 0x00179A20-0x0017A5BF: the event group, vtable 0x001E4130, see CEventGroup.hpp.

Evidence for the edges. The vtable 0x001E4130 (QueryInterface 0x00179A50, AddRef 0x00177FE0,
Release 0x00165E90, 0x00179FA0, 0x00179A20, 0x0017A3E0, 0x00179B80, 0x00179BD0, 0x0017A5C0,
0x00179C70, 0x00179DB0, 0x00179C20 and the scalar deleting destructor 0x00179F80) has the
constructor at 0x0017A2A0 and the destructor at 0x00179E50; the object starts at its slot 4,
0x00179A20, after the event object CEvent (Event.cpp, whose slot 4 is the same
code and folds into this one). Between the methods lie the instances of the
STL helpers that the group needs: std::string::compare (0x00179AE0), the vector's fill
(0x00179B60, 0x00179D80), _Xlen (0x00179F00), _Insert_n (0x0017A000) and push_back (0x0017A330);
the recursion 0x0017A3A0 collects the handles for the wait 0x0017A3E0. The slot 8 function
0x0017A5C0 (a push_back of the child) is the last function of the object and belongs to this
unit; it is outside the assignment of this file (the proposal puts an edge at 0x0017A5C0, but
the vtable and the call to push_back 0x0017A330 show otherwise); the constructor 0x0017A610 of
the next vtable (0x001E4190, a class factory) starts the next object.

Order. The file is written constructor, destructor, members. The destructor calls the member that
drops the children, defined behind it, and waits for it; the scalar deleting destructor, behind the
constructor, waits for the destructor and comes out a pass later still, behind the vector's _Xlen
that the destructor's pass brings. Two vectors of pointers give two instances of each helper with
the same code; the fill the image keeps (0x00179B60) is the children vector's, the first to come out.
*/

#include "CEventGroup.hpp"

// SetEvent is a C function of XAPI: under /GX VC7 assumes that it cannot throw. Declared as a C++
// function it may, and the wait 0x0017A3E0 then keeps an unwind state and the stores of the
// handle vector's destructor alive after the wait (the original has neither).

// Address: 0x0017A2A0
// Status: matching
CEventGroup::CEventGroup(IUnknown * outer) : outer(outer), refCnt(1), event(NULL) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_eventObjectCount);
}

// Address: 0x00179E50
// Status: matching
// The destructor (the scalar deleting destructor 0x00179F80 calls it): drops the children,
// closes the event, lets go of the outer object and counts the group off. The name and the
// list of children are destroyed after it.
CEventGroup::~CEventGroup() {
	this->CEventGroup::RemoveChild(NULL);
	if (this->event != NULL) {
		CloseHandle(this->event);
		this->event = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_eventObjectCount);
}

// Address: 0x00179F80
// Status: matching
// CEventGroup::`scalar_deleting_destructor': generated with the vtable.

// Address: 0x00179A20
// Status: matching
// Hands out the event handle.
HRESULT __stdcall CEventGroup::GetEvent(HANDLE * out) {
	if (this->event != NULL) {
		if (out != NULL) {
			*out = this->event;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00179A50
// Status: matching
// QueryInterface: IUnknown and the interface 0x001E40DC give the object; everything else goes
// to the outer object.
HRESULT __stdcall CEventGroup::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CEventGroup)) {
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

// Address: 0x00179AE0
// Status: matching
// Symbol: ?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHIIPBDI@Z

// Address: 0x00179B60
// Status: matching
// Symbol: ?fill@std@@YAXV?$_Ptrit@PAUCEventGroup@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@1@0ABQAUCEventGroup@@@Z

// Address: 0x00179B80
// Status: matching
// Sets the event; with the argument 1 the children's events are set too.
HRESULT __stdcall CEventGroup::SetEventTree(DWORD recurse) {
	if (this->event != NULL) {
		SetEvent(this->event);
		if (recurse == 1) {
			for (std::vector<CEventGroup *>::iterator it = this->children.begin(); it != this->children.end(); ++it) {
				if (*it != NULL) {
					(*it)->SetEventTree(1);
				}
			}
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00179BD0
// Status: matching
// Resets the event; with the argument 1 the children's events are reset too.
HRESULT __stdcall CEventGroup::ResetEventTree(DWORD recurse) {
	if (this->event != NULL) {
		ResetEvent(this->event);
		if (recurse == 1) {
			for (std::vector<CEventGroup *>::iterator it = this->children.begin(); it != this->children.end(); ++it) {
				if (*it != NULL) {
					(*it)->ResetEventTree(1);
				}
			}
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00179C20
// Status: matching
// Copies the name out; the buffer must hold the whole name.
HRESULT __stdcall CEventGroup::GetName(char * buffer, UINT size) {
	if (buffer != NULL && size != 0) {
		if (size >= this->name.size()) {
			lstrcpyA(buffer, this->name.c_str());
			return S_OK;
		}
		return TYPE_E_BUFFERTOOSMALL;
	}
	return E_INVALIDARG;
}

// Address: 0x00179C70
// Status: matching
// Hands out a child (with a reference): the index-th child whose name is the given one, or
// without a name the child at the index. The original writes through the output pointer
// without testing it on the failure path (a null pointer is a crash there).
HRESULT __stdcall CEventGroup::GetChild(const char * name, UINT index, CEventGroup * * out) {
	HRESULT hr;
	if (this->event != NULL) {
		if (index < this->children.size() && out != NULL) {
			if (name != NULL) {
				*out = NULL;
				UINT found = 0;
				hr = E_FAIL;
				for (std::vector<CEventGroup *>::iterator it = this->children.begin(); it != this->children.end(); ++it) {
					CEventGroup * child = (CEventGroup *)*it;
					if (child != NULL) {
						if (child->name.compare(name) == 0) {
							if (found == index) {
								child->AddRef();
								*out = child;
								hr = S_OK;
								break;
							}
							++found;
						}
					}
				}
			} else {
				CEventGroup * child = this->children[index];
				if (child != NULL) {
					child->AddRef();
					*out = child;
					hr = S_OK;
				} else {
					*out = NULL;
					hr = E_FAIL;
				}
			}
		} else {
			*out = NULL;
			hr = E_FAIL;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00179D80
// Status: matching
// Symbol: ?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPAPAXIABQAX@Z

// Address: 0x00179DB0
// Status: matching
// One result variable for both branches, set to E_FAIL before the search and left with `break`
// (the original loads E_FAIL into eax before the loop), with the list end cached.
// Removes a child (releases it and clears its place); without a child it releases all of them
// and frees the list.
HRESULT __stdcall CEventGroup::RemoveChild(CEventGroup * child) {
	HRESULT hr;
	if (child != NULL) {
		hr = E_FAIL;
		std::vector<CEventGroup *>::iterator it = this->children.begin();
		std::vector<CEventGroup *>::iterator end = this->children.end();
		for (; it != end; ++it) {
			if (*it == child) {
				if (*it != NULL) {
					(*it)->Release();
					*it = NULL;
				}
				hr = S_OK;
				break;
			}
		}
	} else {
		for (std::vector<CEventGroup *>::iterator it = this->children.begin(); it != this->children.end(); ++it) {
			if (*it != NULL) {
				(*it)->Release();
				*it = NULL;
			}
		}
		this->children.clear();
		hr = S_OK;
	}
	return hr;
}

// Address: 0x00179F00
// Status: matching
// Symbol: ?_Xlen@?$vector@PAXV?$allocator@PAX@std@@@std@@IBEXXZ

// Address: 0x00179FA0
// Status: matching
// Creates the event (once) and remembers its name. The error of CreateEvent is read and
// dropped (the result is always success, a defect of the original).
HRESULT __stdcall CEventGroup::MakeEvent(void * attributes, BOOL manualReset, BOOL initialState, const char * eventName) {
	if (this->event == NULL) {
		if (eventName != NULL) {
			this->name = eventName;
		}
		this->event = CreateEventA(attributes, manualReset, initialState, eventName);
		if (this->event == NULL) {
			HRESULT hr = HRESULT_FROM_WIN32(GetLastError());
		}
	}
	return S_OK;
}

// Address: 0x0017A000
// Status: matching
// Symbol: ?_Insert_n@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXV?$_Ptrit@PAXHPAPAXAAPAXPAPAXAAPAX@2@IABQAX@Z
// Unlike the other instances of _Insert_n for pointers, this one has no try block around the
// fill off the end: _Ufill was compiled before it here and is known not to throw.

// Address: 0x0017A330
// Status: matching
// Symbol: ?push_back@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXABQAX@Z

// Address: 0x0017A3A0
// Status: matching
// Collects the event handles of the group and its children.
void CEventGroup::CollectHandles(std::vector<void *> * handles) {
	handles->push_back(this->event);
	for (std::vector<CEventGroup *>::iterator it = this->children.begin(); it != this->children.end(); ++it) {
		if (*it != NULL) {
			(*it)->CollectHandles(handles);
		}
	}
}

// Address: 0x0017A3E0
// Status: matching
// Waits for the group's event or, with children, for any event of the tree (S_FALSE for a
// timeout or an abandoned wait); the index of the signalled handle goes to `which`. A failed
// wait sets the event again.
HRESULT __stdcall CEventGroup::Wait(DWORD milliseconds, DWORD * which) {
	HRESULT hr;
	if (this->event != NULL) {
		if (this->children.size() != 0) {
			std::vector<void *> handles;
			this->CollectHandles(&handles);
			DWORD r = WaitForMultipleObjectsEx(handles.size(), (HANDLE *)&handles[0], FALSE, milliseconds, TRUE);
			if (r <= handles.size()) {
				if (which != NULL) {
					*which = r;
				}
				hr = S_OK;
			} else if (r == WAIT_IO_COMPLETION) {
				hr = S_FALSE;
			} else if (r == WAIT_TIMEOUT) {
				hr = S_FALSE;
			} else if (r == WAIT_ABANDONED_0) {
				hr = S_FALSE;
			} else {
				hr = HRESULT_FROM_WIN32(GetLastError());
			}
		} else {
			DWORD r = WaitForSingleObjectEx(this->event, milliseconds, TRUE);
			if (r == 0) {
				if (which != NULL) {
					*which = 0;
				}
				hr = S_OK;
			} else if (r == WAIT_IO_COMPLETION) {
				hr = S_FALSE;
			} else if (r == WAIT_TIMEOUT) {
				hr = S_FALSE;
			} else if (r == WAIT_ABANDONED_0) {
				hr = S_FALSE;
			} else {
				hr = HRESULT_FROM_WIN32(GetLastError());
			}
		}
		if (hr < 0) {
			SetEvent(this->event);
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0017A5C0
// Status: matching
// Adds a child (with a reference); a group cannot be its own child.
HRESULT __stdcall CEventGroup::AddChild(CEventGroup * child) {
	if (this->event != NULL) {
		if (child != NULL && child != this) {
			child->AddRef();
			this->children.push_back(child);
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}
