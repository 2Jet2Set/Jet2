/* JSRF Decompilation: JSRF/Effect/EffectView.cpp
Effect-file relocation and ownership, starting at 0x36AF0, and the effect and
stage object file readers of FileManager, to 0x3845F. The readers of talk events,
mark textures, titles and logos that follow are objects of their own
(TalkEventFiles, MarkTexFiles, TitleFiles, LogoFiles): in the image each
one's table strings come out right ahead of its functions' constants and behind
the previous group's, as each object's own data does. EH handler 0x1870D6 differs from
the preceding model helper's handler 0x1870CB, supporting the cut at 0x36AF0;
readStageObj's handler 0x1870EE follows 0x1870D6 in the same sequence, and no
function in 0x36AF0-0x38527 has an EH handler of a lower address.
*/
#include <string.h>
#include "EffectView.hpp"
#include "../Musashi.hpp" // CEffectManager, EndEffectGroup
#include "../Core/CTextureSlots.hpp"
#include "../Sound/TrtSoundXbox.hpp"
void RelocateSection(FileSection * file); // relocates a section of a loaded file (FileTypeReaders.cpp)
// StageObjectHelpers.hpp defines the model set but its includes redefine CEffectManager
void SetupModelSlot(StageObjFile * file, UINT index, ProgressNode * nodes);

// Address: 0x00036AF0
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Binds model data to every record with the section's model index.
void BindEffectModels(EffectRecord * records, FileSection * file) {
	file = (FileSection *)((BYTE *)file + 0x10);
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		FileSectionEntry * previous = entry;
		entry = (FileSectionEntry *)((BYTE *)entry + 0x10);
		for (EffectRecord * p = records; p != NULL; p = p->next) if (p->modelIndex == i) p->model->partTextures = (UINT *)((BYTE *)entry);
		entry = (FileSectionEntry *)((BYTE *)file + previous->next);
	}
}

// Address: 0x00036B50
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Relocates and binds the sprite section of each effect record.
void BindEffectSprites(EffectRecord * records, FileSection * file) {
	file = (FileSection *)((BYTE *)file + 0x10);
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		FileSectionEntry * previous = entry;
		entry = (FileSectionEntry *)((BYTE *)entry + 0x10);
		RelocateEntries((BYTE *)entry);
		for (EffectRecord * p = records; p != NULL; p = p->next) if (p->modelIndex == i) p->sprites = (BYTE *)entry;
		entry = (FileSectionEntry *)((BYTE *)file + previous->next);
	}
}

// Address: 0x00036BB0
// Status: matching
// Uses a shared path buffer and selects the binary or data suffix.
char * EffectFilePath(int id, int kind) {
	strcpy(g_effectPathBuffer, g_effectPaths[id]);
	if (kind == 0) strcat(g_effectPathBuffer, ".dat");
	else strcat(g_effectPathBuffer, ".bin");
	return g_effectPathBuffer;
}

// One step of reading a shared record from its sections (no address: the original expands
// these two in place).
static inline void parsePart(int kind, EffectRecord * record, FileSectionEntry * data) {
	switch (kind) {
	case 0: CopyEffectRecords((FileSection *)(data + 2), record); break;
	case 1: AssignEffectTextures(record, (FileSection *)data); break;
	case 2: CreateEffectModels(record, (FileSection *)data); break;
	}
}

// Makes the shared record of an effect the first time it is needed.
static inline BOOL createRecord(int index, FileSectionEntry * data, EffectRecord ** out) {
	BOOL created = FALSE;
	if (g_effectSharedRecords[index].records == NULL) {
		created = TRUE;
		EffectRecord * record = (EffectRecord *)operator new(0x66C);
		g_effectSharedRecords[index].records = record;
		*out = record;
		memset(record, 0, 0x66C);
		parsePart(0, record, data);
	}
	return created;
}

