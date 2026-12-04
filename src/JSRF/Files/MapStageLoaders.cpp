/* JSRF Decompilation: JSRF/Files/MapStageLoaders.cpp
Object begins at 0x352D0 (a fresh EH block, after the SprNorm reader), and
continues through the stage and effect-reader setup at 0x3687F. The next EH
block starts at 0x36880.
*/
#include <string.h>
#include "MapStageLoaders.hpp"
#include "../Effect/EffectView.hpp"
#include "../Core/CTextureSlots.hpp"

// Address: 0x000352D0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Frees both the partly loaded and the resident SprNorm resources.
void FileManager::freeSprNorm(UINT id) {
	SprNormView * self = (SprNormView *)this;
	if (self->pending != NULL) {
		if (self->pending->sprites != NULL) { operator delete(self->pending->sprites); self->pending->sprites = NULL; }
		if (self->pending->models != NULL) {
			for (UINT i = 0; i < self->pending->modelCount; i++) delete self->pending->models[i];
			operator delete(self->pending->models); self->pending->models = NULL;
		}
		if (self->pending->data != NULL) { operator delete(self->pending->data); self->pending->data = NULL; }
		if (self->pending->textures != NULL) {
			for (UINT i = 0; i < self->pending->textureCount; i++) g_textureSlots.ReleaseTexture(self->pending->textures[i]);
			operator delete(self->pending->textures); self->pending->textures = NULL;
		}
		if (self->pending->common != NULL) VirtualFree(self->pending->common, 0, 0x8000);
		if (self->pending->device != 0) ((CBufferEntryList *)self->pending->device)->Release();
		operator delete(self->pending); self->pending = NULL;
		if (self->fileBuf != NULL) { VirtualFree(self->fileBuf, 0, 0x8000); self->fileBuf = NULL; }
	}
	if (self->loaded != NULL) {
		if (self->loaded->sprites != NULL) { operator delete(self->loaded->sprites); self->loaded->sprites = NULL; }
		if (self->loaded->models != NULL) {
			for (UINT i = 0; i < self->loaded->modelCount; i++) delete self->loaded->models[i];
			operator delete(self->loaded->models); self->loaded->models = NULL;
		}
		if (self->loaded->data != NULL) { operator delete(self->loaded->data); self->loaded->data = NULL; }
		if (self->loaded->textures != NULL) {
			for (UINT i = 0; i < self->loaded->textureCount; i++) g_textureSlots.ReleaseTexture(self->loaded->textures[i]);
			operator delete(self->loaded->textures); self->loaded->textures = NULL;
		}
		if (self->loaded->common != NULL) VirtualFree(self->loaded->common, 0, 0x8000);
		if (self->loaded->device != 0) ((CBufferEntryList *)self->loaded->device)->Release();
		operator delete(self->loaded); self->loaded = NULL;
	}
}

// Address: 0x00035560
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Queues the map for an id.
BOOL FileManager::initMap(UINT id) {
	MapView * self = (MapView *)this;
	self->state = 0; self->readPending = TRUE; self->id = id;
	return TRUE;
}

// Address: 0x00035590
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
BOOL FileManager::checkMap(UINT id) {
	MapView * self = (MapView *)this;
	for (MapRecord * p = self->list; p != NULL; p = p->next) if (p->id == id) return TRUE;
	return FALSE;
}

// Address: 0x000355C0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
void * FileManager::getMap(UINT id, UINT y, UINT z) {
	MapView * self = (MapView *)this;
	for (MapRecord * p = self->list; p != NULL; p = p->next) {
		if (p->id == id) switch (y) {
		case 0: return (void *)p->textures[z];
		case 1: return p->models[z];
		case 2: return p->sprites[z];
		case 3: return p->binTable[z];
		}
	}
	return NULL;
}

