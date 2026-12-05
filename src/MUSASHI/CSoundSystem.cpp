/* JSRF Decompilation: MUSASHI/CSoundSystem.cpp
The sound system CSoundSystem with its second interface ISoundDirectSound, 0x001680D0-0x0016954F.

Order. The constructor and the destructor stand at the top of the class and wait for the vector's
members, which are instances and come at the end of the unit. The destructor is defined ahead of
RemoveManager, which it calls, so it comes out a pass behind it and brings the thunks; the scalar
deleting destructor stands behind the constructor, waits for the destructor and comes out a pass
later still, behind the vector's _Xlen.

The adjustor thunks of the second vtable are AddRef, Release, QueryInterface in the image (0x00168FF0,
0x00169000, 0x00169010). With the three members in one class the front end makes them in that vtable's order,
QueryInterface first. AddRef and Release are overridden in a novtable base that holds `outer` (its constructor
stores it ahead of the vtables, as the image does) and QueryInterface in the class, so there are two groups of
thunks, and the front end puts them out in the order of its heap: which group comes first depends on the lengths
of the paths the compiler is given.
*/

#include "CStreamSound.hpp"
#include "CEventGroup.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

inline CSoundSystemBase::CSoundSystemBase(IUnknown * outer) : outer(outer) {
}

inline ULONG __stdcall CSoundSystemBase::AddRef() {
	return _InterlockedIncrement((long *)&((CSoundSystem *)this)->refCnt);
}