// Address: 0x00036C20
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Loads shared effect records and increments their reference counts. The file
// buffer is always freed, even when this effect id was already loaded.
void LoadEffects(int id, void ** buf) {
	if (g_effectFileStates[id].loaded) { VirtualFree(*buf, 0, 0x8000); *buf = NULL; return; }
	{
		FileSectionEntry * current = (FileSectionEntry *)((BYTE *)*buf + 0x10);
		if ((UINT)id <= 5) {
			FileSectionEntry * root = current;
			current += 2;
			for (UINT i = 0; i < 2; i++) {
				g_effectFileStates[id].textures[i] = g_textureSlots.ParseTexture(current + 1);
				current = (FileSectionEntry *)((BYTE *)*buf + current->next + root->offset);
			}
		}
		int index;
		for (UINT i = 0; (index = g_effectRecordIds[id][i]) >= 0; i++) {
			EffectRecord * record;
			FileSectionEntry * section = current;
			current++;
			BOOL created = createRecord(index, current, &record);
			current = (FileSectionEntry *)((BYTE *)*buf + section->next);
			if (created) parsePart(1, record, current);
			current = (FileSectionEntry *)((BYTE *)*buf + current->next);
			if (created) parsePart(2, record, current);
			current = (FileSectionEntry *)((BYTE *)*buf + current->next);
			if (created) {
				for (int j = 0; j < 133; j++) {
					if (g_effectKinds[j].recordIndex == index) {
						g_effectKinds[j].settings = record;
						if (record->textured_MAYBE == 1) {
							for (EffectRecord * p = record; p != NULL; p = p->next) if (p->model != NULL) {
								p->model->stage1Key = TextureKeyForKind(g_effectKinds[j].kind);
								p->model->stage1Colour.x = g_effectKinds[j].scale; p->model->stage1Colour.y = g_effectKinds[j].scale;
								p->model->stage1Colour.z = 0.0f; p->model->stage1Colour.w = 0.0f;
							}
						}
					}
					if (g_effectKinds[j].secondRecordIndex == index) g_effectKinds[j].endSettings = record;
				}
			}
			g_effectSharedRecords[index].references++;
		}
	}
	VirtualFree(*buf, 0, 0x8000); *buf = NULL;
}

// Address: 0x00036E60
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Retains the .bin and binds its model and sprite data to the shared records.
void RetainEffectBin(int id, void ** buf) {
	if (g_effectFileStates[id].loaded) { VirtualFree(*buf, 0, 0x8000); *buf = NULL; return; }
	{
		FileSection * current = (FileSection *)((BYTE *)*buf + 0x10);
		g_effectFileStates[id].file = *buf;
		for (UINT i = 0; g_effectRecordIds[id][i] != -1; i++) {
			EffectRecord * records = g_effectSharedRecords[g_effectRecordIds[id][i]].records;
			BindEffectModels(records, current);
			current = (FileSection *)((BYTE *)*buf + current->count);
			BindEffectSprites(records, current);
			current = (FileSection *)((BYTE *)*buf + current->count);
		}
		g_effectFileStates[id].loaded = TRUE; return;
	}
	VirtualFree(*buf, 0, 0x8000); *buf = NULL;
}

// Address: 0x00036F10
// Status: matching
// Releases the shared records of effect file id once their last reference is
// dropped, and the file's own buffers, and tells the effect manager (action 0xE8).
void ReleaseEffects(int id) {
	if (!g_effectFileStates[id].loaded) return;
	int index;
	UINT i = 0;
	for (index = g_effectRecordIds[id][0]; index >= 0; index = g_effectRecordIds[id][++i]) {
		if (g_effectSharedRecords[index].references > 0 && --g_effectSharedRecords[index].references <= 0) {
			EffectRecord * record = g_effectSharedRecords[index].records;
			if (record != NULL) {
				do {
					if (record->model != NULL) delete record->model;
					g_textureSlots.ReleaseTexture(record->texture);
					EffectRecord * next = record->next;
					operator delete(record);
					record = next;
				} while (record != NULL);
				g_effectSharedRecords[g_effectRecordIds[id][i]].records = NULL;
			}
			for (UINT j = 0; j < 133; j++) {
				if (g_effectKinds[j].recordIndex == index) {
					EndEffectGroup(j);
					g_effectKinds[j].settings = NULL;
				}
				if (g_effectKinds[j].secondRecordIndex == index) g_effectKinds[j].endSettings = NULL;
			}
		}
	}
	if (g_effectFileStates[id].file != NULL) { VirtualFree(g_effectFileStates[id].file, 0, 0x8000); g_effectFileStates[id].file = NULL; }
	for (int k = 0; k < 2; k++) {
		if (g_effectFileStates[id].textures[k] != 0) {
			g_textureSlots.ReleaseTexture(g_effectFileStates[id].textures[k]);
			g_effectFileStates[id].textures[k] = 0;
		}
	}
	g_effectFileStates[id].loaded = FALSE;
	CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
	if (effects != NULL) effects->waitingForFile = 1;
}

