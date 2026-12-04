/* JSRF Decompilation: MUSASHI/StreamSoundControl.cpp
MUSASHI, object from 0x001710E0: the second part of the stream sound object CStreamSound (vtable
0x001E3C08), with its constructor, destructor and scalar deleting destructor; see
CStreamSound.hpp. The object in front ends with the three functions that waited for the vector
of blocks (CStreamSound.cpp).
*/

#include "fold_StreamSoundControl.h"
#include "CStreamSound.hpp"

// Address: 0x001710E0
// Status: matching
// Quality: stand-in (the stream requests are DWORD arrays filled by word index where their struct belongs, and the sizes are the numbers 0x48, 0x4C and 0x354)
// The two stores that open the apply path go result first, then the flags of the kept copy; the I3DL2 entries 7 and 8: with either of the
// mask bits 0x180 the original copies only entry 7 (a defect of the original: entry 8 is copied
// only when 0x100 is set alone), unlike entries 5 and 6. The rolloff and doppler calls
// (wrappers of CSoundBuffer.hpp) pass their float through the result's stack slot, as the
// original does. One result variable with a single return gives the original pushes (ebx, esi
// after the first test, edi after the second), the 3D calls go through the SDK's inline
// wrappers (CSoundBuffer.hpp), the mix bin pairs are copied as DSMIXBINVOLUMEPAIR structs and
// the two-DWORD effect parameters with memcpy (a DWORD * view keeps the DirectSound load late).
// Slot 7: the counterpart of CSoundBuffer's slot 7 (0x0016D300) for the stream object. With the
// sign bit of the flags the request is only kept (a copy at +0x30, without the sign bit);
// otherwise every part the flags select is applied: volume (0x00170890), frequency
// (0x001708F0), the 0x4C byte 3D block of the buffer (+0x14; kept at +0x78), the step of the
// volume fades (+0x110), the positions (the stream gets them through its slot 10, in bytes;
// milliseconds are converted by the average byte rate of the format unless flag 0x2000000), the
// I3DL2 source entries (+0xC4; entries of the listener, mask bit 0x40000000, are ignored) and
// the effect block (mix bins, the effect data in DirectSound, LFO, envelope and filter). The
// result is the one of the last call made.
HRESULT __stdcall CStreamSound::SetParameters(const SoundParameters * params) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if (params != NULL && params->size == 0x48) {
			if ((params->flags & 0x80000000) != 0) {
				this->pendingParams = *params;
				this->pendingParams.flags &= 0x7FFFFFFF;
				hr = S_OK;
			} else {
			hr = S_OK;
			this->pendingParams.flags = 0;
			if ((params->flags & 1) != 0) {
				hr = E_NOTIMPL;
			}
			if ((params->flags & 2) != 0) {
				hr = this->SetVolumeFraction(params->volume);
			}
			if ((params->flags & 4) != 0) {
				hr = this->SetFrequency(params->frequency);
			}
			DWORD flags = params->flags;
			if ((flags & 0x7F8) != 0 && this->buffer3D != NULL) {
				Buffer3DBlock * block = (Buffer3DBlock *)params->block3D;
				const Buffer3DBlockF * fblock = (const Buffer3DBlockF *)block;
				if ((flags & 0x7F8) == 0x7F8) {
					this->block3D = *block;
					hr = this->buffer3D->SetAllParameters((LPCDS3DBUFFER)block, 1);
				} else if (block == NULL || block->size != 0x4C) {
					hr = E_INVALIDARG;
				} else {
					if ((flags & 8) != 0) {
						this->block3D.position = block->position;
						hr = SetBufferPosition(this->buffer3D, fblock->position.x, fblock->position.y, fblock->position.z, 1);
					}
					if ((params->flags & 0x10) != 0) {
						this->block3D.velocity = block->velocity;
						hr = SetBufferVelocity(this->buffer3D, fblock->velocity.x, fblock->velocity.y, fblock->velocity.z, 1);
					}
					if ((params->flags & 0x20) != 0) {
						this->block3D.insideConeAngle = block->insideConeAngle;
						this->block3D.outsideConeAngle = block->outsideConeAngle;
						hr = SetBufferConeAngles(this->buffer3D, block->insideConeAngle, block->outsideConeAngle, 1);
					}
					if ((params->flags & 0x40) != 0) {
						this->block3D.coneOrientation = block->coneOrientation;
						hr = SetBufferConeOrientation(this->buffer3D, fblock->coneOrientation.x, fblock->coneOrientation.y, fblock->coneOrientation.z, 1);
					}
					if ((params->flags & 0x80) != 0) {
						this->block3D.coneOutsideVolume = block->coneOutsideVolume;
						hr = this->buffer3D->SetConeOutsideVolume(block->coneOutsideVolume, 1);
					}
					if ((params->flags & 0x100) != 0) {
						this->block3D.minDistance = block->minDistance;
						hr = SetBufferMinDistance(this->buffer3D, fblock->minDistance, 1);
					}
					if ((params->flags & 0x200) != 0) {
						this->block3D.maxDistance = block->maxDistance;
						hr = SetBufferMaxDistance(this->buffer3D, fblock->maxDistance, 1);
					}
					if ((params->flags & 0x400) != 0) {
						this->block3D.mode = block->mode;
						hr = this->buffer3D->SetMode(block->mode, 1);
					}
					if ((params->flags & 0x40) != 0) {
						this->block3D.distanceFactor = block->distanceFactor;
						hr = SetBufferDistanceFactor(this->buffer3D, fblock->distanceFactor, 1);
					}
					if ((params->flags & 0x80) != 0) {
						this->block3D.rolloffFactor = block->rolloffFactor;
						hr = SetBufferRolloffFactor(this->buffer3D, fblock->rolloffFactor, 1);
					}
					if ((params->flags & 0x100) != 0) {
						this->block3D.dopplerFactor = block->dopplerFactor;
						hr = SetBufferDopplerFactor(this->buffer3D, fblock->dopplerFactor, 1);
					}
				}
			}
			if ((params->flags & 0x1000) != 0) {
				this->fadeStep = params->fadeStep;
			}
			if ((params->flags & 0x2000) != 0) {
				DWORD request[12];
				memset(request, 0, sizeof(request));
				request[4] = params->loopCount;
				request[0] = 0x30;
				request[1] = 4;
				hr = this->stream->vtbl->SetParams(this->stream, request);
			}
			if ((params->flags & 0x4000) != 0) {
				DWORD request[12];
				memset(request, 0, sizeof(request));
				request[0] = 0x30;
				request[1] = 8;
				if ((params->flags & 0x2000000) != 0) {
					request[5] = params->loopStart;
				} else {
					request[5] = this->format->nAvgBytesPerSec * params->loopStart / 1000;
				}
				hr = this->stream->vtbl->SetParams(this->stream, request);
			}
			if ((params->flags & 0x8000) != 0) {
				DWORD request[12];
				memset(request, 0, sizeof(request));
				request[0] = 0x30;
				request[1] = 0x10;
				if ((params->flags & 0x2000000) != 0) {
					request[6] = params->loopEnd;
				} else {
					request[6] = this->format->nAvgBytesPerSec * params->loopEnd / 1000;
				}
				hr = this->stream->vtbl->SetParams(this->stream, request);
			}
			if ((params->flags & 0x10000) != 0 && params->blockKind == 3 && params->blockMask != 0 && params->block != NULL && (this->bufferDesc.dwFlags & 0x10) != 0) {
				this->pendingParams.blockMask |= params->blockMask;
				DWORD mask = params->blockMask;
				if ((mask & 0x40000000) == 0) {
					DWORD * src = params->block;
					if ((mask & 0x1FF) == 0x1FF) {
						memcpy(this->i3dl2Source, src, sizeof(this->i3dl2Source));
					} else {
						if ((mask & 1) != 0) {
							this->i3dl2Source[0] = src[0];
						}
						if ((params->blockMask & 2) != 0) {
							this->i3dl2Source[1] = src[1];
						}
						if ((params->blockMask & 4) != 0) {
							this->i3dl2Source[2] = src[2];
						}
						if ((params->blockMask & 8) != 0) {
							this->i3dl2Source[3] = src[3];
						}
						if ((params->blockMask & 0x10) != 0) {
							this->i3dl2Source[4] = src[4];
						}
						mask = params->blockMask;
						if ((mask & 0x60) != 0) {
							this->i3dl2Source[5] = src[5];
							this->i3dl2Source[6] = src[6];
						} else if ((mask & 0x20) != 0) {
							this->i3dl2Source[5] = src[5];
						} else if ((mask & 0x40) != 0) {
							this->i3dl2Source[6] = src[6];
						}
						mask = params->blockMask;
						if ((mask & 0x180) != 0) {
							this->i3dl2Source[7] = src[7]; // the original copies only entry 7 here (entry 8 is lost)
						} else if ((mask & 0x80) != 0) {
							this->i3dl2Source[7] = src[7];
						} else if ((mask & 0x100) != 0) {
							this->i3dl2Source[8] = src[8];
						}
					}
					this->directSoundBuffer->SetI3DL2Source((LPCDSI3DL2BUFFER)this->i3dl2Source, 1);
				}
			}
			if ((params->flags & 0x20000) != 0) {
				const EffectBlock * effects = params->effects;
				if (effects != NULL && effects->size == 0x354) {
					if (this->directSoundBuffer != NULL && effects->mixBinCount != 0) {
						DSMIXBINS * bins = &this->mixBins;
						bins->dwMixBinCount = effects->mixBinCount;
						for (UINT n = 0; n < effects->mixBinCount; n++) {
							((DSMIXBINVOLUMEPAIR *)this->mixBins.lpMixBinVolumePairs)[n] = ((DSMIXBINVOLUMEPAIR *)effects->mixBinVolumes)[n];
						}
						this->directSoundBuffer->SetMixBins(bins);
					}
					if ((effects->flags & 1) != 0) {
						memcpy(this->effect1Params, effects->effectParams1_MAYBE, sizeof(this->effect1Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x20, this->effect1Params, 8, 0);
					}
					if ((effects->flags & 2) != 0) {
						memcpy(this->effect2Params, effects->effectParams2_MAYBE, sizeof(this->effect2Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x28, this->effect2Params, 8, 0);
					}
					if ((effects->flags & 4) != 0) {
						memcpy(this->effect4Params, effects->effectParams4_MAYBE, sizeof(this->effect4Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x1C, this->effect4Params, 0x2C, 0);
					}
					if ((effects->flags & 8) != 0) {
						this->effect8Value = effects->effectParams8_MAYBE;
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x1C, &this->effect8Value, 4, 0);
					}
					if ((effects->flags & 0x10) != 0) {
						this->effect10Value = effects->effectParams10_MAYBE;
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x24, &this->effect10Value, 4, 0);
					}
					if ((effects->flags & 0x20) != 0) {
						memcpy(this->effect20Params, effects->effectParams20_MAYBE, sizeof(this->effect20Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x20, this->effect20Params, 8, 0);
					}
					if ((effects->flags & 0x40) != 0) {
						memcpy(this->effect40Params, effects->effectParams40_MAYBE, sizeof(this->effect40Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x28, this->effect40Params, 8, 0);
					}
					if ((effects->flags & 0x80) != 0) {
						memcpy(this->effect80Params, effects->effectParams80_MAYBE, sizeof(this->effect80Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x48, this->effect80Params, 0x78, 0);
					}
					if ((effects->flags & 0x100) != 0) {
						memcpy(this->effect100Params, effects->effectParams100_MAYBE, sizeof(this->effect100Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0xA8, this->effect100Params, 0x178, 0);
					}
					if ((effects->flags & 0x200) != 0) {
						this->effect200Vec = effects->effectVector_MAYBE;
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x1C, &this->effect200Vec, 0xC, 0);
					}
					if ((effects->flags & 0x400) != 0) {
						memcpy(this->effect400Params, effects->effectParams400_MAYBE, sizeof(this->effect400Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x1C, this->effect400Params, 0x14, 0);
					}
					if ((effects->flags & 0x800) != 0) {
						memcpy(this->effect800Params, effects->effectParams800_MAYBE, sizeof(this->effect800Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x24, this->effect800Params, 0x14, 0);
					}
					if ((effects->flags & 0x1000) != 0) {
						memcpy(this->effect1000Params, effects->effectParams1000_MAYBE, sizeof(this->effect1000Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x30, this->effect1000Params, 0x34, 0);
					}
					if ((effects->flags & 0x2000) != 0) {
						memcpy(this->effect2000Params, effects->effectParams2000_MAYBE, sizeof(this->effect2000Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x38, this->effect2000Params, 0x24, 0);
					}
					if ((effects->flags & 0x4000) != 0) {
						memcpy(this->effect4000Params, effects->effectParams4000_MAYBE, sizeof(this->effect4000Params));
						IDirectSound_SetEffectData(this->directSound, effects->effectIndex, 0x1C, this->effect4000Params, 0x18, 0);
					}
					if ((effects->flags & 0x8000) != 0) {
						memcpy(this->lfo, effects->lfoDesc, sizeof(this->lfo));
						this->directSoundBuffer->SetLFO((LPCDSLFODESC)this->lfo);
					}
					if ((effects->flags & 0x10000) != 0) {
						memcpy(this->envelope, effects->envelopeDesc, sizeof(this->envelope));
						this->directSoundBuffer->SetEG((LPCDSENVELOPEDESC)this->envelope);
					}
					if ((effects->flags & 0x20000) != 0) {
						memcpy(this->filter, effects->filterDesc, sizeof(this->filter));
						this->directSoundBuffer->SetFilter((LPCDSFILTERDESC)this->filter);
					}
				}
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

// Address: 0x00171A20
// Status: matching
// One result variable with a single return (the early E_FAIL return
// shrink-wraps the pushes, the original saves all four registers first); the region is written
// through this->regions[index] (a region pointer local orders the stores differently); the
// flags of the read are set before the size stores (their order follows the declaration).
// Fills the region of the given index (the buffer is made of two): locks it, reads the stream
// into it and keeps the stream position range it covers.
HRESULT __stdcall CStreamSound::FillRegion(DWORD index) {
	HRESULT hr;
	if ((this->state & 4) != 0) {
		hr = E_FAIL;
	} else {
		unsigned __int64 position;
		hr = this->stream->vtbl->GetPosition(this->stream, &position);
		if (hr >= 0) {
			DWORD offset = this->regionSize * index;
			this->region = index;
			this->regions[index].start = position;
			this->regions[index].end = position + this->regionSize;
			this->regions[index].filled = 0;
			this->regions[index].stream = this->stream;
			hr = this->directSoundBuffer->Lock(offset, this->regionSize, (void * *)&this->lockedData, &this->lockedSize, NULL, NULL, 0);
			if (hr >= 0) {
				DWORD flags = 0x22;
				DWORD locked = this->lockedSize;
				this->bytesToRead = locked;
				this->bytesRead = 0;
				if ((this->state & 0x10) != 0) {
					flags = 2;
				}
				hr = this->stream->vtbl->Read(this->stream, (void *)this->lockedData, locked, &this->bytesRead, flags);
				this->state |= 4;
				if (hr >= 0) {
					this->FinishRegion();
				}
			}
		}
	}
	return hr;
}

// Address: 0x00171B50
// Status: matching
// Quality: stand-in (two stream slots are typed wrong in the vtable and cast to other function types at the call)
// Slot 8: the update of the object, run on every tick. It first brings the regions up to date
// (0x0016FD10), then, while the buffer plays: steps the volume level (+0x104) by +0x110 per call
// towards a fade (+0xFC flag 1 and +0x100 flag 0x10 fade out and then stop or pause; +0xF8 flag
// 4 fades in again once the region the cursor is in belongs to the current stream), asks the
// stream whether it ended (slot 16 of its vtable; 0 means it goes on), refills the regions (0x00170A50), starts the
// buffer when the state asks for it and, when the cursor passed into the other region, fills the
// region it left (0x00171A20) or applies the pending stop.
HRESULT __stdcall CStreamSound::Update() {
	HRESULT hr = this->ApplyPendingSettings();
	if (hr >= 0 && this->directSoundBuffer != NULL && this->state != 0) {
		DWORD status;
		DWORD cursor;
		this->directSoundBuffer->GetStatus(&status);
		this->directSoundBuffer->GetCurrentPosition(&cursor, NULL);
		if ((status & 1) != 0) {
			DWORD fade = this->stopFlags;
			if ((fade & 1) != 0) {
				int level = this->fadeLevel - this->fadeStep;
				if (level > 0) {
					this->fadeLevel = level;
					this->SetVolumeFraction(level);
				} else {
					this->StopPlayback(fade & ~1);
				}
			} else {
				fade = this->queueFlags;
				if ((fade & 0x10) != 0) {
					int level = this->fadeLevel - this->fadeStep;
					if (level > 0) {
						this->fadeLevel = level;
						this->SetVolumeFraction(level);
					} else {
						this->GoToNextEntry(fade & ~0x10);
						this->startFlags |= 4;
					}
				} else if ((this->startFlags & 4) != 0) {
					if (this->regions[(cursor / this->regionSize) & 1].stream == this->stream) {
						if (this->fadeLevel + this->fadeStep >= 10000) {
							this->fadeLevel = 10000;
							this->startFlags &= ~4;
						} else {
							this->fadeLevel += this->fadeStep;
						}
						this->SetVolumeFraction(this->fadeLevel);
					}
				}
			}
		}
		hr = ((StreamPoll)this->stream->vtbl->Finish)(this->stream);
		if (hr == 0) {
			hr = this->FinishRegion();
			if (hr >= 0) {
				if ((this->state & 0x40) != 0) {
					this->state &= ~0x40;
				}
				if ((this->state & 0x20) != 0) {
					this->state &= ~0x20;
					this->StopPlayback(0);
				} else if ((this->state & 1) != 0 && (this->state & 4) == 0 && (status & 1) == 0) {
					hr = this->directSoundBuffer->Play(0, 0, 1);
					if (hr >= 0) {
						hr = this->FillRegion(((cursor / this->regionSize) - 1) & 1);
					}
				}
			} else {
				this->state |= 0x40;
			}
		}
		if (this->inner != NULL) {
			this->inner->CheckPoints();
		}
		if (hr >= 0 && (this->state & 4) == 0 && (status & 1) != 0) {
			DWORD now = cursor / this->regionSize;
			DWORD wait;
			if (this->lastCursor / this->regionSize != now) {
				wait = 0;
			} else {
				wait = 0x102;
			}
			this->lastCursor = cursor;
			if (wait == 0 && (this->state & 1) != 0) {
				if ((this->state & 0x10) != 0) {
					this->StopPlayback(wait);
				} else {
					DWORD flags;
					((StreamGetFlags)this->stream->vtbl->GetStatus)(this->stream, &flags);
					if ((flags & 1) != 0) {
						this->state |= 0x10;
					}
					this->regions[cursor / this->regionSize].filled = 0;
					hr = this->FillRegion(((cursor / this->regionSize) - 1) & 1);
				}
			}
		}
	}
	return hr;
}

// Address: 0x00171E00
// Status: matching
// Slot 10: starts the object. Flag 0x20 is replaced by the flags of the description, flag 4
// applies the parameters, 1 starts the playback (slot 12), 0x42 marks it as looping.
HRESULT __stdcall CStreamSound::Start(DWORD flags) {
	if (this->directSoundBuffer != NULL) {
		if ((this->state & 1) != 0 && (this->state & 0x20) == 0) {
			return S_OK;
		}
		if ((flags & 0x20) != 0) {
			flags = (this->description.defaultStartFlags | flags) & ~0x20;
		}
		this->lastTickCount = GetTickCount();
		this->StopPlayback(0);
		if ((flags & 4) != 0) {
			this->startFlags |= 4;
			this->ReadVolumeFraction(&this->fadeLevel);
		}
		if ((flags & 0x42) != 0) {
			this->state |= 3;
		} else {
			this->state = (this->state & ~2) | 1;
		}
		if ((flags & 1) != 0) {
			this->SetPlayPosition(0, 0);
		}
		memset(this->regions, 0, sizeof(this->regions));
		this->FillRegion(0);
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00171EC0
// Status: matching
// Slot 23: goes to the next entry of the list (the cursor; -1 for the first block with no
// entry) and makes the stream of its block the current one; entries with flag 0x40 are
// remembered as the point the cursor goes back to when the entry has the sign bit set. Past the
// end the object is stopped (slot 11). With flag 0x10 and a looping object the parameters are
// applied instead (the flags are kept at +0x100).
HRESULT __stdcall CStreamSound::GoToNextEntry(DWORD flags) {
	if (this->directSoundBuffer != NULL) {
		if ((flags & 0x100) != 0) {
			this->cursor = -1;
		}
		if ((flags & 0x80000020) != 0) {
			this->queueFlags = flags;
			return S_OK;
		}
		QueueEntry first = { 0, 0 };
		int remembered = -1;
		QueueEntry * entry;
		HRESULT hr;
		if (this->cursor == -1) {
			entry = &first;
		} else {
			entry = NULL;
			int index = 0;
			for (QueueList::iterator it = this->entries.begin(); it != this->entries.end(); ++it, index++) {
				if ((it->flags & 0x40) != 0) {
					remembered = index;
				}
				if (index == this->cursor) {
					entry = &*it;
					break;
				}
			}
			if (entry == NULL) {
				if ((this->state & 4) != 0) {
					return 1;
				}
				hr = this->StopPlayback(0);
				this->queueFlags = 0;
				return hr;
			}
		}
		if ((this->state & 1) == 0 || (flags & 0x10) == 0) {
			this->queueFlags = 0;
			SoundBlock * block = &this->blocks[entry->index];
			this->stream->vtbl->GetFormat(this->stream, NULL, &flags, NULL);
			this->stream->vtbl->Seek(this->stream, flags, 0);
			if (this->stream != NULL) {
				this->stream->vtbl->Release(this->stream);
				this->stream = NULL;
			}
			this->stream = block->stream;
			this->stream->vtbl->AddRef(this->stream);
			hr = S_OK;
		} else {
			this->queueFlags = flags;
			hr = this->ReadVolumeFraction(&this->fadeLevel);
		}
		if ((entry->flags & 0x80) != 0) {
			this->cursor = remembered;
		} else {
			this->cursor++;
		}
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00172070
// Status: matching
// Slot 15: stops the object and puts the settings back (the volume range -10000 to -2000, the
// frequency 1000), releasing the streams of the blocks and emptying the list.
HRESULT __stdcall CStreamSound::Reset() {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		this->FinishRegion();
		if (this->directSoundBuffer != NULL) {
			IDirectSoundBuffer_Stop(this->directSoundBuffer);
		}
		if (this->stream != NULL) {
			this->stream->vtbl->Release(this->stream);
			this->stream = NULL;
		}
		if (this->inner != NULL) {
			this->inner->Release();
			this->inner = NULL;
		}
		if (this->directSoundBuffer != NULL) {
			IDirectSoundBuffer_Release(this->directSoundBuffer);
			this->directSoundBuffer = NULL;
		}
		if (this->buffer3D != NULL) {
			IDirectSoundBuffer_Release(this->buffer3D);
			this->buffer3D = NULL;
		}
		memset(&this->bufferDesc, 0, sizeof(this->bufferDesc));
		memset(&this->pendingParams, 0, sizeof(this->pendingParams));
		this->startFlags = 0;
		this->stopFlags = 0;
		this->queueFlags = 0;
		this->playStart_MAYBE = 0;
		this->playEnd_MAYBE = 0;
		this->regionSize = 0;
		this->lockedData = 0;
		this->lockedSize = 0;
		this->lockedOffset_MAYBE = 0;
		this->fadeLevel = 0;
		this->minVolume = -2000;
		this->maxVolume = 0;
		this->fadeStep = 1000;
		this->fadeTarget_MAYBE = 0;
		this->lastCursor = 0;
		this->lastRegion_MAYBE = 0;
		for (SoundBlockVector::iterator block = this->blocks.begin(); block != this->blocks.end(); ++block) {
			if (block->stream != NULL) {
				block->stream->vtbl->Release(block->stream);
				block->stream = NULL;
			}
		}
		this->entries.clear();
		this->cursor = 0;
		hr = S_OK;
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x001721D0
// Status: matching
// The vector of blocks is emptied through its inline _Tidy (written out, its three stores are
// scheduled after the load of the owner).
CStreamSound::~CStreamSound() {
	this->Reset();
	if (this->directSound != NULL) {
		IDirectSound_Release(this->directSound);
		this->directSound = NULL;
	}
	this->blocks.clear();
	if (this->owner != NULL) {
		this->owner->Release();
		this->owner = NULL;
	}
	_InterlockedDecrement(&g_libraryObjectCount);
}

// Address: 0x001722D0
// Status: matching
// CStreamSound::`scalar_deleting_destructor', generated with the destructor.

// Address: 0x001722F0
// Status: matching
// Quality: stand-in (floats are written as their bits and the effect block is cleared with the number 0x354 where sizeof belongs)
// First difference: the unwind funclet of the list member (the inlined erase, see the header
// comment of the file).
CStreamSound::CStreamSound(IUnknown * owner)
 : owner(owner), refCnt(1), directSound(NULL), directSoundBuffer(NULL), buffer3D(NULL),
   volume(-10000), frequency(0), pausedState(0), format(NULL), startFlags(0), stopFlags(0),
   queueFlags(0), fadeLevel(0), minVolume(-10000), maxVolume(0), fadeStep(0x53),
   fadeTarget_MAYBE(0), playStart_MAYBE(0), playEnd_MAYBE(0), regionSize(0), lockedData(0), lockedSize(0),
   stream(NULL), lockedOffset_MAYBE(0), lastCursor(0), lastRegion_MAYBE(0), stopTick_MAYBE(0), state(0),
   cursor(0), bytesToRead(0), bytesRead(0), inner(NULL), mixBinFlags_MAYBE(0) {
	if (this->owner != NULL) {
		this->owner->AddRef();
	}
	memset(&this->pendingParams, 0, sizeof(this->pendingParams));
	memset(&this->bufferDesc, 0, sizeof(this->bufferDesc));
	memset(&this->block3D, 0, sizeof(this->block3D));
	// The 3D block starts as the defaults (1.0f, 360 degrees, 1.0e9f), every field set again.
	this->block3D.size = 0x4C;
	this->block3D.position.x = 0;
	this->block3D.position.y = 0;
	this->block3D.position.z = 0;
	this->block3D.velocity.x = 0;
	this->block3D.velocity.y = 0;
	this->block3D.velocity.z = 0;
	this->block3D.insideConeAngle = 0x168;
	this->block3D.outsideConeAngle = 0x168;
	this->block3D.coneOrientation.x = 0;
	this->block3D.coneOrientation.y = 0;
	this->block3D.coneOrientation.z = 0x3F800000;
	this->block3D.maxDistance = 0x4E6E6B28;
	this->block3D.coneOutsideVolume = 0;
	this->block3D.minDistance = 0x3F800000;
	this->block3D.mode = 0;
	memset(this->i3dl2Source, 0, sizeof(this->i3dl2Source));
	this->i3dl2Source[0] = 0;
	this->i3dl2Source[1] = 0;
	this->i3dl2Source[2] = 0;
	this->i3dl2Source[3] = 0;
	this->i3dl2Source[4] = 0;
	this->i3dl2Source[5] = 0;
	this->i3dl2Source[6] = 0;
	this->i3dl2Source[7] = 0;
	this->i3dl2Source[8] = 0x3E800000;
	memset(this->effectHeader, 0, 0x354);
	this->mixBins.dwMixBinCount = 0;
	this->mixBins.lpMixBinVolumePairs = this->mixBinPairs;
	memset(this->regions, 0, sizeof(this->regions));
	_InterlockedIncrement(&g_libraryObjectCount);
}

// Address: 0x00172540
// Status: matching
// Slot 22: puts an entry (the block at the given position and the flags) at the end of the
// list. The position is absolute, relative to the cursor (1) or to the end (other); flag 0x200
// empties the list first.
HRESULT __stdcall CStreamSound::AddEntry(int offset, DWORD flags) {
	DWORD origin = flags & 0xF;
	if ((flags & 0x200) != 0) {
		this->entries.clear();
		this->cursor = 0;
	}
	int position;
	if (origin == 0) {
		position = offset;
	} else if (origin == 1) {
		position = this->cursor + offset;
	} else {
		position = this->blocks.size() + offset;
	}
	if (position >= 0 && position < (int)this->blocks.size()) {
		QueueEntry entry;
		entry.index = position;
		entry.flags = flags;
		this->entries.push_back(entry);
	}
	return S_OK;
}
