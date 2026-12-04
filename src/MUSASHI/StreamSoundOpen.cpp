/* JSRF Decompilation: MUSASHI/StreamSoundOpen.cpp
The object after CStreamSound: the order the compiler emits CStreamSound in ends there.
*/

#include "fold_StreamSoundOpen.h"
#include "CStreamSound.hpp"

// Address: 0x00172640
// Status: matching
// Quality: stand-in (the description is copied over the head of the block with memcpy where a member belongs)
// Slot 3: takes the description (0x23C bytes) as the first block, keeps it, and makes the
// buffer (slot 14) unless the flags have the sign bit; the DirectSound object of the
// description becomes the one of the object.
HRESULT __stdcall CStreamSound::Open(const SoundDesc * description) {
	if (description != NULL && description->size == sizeof(SoundDesc)) {
		SoundBlock block;
		memset(&block, 0, sizeof(block));
		memcpy(&block, description, sizeof(SoundDesc));
		this->blocks.push_back(block);
		this->description = *description;
		HRESULT hr;
		if ((this->description.flags & 0x80000000) != 0) {
			hr = S_OK;
		} else {
			hr = this->CreateNotifiedBuffer();
		}
		if (hr >= 0) {
			IDirectSound_AddRef(this->description.directSound);
			this->directSound = this->description.directSound;
		}
		return hr;
	}
	return E_INVALIDARG;
}

// Address: 0x001726F0
// Status: matching
// Quality: stand-in (the description is copied over the head of the block with memcpy and read back through a cast where a member belongs)
// Slot 21: appends a block made from the description, with an entry for it in the list when
// the description has a repeat value (+0x234); NULL cuts the blocks back to the first one,
// releasing their streams. The block copied in that case is the uninitialized local (an
// original defect).
HRESULT __stdcall CStreamSound::AppendBlock(const SoundDesc * description) {
	SoundBlock block;
	if (description != NULL) {
		memset(&block, 0, sizeof(block));
		memcpy(&block, description, sizeof(SoundDesc));
		this->blocks.push_back(block);
		DWORD flags = ((SoundDesc *)&block)->defaultStartFlags;
		if (flags != 0) {
			int index = this->blocks.size() - 1;
			QueueEntry entry = { index, flags };
			this->entries.push_back(entry);
		}
	} else {
		for (SoundBlockVector::iterator p = this->blocks.begin() + 1; p != this->blocks.end(); ++p) {
			if (p->stream != NULL) {
				p->stream->vtbl->Release(p->stream);
				p->stream = NULL;
			}
		}
		this->blocks.resize(1, block);
	}
	return S_OK;
}

// ---- the position notifier CPositionNotifier ----