// Address: 0x00035640
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this, and the record allocated by a number that is its sizeof)
// Reader of one map (D:\Media\Disp\map\stageNN.bin and .dat), in steps like the SprNorm
// reader: the .bin supplies three tables (data, sprites, binTable), the .dat the textures
// and the Progress models built over the data. The states 4 and 5, 7 and 8, 0xA and 0xB,
// 3 and 0xD, 0x10 and 0x11, 0x13 and 0x14 fall through; section and entry are set in the
// first state of a pair and are uninitialized when a continuation state is entered
// directly, as in the original.
// The order of the section, entry and currentSection assignments in each state decides
// which local gets which register: entry first in the four table states, currentSection
// first in the model state 0x14 (that gives the original's `mov ebx, eax; mov [..], eax`).
// The model loop switches on i - 1 (the original keeps i - 1 in a stack slot starting at
// -1 next to a byte offset for the arrays): for stage 0 every model except those listed
// (1 to 7, 0xE, 0xF, 0x12, 0x13, 0x16) gets the flag 0x40. The call that builds the model
// is written in both branches of the stage test, as the original has two copies.
BOOL FileManager::readMap() {
	MapView * self = (MapView *)this;
	char binPath[256];
	char datPath[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (self->state) {
	case 0:
		for (MapRecord * p = self->list; p != NULL; p = p->next) {
			if (p->id == self->id) {
				self->state = 0x17;
				return FALSE;
			}
		}
		self->pending = (MapRecord *)operator new(0x38);
		memset(self->pending, 0, 0x38);
		self->pending->id = self->id;
		self->state = 1;
		break;
	case 1:
		wsprintf(binPath, "D:\\Media\\Disp\\map\\stage%02d.bin", self->pending->id);
		if (BeginReadFromPath(binPath, &self->file)) {
			self->state = 2;
		}
		break;
	case 2:
		if (CacheHeldFile()) {
			RelocateSection((FileSection *)self->file);
			self->nextSection = &((FileSection *)self->file)->first;
			self->state = 4;
		}
		break;
	case 4:
		self->groupStep_MAYBE = 0;
		self->state = 5;
	case 5:
		self->section = (FileSection *)self->nextSection->offset;
		self->nextSection = (FileSectionEntry *)self->nextSection->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->data = (void **)operator new(section->count * 4);
		self->state = 6;
	case 6:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				self->pending->data[i] = (void *)entry->offset;
			} else {
				self->pending->data[i] = NULL;
			}
			self->pending->dataCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		self->state = 7;
		break;
	case 7:
		self->state = 8;
	case 8:
		self->section = (FileSection *)self->nextSection->offset;
		self->nextSection = (FileSectionEntry *)self->nextSection->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->sprites = (void **)operator new(section->count * 4);
		self->state = 9;
	case 9:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				self->pending->sprites[i] = (void *)entry->offset;
				RelocateEntries(self->pending->sprites[i]);
			} else {
				self->pending->sprites[i] = NULL;
			}
			self->pending->spriteCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		self->state = 0xA;
		break;
	case 0xA:
		self->state = 0xB;
	case 0xB:
		self->section = (FileSection *)self->nextSection->offset;
		self->nextSection = (FileSectionEntry *)self->nextSection->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->binTable = (void **)operator new(section->count * 4);
		self->state = 0xC;
	case 0xC:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				self->pending->binTable[i] = (void *)entry->offset;
			} else {
				self->pending->binTable[i] = NULL;
			}
			self->pending->binTableCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		self->state = 3;
		break;
	case 3:
		self->pending->file = self->file;
		self->file = NULL;
		self->state = 0xD;
	case 0xD:
		wsprintf(datPath, "D:\\Media\\Disp\\map\\stage%02d.dat", self->pending->id);
		if (BeginReadFromPath(datPath, &self->file)) {
			self->state = 0xE;
		}
		break;
	case 0xE:
		if (CacheHeldFile()) {
			RelocateSection((FileSection *)self->file);
			self->nextSection = &((FileSection *)self->file)->first;
			self->state = 0x10;
		}
		break;
	case 0x10:
		self->groupStep_MAYBE = 0;
		self->state = 0x11;
	case 0x11:
		self->section = (FileSection *)self->nextSection->offset;
		self->nextSection = (FileSectionEntry *)self->nextSection->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->textures = (DWORD *)operator new(section->count * 4);
		self->state = 0x12;
	case 0x12:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				self->pending->textures[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {
				self->pending->textures[i] = 0;
			}
			self->pending->textureCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		self->state = 0x13;
		break;
	case 0x13:
		self->groupStep_MAYBE = 0;
		self->state = 0x14;
	case 0x14:
		self->section = (FileSection *)self->nextSection->offset;
		self->nextSection = (FileSectionEntry *)self->nextSection->next;
		RelocateSection(self->section);
		self->currentSection = self->section;
		section = self->section;
		entry = &section->first;
		self->pending->models = (Progress **)operator new(section->count * 4);
		self->state = 0x15;
	case 0x15:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				void * nodes = (void *)(entry->offset + 0x10);
				RelocateModels((void *)entry->offset, nodes);
				self->pending->models[i] = new Progress;
				if (self->pending->id != 0) {
					self->pending->models[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)nodes);
				} else {
					switch (i - 1) {
					case 0: case 1: case 2: case 3: case 4: case 5: case 6:
					case 0xD: case 0xE: case 0x11: case 0x12: case 0x15:
						break;
					default:
						self->pending->models[i]->flags &= ~0x40;
						self->pending->models[i]->flags |= 0x40;
					}
					self->pending->models[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)nodes);
				}
				self->pending->models[i]->partTextures = (UINT *)self->pending->data[i];
			} else {
				self->pending->models[i] = NULL;
			}
			self->pending->modelCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		self->state = 0x16;
		break;
	case 0x16:
		self->pending->prevNext = self->tail;
		*self->tail = self->pending;
		self->tail = &self->pending->next;
		self->pending = NULL;
		virtualFree(self->file);
		self->file = NULL;
		self->state = 0x17;
		break;
	case 0x17:
		self->readPending = FALSE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00035DC0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Discards a partial map and unlinks the requested resident map.
