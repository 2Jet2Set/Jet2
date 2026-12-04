/* JSRF Decompilation: MUSASHI/SoundManager.cpp
The sound manager CSoundManager and the vectors it owns. The object before it
instantiates the same vector code for its vector of managers; separate objects are why the
linker keeps both copies.
*/

#include "fold_SoundManager.h"
#include "CStreamSound.hpp"
#include "CEventGroup.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// Address: 0x0016B100
// Status: matching
CSoundManager::CSoundManager(IUnknown * outer)
 : outer(outer), refCnt(1), directSound(NULL) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_libraryObjectCount);
}

// Address: 0x00169550
// Status: matching
ULONG __stdcall CSoundManager::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		if (this != NULL) {
			delete this;
		}
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00169580
// Status: matching
HRESULT __stdcall CSoundManager::MakeCopy(SoundObject * item, DWORD out) {
	if (item != NULL) {
		return item->vtbl->MakeCopy(item, out);
	}
	return E_INVALIDARG;
}

// Address: 0x001695A0
// Status: matching
// Quality: stand-in (the record is cleared and sized with the number 0x23C where sizeof belongs, and pointers are passed and stored as DWORD words)
// The two interface pointers are locals of their blocks: the temporary of the `new`s then
// shares the slot of `item`.
// Slot 5 of the manager: creates a sound object from a 0x38 byte description (size field 0x38
// and the flag 0x2 required; CO_E_NOTINITIALIZED without the IDirectSound). Builds the 0x23C
// byte creation record from the flag bits of the description, then either hands it to an
// existing object of the index (flag 0x20000: its slot 0x54, then 0x38 unless the sign bit is
// set) or creates a stream object (0x848 bytes, when the record has 0x10) or a sound object
// (0x970 bytes), initializes it (slot 3, then 0x38 unless the sign bit is set), enters it at
// the index (slot 6) and, with flag 0x10000, into a group (slot 10).
// Defect of the original: an invalid description returns the uninitialized result (the
// compiler homes it in the slot of the interface pointer).
HRESULT __stdcall CSoundManager::CreateSound(SoundCreationEntry * desc) {
	HRESULT hr;
	SoundCreationRecord record;
	if (this->directSound != NULL) {
		if (desc != NULL && desc->size == 0x38 && (desc->flags & 0x2)) {
			DWORD flags = desc->flags;
			memset(&record, 0, 0x23C);
			record.size = 0x23C;
			record.directSound = this->directSound;
			record.flags = 0x80000001;
			if (flags & 0x1) {
				record.flags = 0x80000003;
				record.bufferFlags = desc->bufferFlags;
			}
			if (flags & 0x8) {
				record.flags |= 0x20;
				record.formatOrSource_MAYBE = desc->headFormat_MAYBE;
			} else if ((flags & 0x2000) && desc->headFormat_MAYBE != 0) {
				record.flags |= 0x800;
				record.streamFormat_MAYBE = desc->headFormat_MAYBE;
			}
			if (flags & 0x20) {
				record.flags |= 0x40;
				record.valueOrSize_MAYBE = desc->name_MAYBE;
			} else if ((flags & 0x10) && desc->name_MAYBE != 0) {
				record.flags |= 0x4;
				strncpy(record.name, (const char *)desc->name_MAYBE, sizeof(record.name));
				record.name[sizeof(record.name) - 1] = 0;
			}
			flags = desc->flags;
			if (flags & 0x80) {
				record.flags |= 0x80;
				record.soundFormat_MAYBE = desc->soundFormat_MAYBE;
			} else if ((flags & 0x100) && desc->soundFormat_MAYBE != 0) {
				record.flags |= 0x200;
				record.formatOrSource_MAYBE = desc->soundFormat_MAYBE;
			} else if ((flags & 0x40) && desc->soundFormat_MAYBE != 0) {
				record.flags |= 0x8;
				strncpy(record.name2, (const char *)desc->soundFormat_MAYBE, sizeof(record.name2));
				record.name2[sizeof(record.name2) - 1] = 0;
			}
			flags = desc->flags;
			if (flags & 0x800) {
				record.flags |= 0x100;
				record.sizeWord_MAYBE = (WORD)desc->dataSize_MAYBE;
			} else if ((flags & 0x400) && desc->dataSize_MAYBE != 0) {
				record.flags |= 0x400;
				record.valueOrSize_MAYBE = desc->dataSize_MAYBE;
			} else if ((flags & 0x200) && desc->dataSize_MAYBE != 0) {
				record.flags |= 0x10;
				record.regionLength = desc->dataSize_MAYBE;
			}
			if ((flags & 0x1000) && desc->algorithmGuid_MAYBE != NULL) {
				record.flags |= 0x1000;
				record.region[0] = desc->algorithmGuid_MAYBE[0];
				record.region[1] = desc->algorithmGuid_MAYBE[1];
				record.region[2] = desc->algorithmGuid_MAYBE[2];
				record.region[3] = desc->algorithmGuid_MAYBE[3];
			}
			if (flags & 0x8000) {
				record.loopMode = desc->playFlags_MAYBE;
			}
			if ((flags & 0x8000) && (desc->playFlags_MAYBE & 0x10)) {
				record.loopStart_MAYBE = desc->playValue_MAYBE;
			}
			if (flags & 0x4) {
				SoundObject * item;
				if (this->GetSound(desc->source, &item) >= 0) {
					item->vtbl->AddRef(item);
					record.flags |= 0x8000;
					record.formatOrSource_MAYBE = (DWORD)item;
					if (item != NULL) {
						item->vtbl->Release(item);
					}
				}
			}
			if (desc->flags & 0x20000) {
				SoundObject * existing;
				hr = this->GetSound(desc->index, &existing);
				if (hr >= 0) {
					hr = existing->vtbl->AddBlock(existing, (DWORD)&record);
					if (hr >= 0 && !(desc->flags & 0x80000000)) {
						hr = existing->vtbl->CreateParts(existing);
					}
					if (existing != NULL) {
						existing->vtbl->Release(existing);
					}
				}
			} else {
				SoundObject * object;
				if (record.flags & 0x10) {
					object = (SoundObject *)new CStreamSound(NULL);
				} else {
					object = (SoundObject *)new CSoundBuffer(NULL);
				}
				if (object == NULL) {
					hr = E_OUTOFMEMORY;
				} else {
					hr = object->vtbl->InitFromDesc(object, &record);
					if (hr >= 0) {
						if (!(desc->flags & 0x80000000)) {
							hr = object->vtbl->CreateParts(object);
						}
						if (hr >= 0) {
							hr = this->EnterSound(desc->index, (IUnknown *)object);
							if (hr >= 0 && (desc->flags & 0x10000)) {
								this->AddSoundToGroup(desc->group, (IUnknown *)object);
							}
						}
					}
					object->vtbl->Release(object);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169960
// Status: matching
HRESULT __stdcall CSoundManager::FillParams(DWORD index, DWORD params) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->FillParams(item, params);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x001699B0
// Status: matching
// Slot 14. The sound objects are handed out by an index (slot 7, with a reference); the
// wrappers call one slot of the object and let go of it again. The reference lives in the
// stack slot of the dead argument (the compiler reuses it). One result variable and a single
// return place the callee-saved push and the failure exits as the original.
HRESULT __stdcall CSoundManager::GetStateFlags(DWORD index, DWORD * flags) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->GetStateFlags(item, flags);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169A00
// Status: matching
HRESULT __stdcall CSoundManager::GetPosition(DWORD index, DWORD position, DWORD flags) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->GetPosition(item, position, flags);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169A60
// Status: matching
HRESULT __stdcall CSoundManager::GetFormat(DWORD index, DWORD format) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->GetFormat(item, format);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169AB0
// Status: matching
HRESULT __stdcall CSoundManager::AddBlock(DWORD index, DWORD desc) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->AddBlock(item, desc);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169B00
// Status: matching
HRESULT __stdcall CSoundManager::AddQueueEntry(DWORD index, DWORD offset, DWORD flags) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->AddQueueEntry(item, offset, flags);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169B60
// Status: matching
HRESULT __stdcall CSoundManager::StartQueueEntry(DWORD index, DWORD entry) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->StartQueueEntry(item, entry);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169BB0
// Status: matching
HRESULT __stdcall CSoundManager::GetCurrentBlock(DWORD index, DWORD block) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->GetCurrentBlock(item, block);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169C00
// Status: matching
HRESULT __stdcall CSoundManager::SetCurrentBlock(DWORD index, DWORD block) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->SetCurrentBlock(item, block);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169C50
// Status: matching
HRESULT __stdcall CSoundManager::SetNotifyDescription(DWORD index, DWORD description) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->SetNotifyDescription(item, description);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169CA0
// Status: matching
HRESULT __stdcall CSoundManager::GetNotifyDescription(DWORD index, DWORD description) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->GetNotifyDescription(item, description);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169CF0
// Status: matching
HRESULT __stdcall CSoundManager::GetLength(DWORD index, DWORD length, DWORD flags) {
	HRESULT hr;
	if (this->directSound != NULL) {
		SoundObject * item;
		hr = this->GetSound(index, &item);
		if (hr >= 0) {
			hr = item->vtbl->GetLength(item, length, flags);
			if (item != NULL) {
				item->vtbl->Release(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169D50
// Status: matching
// One result variable with a single return gives the original's register assignment (riid in
// eax); the early returns put it in edx.
// Anything else than IUnknown and the manager's own interface is forwarded to the outer object.
HRESULT __stdcall CSoundManager::QueryInterface(const IID * riid, void * * out) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &g_soundManagerIid)) {
		*out = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->outer != NULL) {
		hr = this->outer->QueryInterface(*riid, out);
	} else {
		*out = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x00169DE0
// Status: matching
// Quality: stand-in (the entries are walked at a byte offset stepped by the number 0x38 and cast where an array of SoundCreationEntry belongs)
// One return through a result variable; the counter and the byte offset start together
// (`i = offset = 0`, which makes VC7 keep the zero in ebp from the prologue and compare with it)
// and step together in the loop header. The test after the loop is written `0 > hr` (with
// `hr < 0` VC7 allocates the result differently). The result is uninitialized for a setup without
// entries (a defect of the original: it is read from the counter's slot, which holds 0).
// Takes the IDirectSound (with a reference) and creates a sound object for each of the
// entries of the setup (slot 5); when one fails, all are released (slot 8) and so is the
// IDirectSound.
HRESULT __stdcall CSoundManager::InitSounds(LPDIRECTSOUND directSound, SoundSetup * setup) {
	HRESULT result;
	HRESULT hr;
	UINT i;
	UINT offset;
	if (this->directSound != NULL) {
		result = CO_E_ALREADYINITIALIZED;
	} else if (directSound == NULL || setup == NULL || setup->size != 0xC) {
		result = E_INVALIDARG;
	} else {
		IDirectSound_AddRef(directSound);
		this->directSound = directSound;
		for (i = offset = 0; i < setup->count; i++, offset += 0x38) {
			hr = this->CreateSound((SoundCreationEntry *)(setup->entries + offset));
			if (hr < 0) {
				break;
			}
		}
		result = hr;
		if (0 > hr) {
			this->RemoveSound(NULL);
			if (hr < 0 && this->directSound != NULL) {
				IDirectSound_Release(this->directSound);
				this->directSound = NULL;
			}
		}
	}
	return result;
}

// Address: 0x00169E90
// Status: matching
// The bounds test is the vector's size() alone (its null test included); a separate
// `first != NULL &&` keeps the first pointer in a register instead of reloading it. The item is read through
// begin() + index, as the class's loops start at begin() + 1: through operator[] the function waits a pass for that
// instance and comes out behind the next two.
// Slot 7: hands out the sound object of an index, with a reference.
HRESULT __stdcall CSoundManager::GetSound(UINT index, SoundObject * * out) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (out != NULL) {
			if (index < this->sounds.size()) {
				SoundObject * item = (SoundObject *)*(this->sounds.begin() + index);
				if (item != NULL) {
					item->vtbl->AddRef(item);
					*out = item;
					return S_OK;
				}
			}
			*out = NULL;
		}
		hr = DIERR_OBJECTNOTFOUND;
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169EF0
// Status: matching
// The group pointer local for the start (only the end is reread in the loop) gives the
// original's [edx + ebx + 8] for the reload: without it VC7 writes [ebx + edx + 8] (the
// base/index rule of docs/compiler.md). The bounds test is size() alone.
// Calls slot 7 of every sound object of a group.
HRESULT __stdcall CSoundManager::ApplyParamsToGroup(UINT group, SoundParameters * params) {
	HRESULT hr;
	if (group < this->groups.size()) {
		SoundObjectVector * sounds = &this->groups[group];
		for (SoundObjectVector::iterator it = sounds->begin(); it != this->groups[group].end(); ++it) {
			SoundObject * item = (SoundObject *)*it;
			item->vtbl->ApplyParams(item, params);
		}
		hr = S_OK;
	} else {
		hr = E_FAIL;
	}
	return hr;
}

// Address: 0x00169F50
// Status: matching
// Calls slot 8 of every sound object; the result is the last one's.
HRESULT __stdcall CSoundManager::UpdatePlayback() {
	HRESULT hr;
	if (this->directSound != NULL) {
		hr = S_OK;
		for (SoundObjectVector::iterator it = this->sounds.begin(); it != this->sounds.end(); ++it) {
			SoundObject * item = (SoundObject *)*it;
			if (item != NULL) {
				hr = item->vtbl->UpdatePlayback(item);
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00169FA0
// Status: matching
HRESULT __stdcall CSoundManager::ApplyParams(int index, SoundParameters * params) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->ApplyParams(sound, params);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->ApplyParams(item, params);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A030
// Status: matching
HRESULT __stdcall CSoundManager::StartPlaying(int index, DWORD flags) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->StartPlaying(sound, flags);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->StartPlaying(item, flags);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A0C0
// Status: matching
HRESULT __stdcall CSoundManager::StopPlayback(int index, DWORD flags) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->StopPlayback(sound, flags);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->StopPlayback(item, flags);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A150
// Status: matching
HRESULT __stdcall CSoundManager::SetPosition(int index, DWORD ms, DWORD origin) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->SetPosition(sound, ms, origin);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->SetPosition(item, ms, origin);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A1F0
// Status: matching
HRESULT __stdcall CSoundManager::SetVolumeRange(int index, DWORD minVolume, DWORD maxVolume) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->SetVolumeRange(sound, minVolume, maxVolume);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->SetVolumeRange(item, minVolume, maxVolume);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A290
// Status: matching
HRESULT __stdcall CSoundManager::CreateParts(int index) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->CreateParts(sound);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->CreateParts(item);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A310
// Status: matching
HRESULT __stdcall CSoundManager::Reset(int index) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->Reset(sound);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->Reset(item);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A390
// Status: matching
HRESULT __stdcall CSoundManager::SetFormat(int index, DWORD format) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->SetFormat(sound, format);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->SetFormat(item, format);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A420
// Status: matching
// Slot 23: calls slot 0x48 of every sound object (or of the one at the index), the E_NOTIMPL stub of the objects.
HRESULT __stdcall CSoundManager::CallNotImplemented_MAYBE(int index, DWORD value) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->NotImplemented_MAYBE(sound, value);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->NotImplemented_MAYBE(item, value);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A4B0
// Status: matching
HRESULT __stdcall CSoundManager::SetPaused(int index, DWORD paused) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (index == -1) {
			for (SoundObjectVector::iterator it = this->sounds.begin() + 1; it != this->sounds.end(); ) {
				SoundObject * sound = (SoundObject *)*it++;
				if (sound != NULL) {
					sound->vtbl->SetPaused(sound, paused);
				}
			}
			hr = S_OK;
		} else {
			SoundObject * item;
			hr = this->GetSound(index, &item);
			if (hr >= 0) {
				hr = item->vtbl->SetPaused(item, paused);
				if (item != NULL) {
					item->vtbl->Release(item);
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A540
// Status: matching
// Symbol: ?copy@std@@YAPAPAUCSoundBuffer@@V?$_Ptrit@PAUCSoundBuffer@@HPBQAU1@ABQAU1@PAPAU1@AAPAU1@@1@0PAPAU2@@Z

// Address: 0x0016A570
// Status: matching
// Symbol: ?_Ucopy@?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@IAEPAPAUCSoundBuffer@@V?$_Ptrit@PAUCSoundBuffer@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@2@0PAPAU3@@Z

// Address: 0x0016A5A0
// Status: matching
// Symbol: ?_Ucopy@?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@IAEPAPAUCSoundBuffer@@V?$_Ptrit@PAUCSoundBuffer@@HPBQAU1@ABQAU1@PAPAU1@AAPAU1@@2@0PAPAU3@@Z

// Address: 0x0016A5C0
// Status: matching
// The iterator is a local of each branch (one shared iterator swaps esi and edi).
// Slot 8: tells the manager (slot 0x2C) and releases a sound object, clearing its entry, or all
// of them for a null argument.
HRESULT __stdcall CSoundManager::RemoveSound(SoundObject * item) {
	HRESULT hr;
	if (this->directSound != NULL) {
		this->RemoveSoundFromGroups((IUnknown *)item);
		if (item != NULL) {
			SoundObjectVector::iterator it = this->sounds.begin();
			SoundObjectVector::iterator last = this->sounds.end();
			hr = DIERR_OBJECTNOTFOUND;
			for (; it != last; ++it) {
				if ((SoundObject *)*it == item) {
					if (*it != NULL) {
						((IUnknown *)*it)->Release();
						*it = NULL;
					}
					hr = S_OK;
					break;
				}
			}
		} else {
			SoundObjectVector::iterator it = this->sounds.begin();
			for (; it != this->sounds.end(); ++it) {
				if (*it != NULL) {
					((IUnknown *)*it)->Release();
					*it = NULL;
				}
			}
			this->sounds.clear();
			hr = S_OK;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016A680
// Status: matching
// Symbol: ?_Xlen@?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@IBEXXZ

// Address: 0x0016A700
// Status: matching
// Symbol: ?destroy@?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@std@@QAEXPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@2@@Z

// Address: 0x0016A730
// Status: matching
// Symbol: ?_Buy@?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@IAE_NI@Z

// Address: 0x0016A790
// Status: matching
// Symbol: ?_Insert_n@?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@IAEXV?$_Ptrit@PAUCSoundBuffer@@HPAPAU1@AAPAU1@PAPAU1@AAPAU1@@2@IABQAUCSoundBuffer@@@Z

// Address: 0x0016AA30
// Status: matching
// Symbol: ??0?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@QAE@ABV01@@Z

// Address: 0x0016AAD0
// Status: matching
// Symbol: ??4?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@QAEAAV01@ABV01@@Z

// Address: 0x0016AC10
// Status: matching
// Symbol: ?_Copy_opt@std@@YAPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@1@V?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@1@0PAV21@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016AC50
// Status: matching
// Symbol: ?_Destroy_range@std@@YAXPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@1@0AAV?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016AC90
// Status: matching
// Symbol: ?_Copy_backward_opt@std@@YA?AV?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@1@V21@00U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016ACD0
// Status: matching
// Symbol: ?resize@?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@QAEXIPAUCSoundBuffer@@@Z

// Address: 0x0016AD50
// Status: matching
// Symbol: ?fill@std@@YAXV?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@1@0ABV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@1@@Z

// Address: 0x0016AD80
// Status: matching
// Symbol: ?copy_backward@std@@YA?AV?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@1@V21@00@Z

// Address: 0x0016ADC0
// Status: matching
// Symbol: ?_Uninit_copy@std@@YAPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@1@V?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@1@0PAV21@AAV?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016AE50
// Status: matching
// Slot 6: enters a sound object at an index of the vector (grown as needed); fails if the place
// is taken, and keeps a reference.
HRESULT __stdcall CSoundManager::EnterSound(UINT index, IUnknown * sound) {
	if (this->directSound != NULL) {
		if (index >= this->sounds.size()) {
			UINT grow = index - this->sounds.size() + 1;
			this->sounds.resize(this->sounds.size() + grow, NULL);
		}
		if (this->sounds[index] != NULL) {
			return E_FAIL;
		}
		if (sound != NULL) {
			sound->AddRef();
		}
		this->sounds[index] = (CSoundBuffer *)sound;
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016AEF0
// Status: matching
// Symbol: ?push_back@?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@QAEXABQAUCSoundBuffer@@@Z

// Address: 0x0016AF60
// Status: matching
// Symbol: ?_Destroy@?$vector@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@V?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@2@@std@@IAEXPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@2@0@Z

// Address: 0x0016AF80
// Status: matching
// Symbol: ?_Uninit_fill_n@std@@YAXPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@1@IABV21@AAV?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016B010
// Status: matching
// Symbol: ?erase@?$vector@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@V?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@2@@std@@QAE?AV?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@2@V32@0@Z

// Address: 0x0016B060
// Status: matching
// Symbol: ?_Ucopy@?$vector@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@V?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@2@@std@@IAEPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@2@V?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@2@0PAV32@@Z

// Address: 0x0016B0D0
// Status: matching
// Symbol: ?_Ufill@?$vector@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@V?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@2@@std@@IAEPAV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@2@PAV32@IABV32@@Z

// Address: 0x0016B5C0
// Status: matching
// CSoundManager::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x0016B5E0
// Status: matching
// Symbol: ?resize@?$vector@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@V?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@2@@std@@QAEXIV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@2@@Z

// Address: 0x0016B6A0
// Status: matching
// Symbol: ?resize@?$vector@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@V?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@2@@std@@QAEXI@Z

// Address: 0x0016B6D0
// Status: matching
// Slot 10: enters a sound object into a group (the vector of groups grows as needed).
HRESULT __stdcall CSoundManager::AddSoundToGroup(UINT group, IUnknown * sound) {
	if (group >= this->groups.size()) {
		this->groups.resize(group + 1);
	}
	this->groups[group].push_back((CSoundBuffer * &)sound);
	return S_OK;
}

// Address: 0x0016B180
// Status: matching
// Releases every sound object, the IDirectSound and the object it was created from.
CSoundManager::~CSoundManager() {
	CSoundManager::RemoveSound(NULL);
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

// Address: 0x0016B240
// Status: matching
// Slot 11: takes a sound object out of its group (clearing the entry), or empties all groups
// for a null argument.
HRESULT __stdcall CSoundManager::RemoveSoundFromGroups(IUnknown * sound) {
	if (sound != NULL) {
		for (SoundGroupList::iterator group = this->groups.begin(); group != this->groups.end(); ++group) {
			for (SoundObjectVector::iterator it = group->begin(); it != group->end(); ++it) {
				if ((IUnknown *)*it == sound) {
					*it = NULL;
					return S_OK;
				}
			}
		}
	} else {
		this->groups.clear();
	}
	return S_OK;
}

// Address: 0x0016B2D0
// Status: matching
// Symbol: ?_Insert_n@?$vector@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@V?$allocator@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@@2@@std@@IAEXV?$_Ptrit@V?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@HPAV12@AAV12@PAV12@AAV12@@2@IABV?$vector@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@2@@Z