// Address: 0x000370A0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this, and the file chosen by ((id != 5) - 1 & 0x13) + 6)
// Reads the effect files one step per call: the shared effect file 6 (or 25
// for the id 5), then the file of the id, then the common sound effect file.
BOOL FileManager::readEffect() {
	EffectView * self = (EffectView *)this;
	switch (self->state) {
	case 0:
		if (g_effectFileStates[6].loaded) goto loaded6;
		{
			int file = ((self->effectId != 5) - 1 & 0x13) + 6;
			if (this->BeginReadFromPath(EffectFilePath(file, 0), (void **)&self->fileBuf)) self->state = 1;
		}
		break;
	case 1:
		if (this->CacheHeldFile()) { LoadEffects(6, (void **)&self->fileBuf); self->state = 2; }
		break;
	case 2:
		if (g_effectPaths[6][1] != 0) {
			int file = ((self->effectId != 5) - 1 & 0x13) + 6;
			if (this->BeginReadFromPath(EffectFilePath(file, 1), (void **)&self->fileBuf)) self->state = 3;
		}
		break;
	case 3:
		if (this->CacheHeldFile()) {
			RetainEffectBin(6, (void **)&self->fileBuf);
		loaded6:
			self->state = 4;
		}
		break;
	case 4:
		if (g_effectFileStates[self->effectId].loaded) goto loaded;
		if (this->BeginReadFromPath(EffectFilePath(self->effectId, 0), (void **)&self->fileBuf)) self->state = 5;
		break;
	case 5:
		if (this->CacheHeldFile()) { LoadEffects(self->effectId, (void **)&self->fileBuf); self->state = 6; }
		break;
	case 6:
		if (g_effectPaths[self->effectId][1] != 0) {
			if (this->BeginReadFromPath(EffectFilePath(self->effectId, 1), (void **)&self->fileBuf)) self->state = 7;
		}
		break;
	case 7:
		if (this->CacheHeldFile()) {
			RetainEffectBin(self->effectId, (void **)&self->fileBuf);
		loaded:
			self->state = 8;
		}
		break;
	case 8:
		if (this->BeginReadFromPath(makeSoundEffectFilepath(0x34), (void **)&self->fileBuf)) self->state = 9;
		break;
	case 9:
		if (this->CacheHeldFile()) {
			AddWavInfo(0x34, (void *)self->fileBuf);
			virtualFree((void *)self->fileBuf);
			self->fileBuf = 0;
			self->state = 0xE;
		}
		break;
	case 0xE:
		self->queued[self->effectId] = 0;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00037370
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Frees the sound effects and the effect files of the current id when loaded.
void FileManager::freeEffect(UINT id) {
	EffectView * self = (EffectView *)this;
	if (g_effectFileStates[self->effectId].loaded) {
		ReleaseWavInfo(eSFXFILE_SE_STG01_2);
		ReleaseEffects(id);
		ReleaseEffects(6);
		CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE8);
		if (effects != NULL) effects->waitingForFile = 1;
	}
}

// Address: 0x000373C0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Returns TRUE like the other init functions of its table (0x38DA0): the 1 of the return
// is shared with the stores and takes eax, which leaves edx to the argument.
// Starts a stage object read of the file number: the kind selects the group
// of files (0-4 as they are, 5-8 the third, 9-11 the first, 12-15 the second).
BOOL FileManager::initStageObj(UINT id) {
	StageObjView * self = (StageObjView *)this;
	self->state = 0;
	self->pendingRead = TRUE;
	self->id = id;
	switch (id) {
	case 0: case 1: case 2: case 3: case 4:
		self->kind = id;
		break;
	case 5: case 6: case 7: case 8:
		self->kind = 3;
		break;
	case 9: case 10: case 11:
		self->kind = 1;
		break;
	case 12: case 13: case 14: case 15:
		self->kind = 2;
	}
	return TRUE;
}

// Address: 0x00037450
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
BOOL FileManager::checkStageObj(UINT id) {
	StageObjView * self = (StageObjView *)this;
	for (StageObjFile * file = self->list; file != NULL; file = file->next) {
		if (file->id == id) return TRUE;
	}
	return FALSE;
}

// Address: 0x00037480
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
void * FileManager::getStageObj(UINT kind, UINT y, UINT z) {
	StageObjView * self = (StageObjView *)this;
	for (StageObjFile * file = self->list; file != NULL; file = file->next) {
		if (file->kind != kind) continue;
		switch (y) {
		case 0: return (void *)file->textures1[z];
		case 1: return (void *)file->textures2[z];
		case 2: return file->models[z - (kind << 10)];
		case 3: return file->bin2[z - (kind << 10)];
		case 4: return file->bin3[z - (kind << 10)];
		case 5: return file->bin4[z];
		case 6: return file->bin5[z - (kind << 10)];
		case 7: return file->bin6[z - (kind << 10)];
		}
	}
	return NULL;
}

// Address: 0x00037550
// Status: matching
// Quality: stand-in (a member is reached by a raw byte offset)
// Reads StgObj<n><m>.bin and .dat of one stage object file, one step per call:
// every section becomes a table in the object (the .bin sections are relocated
// where they need it, the .dat sections are the textures and the models, which
// take .bin section 0 as their +0x60). Like readCarObj, each section's loop
// completes in the call that starts it, so the locals it could resume with are
// never read uninitialized. The state after the first texture section is 0x1E
// (not 0x1B), as in the original.
BOOL FileManager::readStageObj() {
	StageObjView * self = (StageObjView *)this;
	char binPath[256];
	char datPath[256];
	FileSection * section;
	FileSectionEntry * entry;
	UINT i;
	int major;
	StageObjFile * file;
	switch (self->state) {
	case 0:
		for (file = self->list; file != NULL; file = file->next) {
			if (file->id == self->id) {
				self->state = 0x23;
				return FALSE;
			}
		}
		self->pending = (StageObjFile *)operator new(sizeof(StageObjFile));
		memset(self->pending, 0, sizeof(StageObjFile));
		self->pending->kind = self->kind;
		self->pending->id = self->id;
		self->state = 1;
		break;
	case 1:
		switch (self->id) {
		case 1: case 2: case 3:
			major = 1;
			break;
		default:
			major = 0;
			break;
		case 5: case 6: case 7: case 8:
			major = self->id - 3;
			break;
		case 9: case 10: case 11:
			major = self->id - 7;
			break;
		case 12: case 13: case 14: case 15:
			major = self->id - 10;
		}
		wsprintf(binPath, "D:\\Media\\StgObj\\StgObj%1d%1d.bin", major, self->pending->kind);
		if (this->BeginReadFromPath(binPath, &self->fileBuf)) {
			self->state = 2;
		}
		break;
	case 2:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)self->fileBuf);
			self->entry = (FileSectionEntry *)((BYTE *)self->fileBuf + 0x10);
			self->state = 4;
		}
		break;
	case 3:
		goto binDone;
	case 4:
		self->groupStep_MAYBE = 0;
		self->state = 5;
	case 5:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->bin1 = (void **)operator new(section->count << 2);
		self->state = 6;
	case 6:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					self->pending->bin1[i] = (void *)entry->offset;
				} else {
					self->pending->bin1[i] = NULL;
				}
				self->pending->bin1Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 7;
		break;
	case 7:
		self->state = 8;
	case 8:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->bin2 = (void **)operator new(section->count << 2);
		self->state = 9;
	case 9:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					self->pending->bin2[i] = (void *)entry->offset;
					RelocateEntries(self->pending->bin2[i]);
				} else {
					self->pending->bin2[i] = NULL;
				}
				self->pending->bin2Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 0xA;
		break;
	case 0xA:
		self->state = 0xB;
	case 0xB:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->bin3 = (void **)operator new(section->count << 2);
		self->state = 0xC;
	case 0xC:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					self->pending->bin3[i] = (void *)entry->offset;
					g_collisionManager.RelocateTree((RelocNode *)self->pending->bin3[i], (int)self->pending->bin3[i]);
				} else {
					self->pending->bin3[i] = NULL;
				}
				self->pending->bin3Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 0xD;
		break;
	case 0xD:
		self->state = 0xE;
	case 0xE:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->bin4 = (void **)operator new(section->count << 2);
		self->state = 0xF;
	case 0xF:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					self->pending->bin4[i] = (void *)entry->offset;
				} else {
					self->pending->bin4[i] = NULL;
				}
				self->pending->bin4Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 0x10;
	case 0x10:
		self->state = 0x11;
	case 0x11:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		self->currentSection = self->section;
		section = self->section;
		entry = &section->first;