void FileManager::freeMap(UINT id) {
	MapView * self = (MapView *)this;
	if (self->pending != NULL) {
		if (self->pending->binTable != NULL) { operator delete(self->pending->binTable); self->pending->binTable = NULL; }
		if (self->pending->sprites != NULL) { operator delete(self->pending->sprites); self->pending->sprites = NULL; }
		if (self->pending->models != NULL) {
			for (UINT i = 0; i < self->pending->modelCount; i++) delete self->pending->models[i];
			operator delete(self->pending->models); self->pending->models = NULL;
		}
		if (self->pending->data != NULL) { operator delete(self->pending->data); self->pending->data = NULL; }
		if (self->pending->textures != NULL) {
			for (UINT i = 0; i < self->pending->textureCount; i++) g_textureSlots.ReleaseTexture(self->pending->textures[i]);
			operator delete(self->pending->textures); self->pending->textures = NULL;
		}
		if (self->pending->file != NULL) { VirtualFree(self->pending->file, 0, 0x8000); self->pending->file = NULL; }
		operator delete(self->pending); self->pending = NULL;
		if (self->file != NULL) { VirtualFree(self->file, 0, 0x8000); self->file = NULL; }
	}
	for (MapRecord * p = self->list; p != NULL; p = p->next) {
		if (p->id != id) continue;
		if (p->binTable != NULL) { operator delete(p->binTable); p->binTable = NULL; }
		if (p->sprites != NULL) { operator delete(p->sprites); p->sprites = NULL; }
		if (p->models != NULL) {
			for (UINT i = 0; i < p->modelCount; i++) delete p->models[i];
			operator delete(p->models); p->models = NULL;
		}
		if (p->data != NULL) { operator delete(p->data); p->data = NULL; }
		if (p->textures != NULL) {
			for (UINT i = 0; i < p->textureCount; i++) g_textureSlots.ReleaseTexture(p->textures[i]);
			operator delete(p->textures); p->textures = NULL;
		}
		if (p->file != NULL) { VirtualFree(p->file, 0, 0x8000); p->file = NULL; }
		*p->prevNext = p->next;
		if (p->next != NULL) p->next->prevNext = p->prevNext;
		else self->tail = p->prevNext;
		operator delete(p); return;
	}
}