// Address: 0x001680D0
// Status: matching
// Quality: stand-in (the result is copied through a second variable, only for the shared exit)
// The result is copied before the failure test, which gives the original's shared exit.
// Creates the sound system (class 0x001E395C, interface 0x001E394C) and initializes it with
// window (slot 3); drops it again when that fails.
HRESULT __stdcall CreateSoundSystem(DWORD window, IUnknown * * out, IUnknown * outer) {
	HRESULT hr;
	if (out != NULL) {
		hr = CreateSoundObject(&g_clsidSoundSystem, outer, 1, &g_iidSoundSystem, (void * *)out);
		if (hr >= 0) {
			CSoundSystem * system = (CSoundSystem *)*out;
			HRESULT init = system->CreateDirectSound(window);
			hr = init;
			if (init < 0 && *out != NULL) {
				(*out)->Release();
				*out = NULL;
			}
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// Address: 0x00168130
// Status: matching
// The size from the file (slot 7) is 64 bit (low and high word; the frame reserves both), only
// the low word is used. new[]/delete[] are the library thunks 0x0017D71B/0x0017D716. The buffer length is a copy of the size (ebx).
// Loads the effects image of a file (D:\Media\Sounds\dsstdfx.bin) into the IDirectSound of a
// sound system: asks the system for its second interface (0x001E391C), that one for the
// IDirectSound, opens the file, reads it into a buffer and downloads it. `location` is the place of the image. The file object lives in the stack slot of the dead first argument.
int __stdcall LoadEffectsImage(DWORD * soundCOM_MAYBE, char * fpath, UINT * location) {
	ISoundDirectSound * second;
	LPDIRECTSOUND directSound;
	HRESULT hr = ((IUnknown *)soundCOM_MAYBE)->QueryInterface(g_iidSoundDirectSound, (void * *)&second);
	if (hr >= 0) {
		hr = second->QueryDirectSound(&g_directSound8, (void * *)&directSound);
		if (hr >= 0) {
			StreamFile * file;
			hr = OpenStream(0, 0, fpath, 0, 4, &file, 0);
			if (hr >= 0) {
				DWORD size[2];
				hr = file->vtbl->GetSize(file, size);
				if (hr >= 0) {
					DWORD length = size[0];
					BYTE * buffer = (BYTE *)operator new[](length);
					hr = file->vtbl->Read(file, buffer, length, 0, 2);
					if (hr >= 0) {
						LPDSEFFECTIMAGEDESC desc;
						hr = IDirectSound_DownloadEffectsImage(directSound, buffer, length, (LPCDSEFFECTIMAGELOC)location, &desc);
					}
					operator delete[](buffer);
				}
				if (file != NULL) {
					file->vtbl->Release(file);
					file = NULL;
				}
			}
			if (directSound != NULL) {
				IDirectSound_Release(directSound);
				directSound = NULL;
			}
		}
		if (second != NULL) {
			second->Release();
		}
	}
	return hr;
}

// Address: 0x001693E0
// Status: matching
// The compiler stores both vtables (the class and its second interface, see the header).
CSoundSystem::CSoundSystem(IUnknown * outer)
 : CSoundSystemBase(outer), refCnt(1), window(0), directSound(NULL), audioFlags(0) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_libraryObjectCount);
}

// Address: 0x00168F60
// Status: matching
// The compiler stores both vtables first (a class with virtual functions), then the body runs.
// Releases the managers, the IDirectSound and the outer object.
CSoundSystem::~CSoundSystem() {
	this->RemoveManager(-1);
	if (this->directSound != NULL) {
		IDirectSound_Release(this->directSound);
		this->directSound = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_libraryObjectCount);
}

// The adjustor thunks of the second vtable 0x001E3A5C (`sub dword ptr [esp + 4], 4` and a jump
// to the body): the compiler makes them for the IUnknown slots the class overrides in both
// bases (see the header). They have no source of their own, so the claims pin the generated
// symbols. AddRef's thunk is also the one of CMemoryStream (CMemoryStream.hpp): both jump to the
// shared body 0x00174C20, so the linker kept one copy.

// Address: 0x001690A0
// Status: matching
// CSoundSystem::`scalar deleting destructor', generated with the vtable.

// Address: 0x00168230
// Status: matching
// Symbol: ?Release@CSoundSystemBase@@UAGKXZ
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CSoundSystemBase::Release() {
	if (_InterlockedDecrement((long *)&((CSoundSystem *)this)->refCnt) == 0) {
		delete (CSoundSystem *)this;
		return 0;
	}
	return ((CSoundSystem *)this)->refCnt;
}

// Address: 0x00168260
// Status: matching
// Slot 34 (the vtable word 0x001E3AF8): copies a sound object of one manager into another place
// of the same manager: gets the manager `managerIndex` (slot 5), the sound object `itemIndex` of
// it (its slot 7), has the manager duplicate it (slot 9 hands the object's own slot 0x14 a place
// for the copy) and enters the copy at `targetIndex` (slot 6). Each reference taken is released
// again, whatever the result was.
HRESULT __stdcall CSoundSystem::CopySoundItem(UINT managerIndex, UINT itemIndex, UINT targetIndex) {
	CSoundManager * manager;
	HRESULT hr = this->GetManager(managerIndex, &manager);
	if (hr >= 0) {
		SoundObject * item;
		hr = manager->GetSound(itemIndex, &item);
		if (hr >= 0) {
			IUnknown * copy;
			hr = manager->MakeCopy(item, (DWORD)&copy);
			if (hr >= 0) {
				hr = manager->EnterSound(targetIndex, copy);
				if (copy != NULL) {
					copy->Release();
					copy = NULL;
				}
			}
			if (item != NULL) {
				item->vtbl->Release(item);
				item = NULL;
			}
		}
		if (manager != NULL) {
			manager->Release();
		}
	}
	return hr;
}

// Address: 0x00168310
// Status: matching
// Symbol: ?QueryInterface@CSoundSystem@@UAGJPBU_GUID@@PAPAX@Z
// QueryInterface: IUnknown and the interface of the vtable 0x001E3A70 give the object, the
// interface 0x001E391c the second vtable at +4; everything else goes to the outer object.
HRESULT __stdcall CSoundSystem::QueryInterface(const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &g_iidSoundSystem)) {
		*out = this;
		this->AddRef();
		return S_OK;
	}
	if (SameIID(riid, &g_iidSoundDirectSound)) {
		ISoundDirectSound * second = this;
		*out = second;
		second->AddRef();
		return S_OK;
	}
	if (this->outer != NULL) {
		return this->outer->QueryInterface(*riid, out);
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// Address: 0x00168400
// Status: matching
// Quality: stand-in (the second interface's slot is defined on the interface and reaches the object at this - 4 through a byte cast, where CSoundSystem's own override belongs)
// QueryInterface of the second vtable: hands out the IDirectSound for its interface id.
HRESULT __stdcall ISoundDirectSound::QueryDirectSound(const IID * riid, void * * out) {
	CSoundSystem * self = (CSoundSystem *)((char *)this - 4);
	if (self->directSound != NULL) {
		if (out != NULL) {
			if (SameIID(riid, &g_directSound8)) {
				IDirectSound_AddRef(self->directSound);
				*out = self->directSound;
				return S_OK;
			}
			*out = NULL;
			return E_NOINTERFACE;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168480
// Status: matching
// Quality: stand-in (the window and the interface are copied to locals before the call, only to order the loads)
// Slot 3: creates the IDirectSound once.
HRESULT __stdcall CSoundSystem::CreateDirectSound(DWORD window) {
	HRESULT hr;
	if (this->directSound != NULL) {
		hr = CO_E_ALREADYINITIALIZED;
	} else {
		this->audioFlags = XGetAudioFlags();
		this->window = window;
		hr = DirectSoundCreate(NULL, &this->directSound, NULL);
		if (hr >= 0) {
			DirectSoundUseFullHRTF();
			DWORD level = this->window;
			LPDIRECTSOUND sound = this->directSound;
			hr = IDirectSound_SetCooperativeLevel(sound, (HWND)level, 3);
			if (hr >= 0) {
				IDirectSound_Compact(this->directSound);
			}
		}
	}
	return hr;
}

// Address: 0x001684E0
// Status: matching
HRESULT __stdcall CSoundSystem::GetSpeakerConfig(DWORD * config) {
	if (this->directSound != NULL) {
		return IDirectSound_GetSpeakerConfig(this->directSound, config);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168500
// Status: matching
// Quality: stand-in (the size is the number 16 where sizeof(DSCAPS) belongs, and the interface is copied to a local before the call to order the loads)
HRESULT __stdcall CSoundSystem::GetCaps(DSCAPS * caps) {
	if (this->directSound != NULL) {
		if (caps != NULL) {
			IDirectSound_Compact(this->directSound);
			memset(caps, 0, sizeof(DSCAPS));
			LPDIRECTSOUND sound = this->directSound;
			return IDirectSound_GetCaps(sound, caps);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168550
// Status: matching
// Slot 7: lets every manager do its work, then commits the deferred settings.
HRESULT __stdcall CSoundSystem::UpdateManagers() {
	if (this->managers.size() != 0) {
		HRESULT hr = S_OK;
		for (SoundManagerVector::iterator it = this->managers.begin(); it != this->managers.end(); ++it) {
			CSoundManager * manager = *it;
			if (manager != NULL) {
				hr = manager->UpdatePlayback();
			}
		}
		IDirectSound_CommitDeferredSettings(this->directSound);
		DirectSoundDoWork();
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001685B0
// Status: matching
// Forwards slot 0x30 to the manager of an index.
HRESULT __stdcall CSoundSystem::FillSoundParams(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->FillParams(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168610
// Status: matching
// Forwards slot 0x34 to the manager of an index.
HRESULT __stdcall CSoundSystem::ApplySoundParams(UINT index, DWORD a, SoundParameters * b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->ApplyParams(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168670
// Status: matching
// Forwards slot 0x38 to the manager of an index.
HRESULT __stdcall CSoundSystem::GetSoundState(UINT index, DWORD a, DWORD * b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->GetStateFlags(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001686D0
// Status: matching
// Forwards slot 0x3C to the manager of an index.
HRESULT __stdcall CSoundSystem::StartSound(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->StartPlaying(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168730
// Status: matching
// Forwards slot 0x40 to the manager of an index.
HRESULT __stdcall CSoundSystem::StopSoundItem(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->StopPlayback(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168790
// Status: matching
// Forwards slot 0x44 to the manager of an index.
HRESULT __stdcall CSoundSystem::SetSoundPosition(UINT index, DWORD a, DWORD b, DWORD c) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->SetPosition(a, b, c);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001687F0
// Status: matching
// Forwards slot 0x64 to the manager of an index.
HRESULT __stdcall CSoundSystem::GetSoundPosition(UINT index, DWORD a, DWORD b, DWORD c) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->GetPosition(a, b, c);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168850
// Status: matching
// Forwards slot 0x48 to the manager of an index.
HRESULT __stdcall CSoundSystem::SetSoundVolumeRange(UINT index, DWORD a, DWORD b, DWORD c) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->SetVolumeRange(a, b, c);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001688B0
// Status: matching
// Forwards slot 0x4C to the manager of an index.
HRESULT __stdcall CSoundSystem::CreateSoundParts(UINT index, DWORD a) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->CreateParts(a);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168910
// Status: matching
// Forwards slot 0x50 to the manager of an index.
HRESULT __stdcall CSoundSystem::ResetSound(UINT index, DWORD a) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->Reset(a);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168970
// Status: matching
// Forwards slot 0x54 to the manager of an index.
HRESULT __stdcall CSoundSystem::SetSoundFormat(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->SetFormat(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001689D0
// Status: matching
// Forwards slot 0x58 to the manager of an index.
HRESULT __stdcall CSoundSystem::GetSoundFormat(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->GetFormat(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168A30
// Status: matching
// Forwards slot 0x5C to the manager of an index.
HRESULT __stdcall CSoundSystem::ForwardNotImplemented_MAYBE(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->CallNotImplemented_MAYBE(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168A90
// Status: matching
// Forwards slot 0x60 to the manager of an index.
HRESULT __stdcall CSoundSystem::PauseSound(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->SetPaused(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168AF0
// Status: matching
// Slot 5: hands out the manager of an index, with a reference.
HRESULT __stdcall CSoundSystem::GetManager(UINT index, CSoundManager * * out) {
	if (this->managers.size() != 0) {
		if (out != NULL) {
			if (index < this->managers.size()) {
				CSoundManager * manager = this->managers[index];
				if (manager != NULL) {
					manager->AddRef();
					*out = manager;
					return S_OK;
				}
			}
			return DIERR_OBJECTNOTFOUND;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168B60
// Status: matching
// Forwards slot 0x68 to the manager of an index.
HRESULT __stdcall CSoundSystem::ApplyGroupParams(UINT index, DWORD a, SoundParameters * b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->ApplyParamsToGroup(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168BC0
// Status: matching
// Forwards slot 0x6C to the manager of an index.
HRESULT __stdcall CSoundSystem::AddSoundBlock(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->AddBlock(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168C20
// Status: matching
// Forwards slot 0x70 to the manager of an index.
HRESULT __stdcall CSoundSystem::AddSoundQueueEntry(UINT index, DWORD a, DWORD b, DWORD c) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->AddQueueEntry(a, b, c);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168C80
// Status: matching
// Forwards slot 0x74 to the manager of an index.
HRESULT __stdcall CSoundSystem::StartSoundQueueEntry(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->StartQueueEntry(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168CE0
// Status: matching
// Forwards slot 0x78 to the manager of an index.
HRESULT __stdcall CSoundSystem::GetSoundCurrentBlock(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->GetCurrentBlock(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168D40
// Status: matching
// Forwards slot 0x7C to the manager of an index.
HRESULT __stdcall CSoundSystem::SetSoundCurrentBlock(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->SetCurrentBlock(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168DA0
// Status: matching
// Forwards slot 0x80 to the manager of an index.
HRESULT __stdcall CSoundSystem::SetSoundNotifyDescription(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->SetNotifyDescription(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168E00
// Status: matching
// Forwards slot 0x84 to the manager of an index.
HRESULT __stdcall CSoundSystem::GetSoundNotifyDescription(UINT index, DWORD a, DWORD b) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->GetNotifyDescription(a, b);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168E60
// Status: matching
// Forwards slot 0x88 to the manager of an index.
HRESULT __stdcall CSoundSystem::GetSoundLength(UINT index, DWORD a, DWORD b, DWORD c) {
	if (this->managers.size() != 0) {
		if (index < this->managers.size()) {
			CSoundManager * manager = this->managers[index];
			if (manager != NULL) {
				return manager->GetLength(a, b, c);
			}
		}
		return DIERR_OBJECTNOTFOUND;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00168EC0
// Status: matching
// The bounds test is size() alone, as in 0x00169E90.
// Slot 6: releases the manager of an index, or all of them (and the vector) for -1.
HRESULT __stdcall CSoundSystem::RemoveManager(int index) {
	if (index == -1) {
		for (SoundManagerVector::iterator it = this->managers.begin(); it != this->managers.end(); ++it) {
			CSoundManager * manager = *it;
			if (manager != NULL) {
				manager->Release();
				*it = NULL;
			}
		}
		this->managers.clear();
		return S_OK;
	}
	if ((UINT)index < this->managers.size()) {
		CSoundManager * manager = this->managers[index];
		if (manager != NULL) {
			manager->Release();
			this->managers[index] = NULL;
		}
	}
	return S_OK;
}

// Address: 0x00168FF0
// Status: matching
// Symbol: ?AddRef@CSoundSystemBase@@W3AGKXZ

// Address: 0x00169000
// Status: matching
// Symbol: ?Release@CSoundSystemBase@@W3AGKXZ

// Address: 0x00169010
// Status: matching
// Symbol: ?QueryInterface@CSoundSystem@@W3AGJPBU_GUID@@PAPAX@Z

// Address: 0x00169020
// Status: matching
// Symbol: ?_Xlen@?$vector@PAUCSoundManager@@V?$allocator@PAUCSoundManager@@@std@@@std@@IBEXXZ

// Address: 0x001690C0
// Status: matching
// Symbol: ?_Insert_n@?$vector@PAUCSoundManager@@V?$allocator@PAUCSoundManager@@@std@@@std@@IAEXV?$_Ptrit@PAUCSoundManager@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@2@IABQAUCSoundManager@@@Z

// Address: 0x00169360
// Status: matching
// Symbol: ?resize@?$vector@PAUCSoundManager@@V?$allocator@PAUCSoundManager@@@std@@@std@@QAEXIPAUCSoundManager@@@Z

// Address: 0x00169460
// Status: matching
// Slot 4: creates the manager of an index (once), sets it up for the IDirectSound with the
// description and enters it into the vector. The caller can get a reference to it.
HRESULT __stdcall CSoundSystem::CreateManager(UINT index, void * setup, CSoundManager * * out) {
	HRESULT hr;
	if (index >= this->managers.size() || this->managers[index] == NULL) {
		CSoundManager * manager = new CSoundManager(NULL);
		if (manager == NULL) {
			hr = E_OUTOFMEMORY;
		} else {
			hr = manager->InitSounds(this->directSound, (SoundSetup *)setup);
			if (hr >= 0) {
				if (index >= this->managers.size()) {
					this->managers.resize(index + 1, NULL);
				}
				this->managers[index] = manager;
				if (out != NULL) {
					manager->AddRef();
					*out = manager;
				}
			} else {
				manager->Release();
			}
		}
	} else {
		hr = CO_E_ALREADYINITIALIZED;
	}
	return hr;
}

// Address: 0x00265198
LONG g_libraryObjectCount = 0;

// The server lock count beside the object count; the factory's LockServer counts in g_factoryLockCount.
// Address: 0x0026519C
LONG g_libraryServerLocks_MAYBE = 0;