self->pending->bin5 = (void **)operator new(section->count << 2);
		self->state = 0x12;
	case 0x12:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					switch (self->pending->kind) {
					case 2:
						if (i <= 4) g_collisionManager.AddIfNonZero((int *)entry->offset, entry->offset);
						break;
					case 3:
						if (i >= 7 && i <= 0x12) g_collisionManager.AddIfNonZero((int *)entry->offset, entry->offset);
					}
					self->pending->bin5[i] = (void *)entry->offset;
				} else {
					self->pending->bin5[i] = NULL;
				}
				self->pending->bin5Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 0x13;
	case 0x13:
		self->state = 0x14;
	case 0x14:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->bin6 = (void **)operator new(section->count << 2);
		self->state = 0x15;
	case 0x15:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					self->pending->bin6[i] = (void *)entry->offset;
				} else {
					self->pending->bin6[i] = NULL;
				}
				self->pending->bin6Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 3;
	binDone:
		self->pending->bin = self->fileBuf;
		self->fileBuf = NULL;
		self->state = 0x16;
	case 0x16:
		switch (self->id) {
		case 1: case 2: case 3:
			major = 1;
			break;
		default:
			major = 0;
			break;
		case 5: case 6: case 7: case 8:
			major = self->id - 3;
			break;
		case 9: case 10: case 11:
			major = self->id - 7;
			break;
		case 12: case 13: case 14: case 15:
			major = self->id - 10;
		}
		wsprintf(datPath, "D:\\Media\\StgObj\\StgObj%1d%1d.dat", major, self->pending->kind);
		if (this->BeginReadFromPath(datPath, &self->fileBuf)) {
			self->state = 0x17;
		}
		break;
	case 0x17:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)self->fileBuf);
			self->entry = (FileSectionEntry *)((BYTE *)self->fileBuf + 0x10);
			self->state = 0x19;
		}
		break;
	case 0x19:
		self->groupStep_MAYBE = 0;
		self->state = 0x1A;
	case 0x1A:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->textures1 = (DWORD *)operator new(section->count << 2);
		self->state = 0x1E;
	case 0x1B:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					self->pending->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);
				} else {
					self->pending->textures1[i] = 0;
				}
				self->pending->textures1Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 0x1C;
		break;
	case 0x1C:
		self->groupStep_MAYBE = 0;
		self->state = 0x1D;
	case 0x1D:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		entry = &self->section->first;
		section = self->section;
		self->currentSection = section;
		self->pending->textures2 = (DWORD *)operator new(section->count << 2);
		self->state = 0x1E;
	case 0x1E:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					self->pending->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);
				} else {
					self->pending->textures2[i] = 0;
				}
				self->pending->textures2Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		self->state = 0x1F;
		break;
	case 0x1F:
		self->groupStep_MAYBE = 0;
		self->state = 0x20;
	case 0x20:
		self->section = (FileSection *)self->entry->offset;
		self->entry = (FileSectionEntry *)self->entry->next;
		RelocateSection(self->section);
		section = self->section;
		self->currentSection = section;
		entry = &section->first;
		self->pending->models = (Progress **)operator new(section->count << 2);
		self->state = 0x21;
	case 0x21: {
		UINT total = 0;
		FileSectionEntry * sized = entry;
		for (UINT n = section->count; n > 0; n--) {
			if (sized->size != 0) {
				total += ((FileSection *)sized->offset)->count;
			}
			sized = (FileSectionEntry *)sized->next;
		}
		g_drawFactory->CreateEntryList(total, 0, &self->pending->device);
		for (i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				void * nodes = (void *)(entry->offset + 0x10);
				RelocateModels((void *)entry->offset, nodes);
				self->pending->models[i] = new Progress;
				SetupModelSlot(self->pending, i, (ProgressNode *)nodes);
				self->pending->models[i]->partTextures = (UINT *)self->pending->bin1[i];
			} else {
				self->pending->models[i] = NULL;
			}
			self->pending->modelCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		self->state = 0x22;
		break;
	}
	case 0x22:
		self->pending->ptrToNextOfPrev = self->tail;
		*self->tail = self->pending;
		self->tail = &self->pending->next;
		self->pending = NULL;
		virtualFree(self->fileBuf);
		self->fileBuf = NULL;
		self->state = 0x23;
		break;
	case 0x23:
		self->pendingRead = FALSE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00038090
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Frees the stage object file being read (and the file buffer of the read) and
// then the one with the id from the list: the tables in the reverse order of the
// reader, the models by their deleting destructor, the textures by their handles.
void FileManager::freeStageObj(UINT id) {
	StageObjView * self = (StageObjView *)this;
	if (self->pending != NULL) {
		if (self->pending->bin6 != NULL) { operator delete(self->pending->bin6); self->pending->bin6 = NULL; }
		if (self->pending->bin5 != NULL) { operator delete(self->pending->bin5); self->pending->bin5 = NULL; }
		if (self->pending->bin4 != NULL) { operator delete(self->pending->bin4); self->pending->bin4 = NULL; }
		if (self->pending->bin3 != NULL) { operator delete(self->pending->bin3); self->pending->bin3 = NULL; }
		if (self->pending->bin2 != NULL) { operator delete(self->pending->bin2); self->pending->bin2 = NULL; }
		if (self->pending->models != NULL) {
			for (UINT i = 0; i < self->pending->modelCount; i++) {
				if (self->pending->models[i] != NULL) delete self->pending->models[i];
			}
			operator delete(self->pending->models);
			self->pending->models = NULL;
		}
		if (self->pending->bin1 != NULL) { operator delete(self->pending->bin1); self->pending->bin1 = NULL; }
		if (self->pending->textures2 != NULL) {
			for (UINT i = 0; i < self->pending->textures2Count; i++) g_textureSlots.ReleaseTexture(self->pending->textures2[i]);
			operator delete(self->pending->textures2);
			self->pending->textures2 = NULL;
		}
		if (self->pending->textures1 != NULL) {
			for (UINT i = 0; i < self->pending->textures1Count; i++) g_textureSlots.ReleaseTexture(self->pending->textures1[i]);
			operator delete(self->pending->textures1);
			self->pending->textures1 = NULL;
		}
		if (self->pending->bin != NULL) { VirtualFree(self->pending->bin, 0, 0x8000); self->pending->bin = NULL; }
		if (self->pending->device != NULL) self->pending->device->Release();
		operator delete(self->pending);
		self->pending = NULL;
		if (self->fileBuf != NULL) { VirtualFree(self->fileBuf, 0, 0x8000); self->fileBuf = NULL; }
	}
	for (StageObjFile * file = self->list; file != NULL; file = file->next) {
		if (file->id != id) continue;
		if (file->bin6 != NULL) { operator delete(file->bin6); file->bin6 = NULL; }
		if (file->bin5 != NULL) { operator delete(file->bin5); file->bin5 = NULL; }
		if (file->bin4 != NULL) { operator delete(file->bin4); file->bin4 = NULL; }
		if (file->bin3 != NULL) { operator delete(file->bin3); file->bin3 = NULL; }
		if (file->bin2 != NULL) { operator delete(file->bin2); file->bin2 = NULL; }
		if (file->models != NULL) {
			for (UINT i = 0; i < file->modelCount; i++) {
				if (file->models[i] != NULL) delete file->models[i];
			}
			operator delete(file->models);
			file->models = NULL;
		}
		if (file->bin1 != NULL) { operator delete(file->bin1); file->bin1 = NULL; }
		if (file->textures2 != NULL) {
			for (UINT i = 0; i < file->textures2Count; i++) g_textureSlots.ReleaseTexture(file->textures2[i]);
			operator delete(file->textures2);
			file->textures2 = NULL;
		}
		if (file->textures1 != NULL) {
			for (UINT i = 0; i < file->textures1Count; i++) g_textureSlots.ReleaseTexture(file->textures1[i]);
			operator delete(file->textures1);
			file->textures1 = NULL;
		}
		if (file->bin != NULL) { VirtualFree(file->bin, 0, 0x8000); file->bin = NULL; }
		if (file->device != NULL) file->device->Release();
		*file->ptrToNextOfPrev = file->next;
		if (file->next != NULL) file->next->ptrToNextOfPrev = file->ptrToNextOfPrev;
		else self->tail = file->ptrToNextOfPrev;
		operator delete(file);
		return;
	}
}

// Address: 0x002313A8
char g_effectPathBuffer[260] = { 0 };