// Address: 0x00036050
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this, and the record allocated by a number that is its sizeof)
// Starts a new stage, rejecting an id already on the resident list.
BOOL FileManager::initStage_MAYBE1(UINT stageId) {
	StageView * self = (StageView *)this;
	for (StagePtrs * p = self->stages; p; p = p->next) if (p->stageId == stageId) return FALSE;
	self->stgBinLoadState = 0; self->stageId = stageId;
	StagePtrs * entry = (StagePtrs *)operator new(0x14);
	self->stagePtrs = entry;
	memset(entry, 0, 0x14);
	return TRUE;
}

// Address: 0x000360B0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
BOOL FileManager::checkStage_MAYBE1(UINT stageId) {
	for (StagePtrs * p = ((StageView *)this)->stages; p != NULL; p = p->next) if (p->stageId == stageId) return TRUE;
	return FALSE;
}

// Address: 0x000360E0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
StageBin * FileManager::getStage_MAYBE1(UINT stageId, UINT y, UINT z) {
	for (StagePtrs * p = ((StageView *)this)->stages; p != NULL; p = p->next) if (p->stageId == stageId) return p->stageBin;
	return NULL;
}

// Address: 0x00036110
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this, and the stage file's header read as indexed words)
// Begins the remaining groups of an already resident stage.
BOOL FileManager::initStage_MAYBE2(UINT stageId) {
	StageView * self = (StageView *)this;
	for (StagePtrs * p = self->stages; p != NULL; p = p->next) {
		if (p->stageId == stageId) {
			if (p->stageBin->IsGroupLoaded(1)) return FALSE;
			self->stgBinLoadState = 0; self->stageId = stageId;
			self->nextModelSet = ((UINT *)p->stageBin->fileBuf)[8];
			self->modelSetEnd = ((UINT *)p->stageBin->fileBuf)[9]; self->stagePtrs = p;
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x00036190
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
BOOL FileManager::checkStage_MAYBE2(UINT stageId) {
	for (StagePtrs * p = ((StageView *)this)->stages; p != NULL; p = p->next) if (p->stageId == stageId) return p->stageBin->IsGroupLoaded(1);
	return FALSE;
}

// Address: 0x000361C0
// Status: matching
BOOL FileManager::getStage_MAYBE2(UINT stageId, UINT y, UINT z) { return FALSE; }

// Address: 0x000361D0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
void FileManager::freeStage_MAYBE2(UINT id) {
	for (StagePtrs * p = ((StageView *)this)->stages; p != NULL; p = p->next) if (p->stageId == id) {
		if (p->stageBin == NULL) return;
		p->stageBin->ReleaseGroup(1); return;
	}
}

// Address: 0x00036210
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// The custom-stage drive is used for major 4 and minor ids outside 0..5.
void FileManager::makeStagePath(char * dst, char * suffix) {
	UINT id = ((StageView *)this)->stageId;
	UINT major = (id >> 16) % 10;
	UINT minor = (id & 0xFFFF) % 10;
	if (major != 4 && minor < 6) wsprintf(dst, "D:\\Media\\Stage\\Stg%1d%1d_%s", major, minor, suffix);
	else wsprintf(dst, "A:\\Media\\Stage\\Custom\\Stg%1d%1d_%s", major, minor, suffix);
}

// Address: 0x00036280
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this, and the stage file's header read as indexed words)
// Each successful operation falls through into the next read step in the same
// frame. The stage .bin stays resident; textures take ownership of t.bin.
BOOL FileManager::readStage_MAYBE1() {
	StageView * self = (StageView *)this;
	char path[260];
	switch (self->stgBinLoadState) {
	case 0:
		makeStagePath(path, ".bin");
		if (!BeginReadFromPath(path, &self->stagePtrs->stageBinFileBuf)) break;
		self->stgBinLoadState = 1;
	case 1:
		if (!CacheHeldFile()) break;
		self->stagePtrs->stageBin = new StageBin(self->stagePtrs->stageBinFileBuf);
		self->stgBinLoadState = 2;
	case 2:
		makeStagePath(path, "t.bin");
		if (!BeginReadFromPath(path, &self->stageFileBuf)) break;
		self->stgBinLoadState = 3;
	case 3:
		if (!CacheHeldFile()) break;
		self->stagePtrs->stageBin->KeepTextureAnimations(self->stageFileBuf);
		self->stageFileBuf = NULL; self->stgBinLoadState = 4;
	case 4:
		makeStagePath(path, "t.dat");
		if (!BeginReadFromPath(path, &self->stageFileBuf)) break;
		self->stgBinLoadState = 5;
	case 5:
		if (!CacheHeldFile()) break;
		self->stagePtrs->stageBin->LoadExtraModels(self->stageFileBuf);
		VirtualFree(self->stageFileBuf, 0, 0x8000); self->stageFileBuf = NULL;
		self->stgBinLoadState = 6;
		self->nextModelSet = ((UINT *)self->stagePtrs->stageBin->fileBuf)[7];
		self->modelSetEnd = ((UINT *)self->stagePtrs->stageBin->fileBuf)[8];
	case 6:
		if (self->nextModelSet < self->modelSetEnd) {
			makeStagePath(path, ""); wsprintf(path, "%s%02d.dat", path, self->nextModelSet);
			if (!BeginReadFromPath(path, &self->stageFileBuf)) break;
			self->stgBinLoadState = 7;
		} else goto done;
	case 7:
		if (CacheHeldFile()) {
			self->stagePtrs->stageBin->LoadModelSet(self->nextModelSet, (UINT *)self->stageFileBuf);
			VirtualFree(self->stageFileBuf, 0, 0x8000); self->stageFileBuf = NULL;
			self->nextModelSet++; self->stgBinLoadState = 6;
		}
		break;
	case 8: return TRUE;
	}
	return FALSE;
done:
	self->stagePtrs->prevNext = self->pointerToLinkedList; *self->pointerToLinkedList = self->stagePtrs;
	self->pointerToLinkedList = &self->stagePtrs->next; self->stagePtrs->stageId = self->stageId;
	self->stagePtrs = NULL; self->stgBinLoadState = 8; return TRUE;
}

// Address: 0x000365C0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// The parameter is compared as an integer key.
void FileManager::freeStage_MAYBE1(char * path) {
	StageView * self = (StageView *)this;
	for (StagePtrs * p = self->stages; p != NULL; p = p->next) {
		if (p->stageId != (UINT)path) continue;
		delete p->stageBin;
		if (p->stageBinFileBuf != NULL) VirtualFree(p->stageBinFileBuf, 0, 0x8000);
		*p->prevNext = p->next;
		if (p->next != NULL) p->next->prevNext = p->prevNext;
		else self->pointerToLinkedList = p->prevNext;
		operator delete(p); return;
	}
}

// Address: 0x00036640
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Reads only the deferred groups of an existing stage.
BOOL FileManager::readStage_MAYBE2() {
	StageView * self = (StageView *)this;
	char path[260];
	switch (self->stgBinLoadState) {
	case 0:
		if (self->nextModelSet < self->modelSetEnd) {
			makeStagePath(path, ""); wsprintf(path, "%s%02d.dat", path, self->nextModelSet);
			if (!BeginReadFromPath(path, &self->stageFileBuf)) return FALSE;
			self->stgBinLoadState = 1;
		} else goto done;
	case 1:
		if (CacheHeldFile()) {
			self->stagePtrs->stageBin->LoadModelSet(self->nextModelSet, (UINT *)self->stageFileBuf);
			VirtualFree(self->stageFileBuf, 0, 0x8000); self->stageFileBuf = NULL;
			self->nextModelSet++; self->stgBinLoadState = 0;
		}
		break;
	case 2: return TRUE;
	}
	return FALSE;
done:
	self->stagePtrs = NULL; self->stgBinLoadState = 2; return TRUE;
}
