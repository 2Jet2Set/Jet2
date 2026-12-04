/* JSRF Decompilation: JSRF/Files/CacheCarEndingFiles.cpp
FileManager's cache table reader and the car and ending file readers.
*/

#include <string.h>
#include "FileTypeReaders.hpp"
#include "../Event/ActSequence.hpp"
#include "../Core/CTextureSlots.hpp"

void freeCurrentFile();
void RelocateSection(FileSection * file);

// Address: 0x00026170
// Status: matching
// Quality: stand-in (a goto from the state switch to a label behind it)
BOOL FileManager::readCacheTableEntry() {
	switch (this->cacheTableEntryReadState) {
	case 0:
		break;
	case 1:
		goto held;
	case 2:
		return TRUE;
	case 3:
		freeCurrentFile();
		this->cacheTableEntryReadDone = TRUE;
		return TRUE;
	default:
		return FALSE;
	}
	this->cacheTableEntryReadState = this->BeginReadFromPath((char *)this->currentFileId, &this->cacheTableEntryBuf) ? 1 : 3;
held:
	if (!this->CacheHeldFile()) {
		return FALSE;
	}
	this->cacheTableEntryReadDone = TRUE;
	this->cacheTableEntryReadState = 2;
	return TRUE;
}

// Address: 0x00026200
// Status: matching
BOOL FileManager::checkCacheTableEntry(char * id) {
	return this->cacheTableEntryReadDone;
}

// Address: 0x00026210
// Status: matching
void * FileManager::getCacheTableEntry(char * id, UINT y, UINT z) {
	if (this->cacheTableEntryReadDone != 0) {
		return this->cacheTableEntryBuf;
	}
	return NULL;
}

// Address: 0x00026230
// Status: matching
BOOL FileManager::initCacheTableEntry(char * path) {
	this->cacheTableEntryReadDone = 0;
	this->cacheTableEntryReadState = 0;
	if (this->cacheTableEntryBuf != NULL) {
		VirtualFree(this->cacheTableEntryBuf, 0, MEM_RELEASE);
		this->cacheTableEntryBuf = NULL;
	}
	return TRUE;
}

// Address: 0x00026280
// Status: matching
void FileManager::freeCacheTableEntry(UINT id) {
	if (this->cacheTableEntryBuf != NULL) {
		VirtualFree(this->cacheTableEntryBuf, 0, MEM_RELEASE);
		this->cacheTableEntryBuf = NULL;
	}
}

// Address: 0x000262B0
// Status: matching
// Quality: stand-in (each path offset relocated through a pointer local cast over the entry)
// Reads Cache<counter>.tbl and turns its offsets into pointers. A switch over the
// state with the blocks in the original's order (2, then 0 falling into 1); the
// success of BeginReadFromPath as the then-branch puts the failure after the final
// return, and the offset is updated through a pointer to it (load, add, store).
BOOL FileManager::readCacheTable() {
	char pathBuf[260];
	switch (this->cacheTableReadState) {
	case 2:
		freeCurrentFile();
		this->cacheTableRead = TRUE;
		return FALSE;
	case 0:
		wsprintf(pathBuf, "D:\\Media\\Cache\\Cache%02d.tbl", this->cacheCounter);
		if (this->BeginReadFromPath(pathBuf, (void **)&this->cacheTableFileBuf)) {
			this->cacheTableReadState = 1;
		} else {
			this->cacheTableReadState = 2;
			return FALSE;
		}
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		SCacheTable * fbuf = this->cacheTableFileBuf;
		fbuf->paths = (char **)((int)fbuf->paths + (int)fbuf);
		for (UINT i = 0; i < this->cacheTableFileBuf->count; i++) {
			UINT * path = (UINT *)&this->cacheTableFileBuf->paths[i];
			*path = *path + (UINT)fbuf;
		}
		this->cacheTableRead = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00026390
// Status: matching
BOOL FileManager::checkCacheTable(int id) {
	return this->cacheTableRead;
}

// Address: 0x000263A0
// Status: matching
SCacheTable * FileManager::getCacheTable(int id, UINT y, UINT z) {
	if (this->cacheTableRead != 0) {
		return this->cacheTableFileBuf;
	}
	return NULL;
}

// Address: 0x000263C0
// Status: matching
// Quality: stand-in (each path offset relocated through a pointer local cast over the entry)
// Reads DmCache<counter>.tbl the same way (the same table layout as SCacheTable).
BOOL FileManager::readDmCacheTable() {
	char pathBuf[260];
	switch (this->dmCacheTableReadState) {
	case 2:
		freeCurrentFile();
		this->dmCacheTableRead = TRUE;
		return FALSE;
	case 0:
		wsprintf(pathBuf, "D:\\Media\\Cache\\DmCache%02d.tbl", this->dmCacheCounter);
		if (this->BeginReadFromPath(pathBuf, &this->dmCacheTableBuffer)) {
			this->dmCacheTableReadState = 1;
		} else {
			this->dmCacheTableReadState = 2;
			return FALSE;
		}
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		SCacheTable * table = (SCacheTable *)this->dmCacheTableBuffer;
		table->paths = (char **)((int)table->paths + (int)table);
		for (UINT i = 0; i < ((SCacheTable *)this->dmCacheTableBuffer)->count; i++) {
			UINT * path = (UINT *)&((SCacheTable *)this->dmCacheTableBuffer)->paths[i];
			*path = *path + (UINT)table;
		}
		this->dmCacheTableRead = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x000264A0
// Status: matching
BOOL FileManager::checkDmCacheTable(UINT id) {
	return this->dmCacheTableRead;
}

// Address: 0x000264B0
// Status: matching
void * FileManager::getDmCacheTable(UINT id, UINT y, UINT z) {
	if (this->dmCacheTableRead != 0) {
		return this->dmCacheTableBuffer;
	}
	return NULL;
}

// Address: 0x000264D0
// Status: matching
BOOL FileManager::initCache(int counter) {
	if (this->cacheTableFileBuf != NULL) {
		VirtualFree(this->cacheTableFileBuf, 0, MEM_RELEASE);
		this->cacheTableFileBuf = NULL;
	}
	this->cacheCounter = counter;
	this->cacheTableReadState = 0;
	this->cacheTableRead = FALSE;
	return TRUE;
}

// Address: 0x00026520
// Status: matching
void FileManager::freeCacheTable(UINT id) {
	if (this->cacheTableFileBuf != NULL) {
		VirtualFree(this->cacheTableFileBuf, 0, MEM_RELEASE);
		this->cacheTableFileBuf = NULL;
	}
}

// Address: 0x00026550
// Status: matching
BOOL FileManager::initDmCacheTable(int counter) {
	if (this->dmCacheTableBuffer != NULL) {
		VirtualFree(this->dmCacheTableBuffer, 0, MEM_RELEASE);
		this->dmCacheTableBuffer = NULL;
	}
	this->dmCacheCounter = counter;
	this->dmCacheTableReadState = 0;
	this->dmCacheTableRead = FALSE;
	return TRUE;
}

// Address: 0x000265A0
// Status: matching
void FileManager::freeDmCacheTable_MAYBE(int id) {
	if (this->dmCacheTableBuffer != NULL) {
		VirtualFree(this->dmCacheTableBuffer, 0, MEM_RELEASE);
		this->dmCacheTableBuffer = NULL;
	}
}

// Address: 0x000265D0
// Status: matching
// Quality: stand-in (the reader is a struct viewed through a cast over the manager's member)
BOOL FileManager::initCarObj(UINT id) {
	CarObjectReader * reader = (CarObjectReader *)&this->carObjectList;
	reader->state = 0;
	reader->pending = TRUE;
	reader->id = id;
	return TRUE;
}

// Address: 0x00026600
// Status: matching
// Quality: stand-in (the reader is a struct viewed through a cast over the manager's member)
BOOL FileManager::checkCarObj(UINT id) {
	CarObjectReader * reader = (CarObjectReader *)&this->carObjectList;
	CarObject * obj = reader->list;
	while (obj != NULL) {
		if (obj->id == id) {
			return TRUE;
		}
		obj = obj->next;
	}
	return FALSE;
}

// Address: 0x00026630
// Status: matching
// Quality: stand-in (the reader is a struct viewed through a cast over the manager's member)
// The entries of the car object: y selects the table (0 to 8), z the entry,
// numbered from id * 0x400 (except in table 7).
void * FileManager::getCarObj(UINT id, UINT y, UINT z) {
	CarObjectReader * reader = (CarObjectReader *)&this->carObjectList;
	CarObject * obj = reader->list;
	while (obj != NULL) {
		if (obj->id == id) {
			break;
		}
		obj = obj->next;
	}
	if (obj == NULL) {
		return NULL;
	}
	switch (y) {
	case 0:
		z -= id * 0x400;
		if (z >= obj->bin1Count) return NULL;
		return obj->bin1[z];
	case 1:
		z -= id * 0x400;
		if (z >= obj->textures1Count) return NULL;
		return (void *)obj->textures1[z];
	case 4:
		z -= id * 0x400;
		if (z >= obj->table4Count_MAYBE) return NULL;
		return obj->table4_MAYBE[z];
	case 2:
		z -= id * 0x400;
		if (z >= obj->models1Count) return NULL;
		return obj->models1[z];
	case 3:
		z -= id * 0x400;
		if (z >= obj->models2Count) return NULL;
		return obj->models2[z];
	case 5:
		z -= id * 0x400;
		if (z >= obj->colliderCount) return NULL;
		return obj->colliders[z];
	case 6:
		z -= id * 0x400;
		if (z >= obj->tagCount) return NULL;
		return obj->tags[z];
	case 7:
		if (z >= obj->bin7Count) return NULL;
		return obj->bin7[z];
	case 8:
		z -= id * 0x400;
		if (z >= obj->bin8Count) return NULL;
		return obj->bin8[z];
	}
	return NULL;
}

// Address: 0x00026780
// Status: matching
// Quality: stand-in (the reader is a struct viewed through a cast over the manager's member, and the first entry of each file reached at the raw offset 0x10)
// Reads CarObj<id>.bin and CarObj<id>.dat of the car objects: a state machine
// of one step per call (the state is the member of the reader). Every section
// of the files becomes a table in the car object; the sections of the .dat
// are the textures (ParseTexture) and the models, which take the .bin
// sections 1 and 2 as their +0x60. The sections' loops can resume in the
// middle (states 6, 9, ... ), but each completes in the call that starts it,
// so the locals they would resume with are never read uninitialized.
BOOL FileManager::readCarObj() {
	CarObjectReader & reader = *(CarObjectReader *)&this->carObjectList;
	char binPath[256];
	char datPath[256];
	FileSectionEntry * entry;
	FileSection * section;
	void * data;
	UINT i;
	CarObject * obj;
	switch (reader.state) {
	case 0:
		for (obj = reader.list; obj != NULL; obj = obj->next) {
			if (obj->id == reader.id) {
				reader.state = 0x2C;
				return FALSE;
			}
		}
		reader.cur = (CarObject *)operator new(sizeof(CarObject));
		memset(reader.cur, 0, sizeof(CarObject));
		reader.cur->id = reader.id;
		reader.state = 1;
		break;
	case 1:
		wsprintf(binPath, "D:\\Media\\StgObj\\CarObj%02d.bin", reader.cur->id);
		if (this->BeginReadFromPath(binPath, &reader.file)) {
			reader.state = 2;
			goto binHeld;
		}
		break;
	case 2:
	binHeld:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)reader.file);
			reader.entry = (FileSectionEntry *)((BYTE *)reader.file + 0x10);
			reader.state = 4;
		}
		break;
	case 4:
		reader.state = 5;
	case 5:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->bin1 = (void **)operator new(section->count * 4);
		reader.state = 6;
	case 6:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->bin1[i] = (void *)entry->offset;
				} else {
					reader.cur->bin1[i] = NULL;
				}
				reader.cur->bin1Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 7;
		break;
	case 7:
		reader.state = 8;
	case 8:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->bin2 = (void **)operator new(section->count * 4);
		reader.state = 9;
	case 9:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->bin2[i] = (void *)entry->offset;
				} else {
					reader.cur->bin2[i] = NULL;
				}
				reader.cur->bin2Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0xA;
		break;
	case 0xA:
		reader.state = 0xB;
	case 0xB:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->bin3 = (void **)operator new(section->count * 4);
		reader.state = 0xC;
	case 0xC:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->bin3[i] = (void *)entry->offset;
				} else {
					reader.cur->bin3[i] = NULL;
				}
				reader.cur->bin3Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x10;
		break;
	case 0x10:
		reader.state = 0x11;
	case 0x11:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;
		entry = &section->first;
		reader.cur->colliders = (RelocNode **)operator new(section->count * 4);
		reader.state = 0x12;
	case 0x12:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->colliders[i] = (RelocNode *)entry->offset;
					g_collisionManager.RelocateTree(reader.cur->colliders[i], (int)reader.cur->colliders[i]);
				} else {
					reader.cur->colliders[i] = NULL;
				}
				reader.cur->colliderCount++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x13;
		break;
	case 0x13:
		reader.state = 0x14;
	case 0x14:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->tags = (TagData **)operator new(section->count * 4);
		reader.state = 0x15;
	case 0x15:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->tags[i] = (TagData *)entry->offset;
					RelocateTagRecord(reader.cur->tags[i]);
				} else {
					reader.cur->tags[i] = NULL;
				}
				reader.cur->tagCount++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x16;
		break;
	case 0x16:
		reader.state = 0x17;
	case 0x17:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->bin7 = (void **)operator new(section->count * 4);
		reader.state = 0x18;
	case 0x18:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->bin7[i] = (void *)entry->offset;
				} else {
					reader.cur->bin7[i] = NULL;
				}
				reader.cur->bin7Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x19;
		break;
	case 0x19:
		reader.state = 0x1A;
	case 0x1A:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->bin8 = (void **)operator new(section->count * 4);
		reader.state = 0x1B;
	case 0x1B:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->bin8[i] = (void *)entry->offset;
				} else {
					reader.cur->bin8[i] = NULL;
				}
				reader.cur->bin8Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 3;
		break;
	case 3:
		reader.cur->dat = reader.file;
		reader.file = NULL;
		reader.state = 0x1C;
	case 0x1C:
		wsprintf(datPath, "D:\\Media\\StgObj\\CarObj%02d.dat", reader.cur->id);
		if (this->BeginReadFromPath(datPath, &reader.file)) {
			reader.state = 0x1D;
			goto datHeld;
		}
		break;
	case 0x1D:
	datHeld:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)reader.file);
			reader.entry = (FileSectionEntry *)((BYTE *)reader.file + 0x10);
			reader.state = 0x1F;
		}
		break;
	case 0x1F:
		reader.state = 0x20;
	case 0x20:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;
		entry = &section->first;
		reader.cur->textures1 = (DWORD *)operator new(section->count * 4);
		reader.state = 0x21;
	case 0x21:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);
				} else {
					reader.cur->textures1[i] = 0;
				}
				reader.cur->textures1Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x22;
		break;
	case 0x22:
		reader.state = 0x23;
	case 0x23:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;
		entry = &section->first;
		reader.cur->textures2 = (DWORD *)operator new(section->count * 4);
		reader.state = 0x24;
	case 0x24:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->textures2[i] = g_textureSlots.ParseTexture((void *)entry->offset);
				} else {
					reader.cur->textures2[i] = 0;
				}
				reader.cur->textures2Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x25;
		break;
	case 0x25:
		reader.state = 0x26;
	case 0x26:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;
		entry = &section->first;
		reader.cur->models1 = (Progress **)operator new(section->count * 4);
		reader.state = 0x27;
	case 0x27:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					data = (BYTE *)entry->offset + 0x10;
					RelocateModels((void *)entry->offset, data);
					reader.cur->models1[i] = new Progress;
					reader.cur->models1[i]->flags &= ~2;
					reader.cur->models1[i]->flags |= 2;
					reader.cur->models1[i]->shaderIndex = 2;
					reader.cur->models1[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
					reader.cur->models1[i]->stage1Key = reader.cur->textures1[0];
					reader.cur->models1[i]->drawMode = 2;
					reader.cur->models1[i]->partTextures = (UINT *)reader.cur->bin2[i];
				} else {
					reader.cur->models1[i] = NULL;
				}
				reader.cur->models1Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x28;
		break;
	case 0x28:
		reader.state = 0x29;
	case 0x29:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;
		entry = &section->first;
		reader.cur->models2 = (Progress **)operator new(section->count * 4);
		reader.state = 0x2A;
	case 0x2A:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					data = (BYTE *)entry->offset + 0x10;
					RelocateModels((void *)entry->offset, data);
					reader.cur->models2[i] = new Progress;
					reader.cur->models2[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
					reader.cur->models2[i]->drawMode = 2;
					reader.cur->models2[i]->partTextures = (UINT *)reader.cur->bin3[i];
				} else {
					reader.cur->models2[i] = NULL;
				}
				reader.cur->models2Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x2B;
		break;
	case 0x2B:
		reader.cur->ptrToNextOfPrev = reader.tail;
		*reader.tail = reader.cur;
		reader.tail = &reader.cur->next;
		reader.cur = NULL;
		virtualFree(reader.file);
		reader.file = NULL;
		reader.state = 0x2C;
		break;
	case 0x2C:
		reader.pending = FALSE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x000273C0
// Status: matching
// Quality: stand-in (the reader is a struct viewed through a cast over the manager's member)
// Frees the car object being read (and the file buffer of the read) and then the one
// with the id from the list: the tables in the reverse order of the reader, the models
// by their deleting destructor, the textures by their handles. The search of the list
// has no step in the original (it loops forever unless the car object is the first).
void FileManager::freeCarObj(UINT id) {
	CarObjectReader & reader = *(CarObjectReader *)&this->carObjectList;
	UINT i;
	CarObject * obj;
	if (reader.cur != NULL) {
		if (reader.cur->bin8 != NULL) {
			operator delete(reader.cur->bin8);
			reader.cur->bin8 = NULL;
		}
		if (reader.cur->bin7 != NULL) {
			operator delete(reader.cur->bin7);
			reader.cur->bin7 = NULL;
		}
		if (reader.cur->tags != NULL) {
			operator delete(reader.cur->tags);
			reader.cur->tags = NULL;
		}
		if (reader.cur->colliders != NULL) {
			operator delete(reader.cur->colliders);
			reader.cur->colliders = NULL;
		}
		if (reader.cur->models2 != NULL) {
			for (i = 0; i < reader.cur->models2Count; i++) {
				if (reader.cur->models2[i] != NULL) {
					delete reader.cur->models2[i];
				}
			}
			operator delete(reader.cur->models2);
			reader.cur->models2 = NULL;
		}
		if (reader.cur->models1 != NULL) {
			for (i = 0; i < reader.cur->models1Count; i++) {
				if (reader.cur->models1[i] != NULL) {
					delete reader.cur->models1[i];
				}
			}
			operator delete(reader.cur->models1);
			reader.cur->models1 = NULL;
		}
		if (reader.cur->table4_MAYBE != NULL) {
			operator delete(reader.cur->table4_MAYBE);
			reader.cur->table4_MAYBE = NULL;
		}
		if (reader.cur->bin3 != NULL) {
			operator delete(reader.cur->bin3);
			reader.cur->bin3 = NULL;
		}
		if (reader.cur->bin2 != NULL) {
			operator delete(reader.cur->bin2);
			reader.cur->bin2 = NULL;
		}
		if (reader.cur->textures2 != NULL) {
			for (i = 0; i < reader.cur->textures2Count; i++) {
				g_textureSlots.ReleaseTexture(reader.cur->textures2[i]);
			}
			operator delete(reader.cur->textures2);
			reader.cur->textures2 = NULL;
		}
		if (reader.cur->textures1 != NULL) {
			for (i = 0; i < reader.cur->textures1Count; i++) {
				g_textureSlots.ReleaseTexture(reader.cur->textures1[i]);
			}
			operator delete(reader.cur->textures1);
			reader.cur->textures1 = NULL;
		}
		if (reader.cur->bin1 != NULL) {
			operator delete(reader.cur->bin1);
			reader.cur->bin1 = NULL;
		}
		if (reader.cur->dat != NULL) {
			VirtualFree(reader.cur->dat, 0, MEM_RELEASE);
			reader.cur->dat = NULL;
		}
		operator delete(reader.cur);
		reader.cur = NULL;
		if (reader.file != NULL) {
			VirtualFree(reader.file, 0, MEM_RELEASE);
			reader.file = NULL;
		}
	}
	obj = reader.list;
	if (obj != NULL) {
		while (obj->id != id) {
		}
		if (obj->bin8 != NULL) {
			operator delete(obj->bin8);
			obj->bin8 = NULL;
		}
		if (obj->bin7 != NULL) {
			operator delete(obj->bin7);
			obj->bin7 = NULL;
		}
		if (obj->tags != NULL) {
			operator delete(obj->tags);
			obj->tags = NULL;
		}
		if (obj->colliders != NULL) {
			operator delete(obj->colliders);
			obj->colliders = NULL;
		}
		if (obj->models2 != NULL) {
			for (i = 0; i < obj->models2Count; i++) {
				if (obj->models2[i] != NULL) {
					delete obj->models2[i];
				}
			}
			operator delete(obj->models2);
			obj->models2 = NULL;
		}
		if (obj->models1 != NULL) {
			for (i = 0; i < obj->models1Count; i++) {
				if (obj->models1[i] != NULL) {
					delete obj->models1[i];
				}
			}
			operator delete(obj->models1);
			obj->models1 = NULL;
		}
		if (obj->table4_MAYBE != NULL) {
			operator delete(obj->table4_MAYBE);
			obj->table4_MAYBE = NULL;
		}
		if (obj->bin3 != NULL) {
			operator delete(obj->bin3);
			obj->bin3 = NULL;
		}
		if (obj->bin2 != NULL) {
			operator delete(obj->bin2);
			obj->bin2 = NULL;
		}
		if (obj->textures2 != NULL) {
			for (i = 0; i < obj->textures2Count; i++) {
				g_textureSlots.ReleaseTexture(obj->textures2[i]);
			}
			operator delete(obj->textures2);
			obj->textures2 = NULL;
		}
		if (obj->textures1 != NULL) {
			for (i = 0; i < obj->textures1Count; i++) {
				g_textureSlots.ReleaseTexture(obj->textures1[i]);
			}
			operator delete(obj->textures1);
			obj->textures1 = NULL;
		}
		if (obj->bin1 != NULL) {
			operator delete(obj->bin1);
			obj->bin1 = NULL;
		}
		if (obj->dat != NULL) {
			VirtualFree(obj->dat, 0, MEM_RELEASE);
			obj->dat = NULL;
		}
		*obj->ptrToNextOfPrev = obj->next;
		if (obj->next != NULL) {
			obj->next->ptrToNextOfPrev = obj->ptrToNextOfPrev;
		} else {
			reader.tail = obj->ptrToNextOfPrev;
		}
		operator delete(obj);
	}
}

#define ENDING (*(EndingReader *)&this->endingSlots_MAYBE)

// Address: 0x00027860
// Status: matching
// Quality: stand-in (the ending reader is a struct viewed through a cast over the manager's member)
BOOL FileManager::initEnding(UINT id) {
	ENDING.state = 0;
	for (UINT i = 0; i < 5; i++) {
		ENDING.textures[i] = 0;
	}
	ENDING.read = FALSE;
	return TRUE;
}

// Address: 0x000278A0
// Status: matching
// Quality: stand-in (the ending reader is a struct viewed through a cast over the manager's member)
BOOL FileManager::checkEnding(UINT id) {
	return ENDING.read;
}

// Address: 0x000278B0
// Status: matching
// Quality: stand-in (the ending reader is a struct viewed through a cast over the manager's member)
// y selects what is returned: the pointer to the texture file (0), the header
// of playdemo01.dat (1) or a texture handle (2, entry z).
void * FileManager::getEnding(UINT id, UINT y, UINT z) {
	if (ENDING.read != 0) {
		switch (y) {
		case 0:
			return &ENDING.texFile;
		case 1:
			return &ENDING.count;
		case 2:
			return (void *)ENDING.textures[z];
		}
	}
	return NULL;
}

// Address: 0x000278F0
// Status: matching
// Quality: stand-in (the ending reader is a struct viewed through a cast over the manager's member)
// Makes the texture handles of tex_xxx.dat: one for each entry that has data.
void FileManager::MakeTexHandles(void * file) {
	FileSection * section = (FileSection *)file;
	UINT i = 0;
	FileSectionEntry * entry = &section->first;
	if (section->count > 0) {
		DWORD * out = ENDING.textures;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				*out = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
			}
			i++;
			out++;
		} while (i < section->count);
	}
}

// Address: 0x00027950
// Status: matching
// Quality: stand-in (the ending reader is a struct viewed through a cast over the manager's member)
// Keeps the header of playdemo01.dat and relocates the pointers of its entries
// (offsets from the start of the file).
void FileManager::KeepPlayDemo(void * file) {
	EndingFile * demo = (EndingFile *)file;
	ENDING.count = demo->count;
	ENDING.chapterAndMission = demo->chapterAndMission;
	ENDING.charIds[0] = demo->charIds[0];
	ENDING.charIds[1] = demo->charIds[1];
	ENDING.charIds[2] = demo->charIds[2];
	ENDING.charIds[3] = demo->charIds[3];
	ENDING.entries = demo->entries;
	for (UINT i = 0; i < ENDING.count; i++) {
		for (UINT k = 0; k < 4; k++) {
			if (ENDING.entries[i].players[k] != NULL) {
				ENDING.entries[i].players[k] = (EndingPlayer *)((BYTE *)ENDING.entries[i].players[k] + (UINT)demo);
				ENDING.entries[i].players[k]->trailer = &ENDING.entries[i].players[k]->trailerStart;
			}
		}
		if (ENDING.entries[i].cameras != NULL) {
			ENDING.entries[i].cameras = (EndingCamera *)((BYTE *)ENDING.entries[i].cameras + (UINT)demo);
			for (UINT t = 0; t < ENDING.entries[i].cameraCount; t++) {
				if (ENDING.entries[i].cameras[t].keys != NULL) {
					ENDING.entries[i].cameras[t].keys = (BYTE *)ENDING.entries[i].cameras[t].keys + (UINT)demo;
					RelocateCameraMotion(ENDING.entries[i].cameras[t].keys);
				}
			}
		}
	}
}

// Address: 0x00027B00
// Status: matching
// Quality: stand-in (gotos from the state switch into the arms of the nested tests below it)
// Reads the ending files: playdemo01.dat, then the texture file of the
// language. The language switch has no default: the path is then unset.
BOOL FileManager::readEnding() {
	char path[256];
	switch (ENDING.state) {
	case 0:
		wsprintf(path, "A:\\Media\\Ending\\playdemo01.dat");
		if (!this->BeginReadFromPath(path, &ENDING.file)) {
			return FALSE;
		}
		ENDING.state = 1;
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->KeepPlayDemo(ENDING.file);
		ENDING.state = 2;
	case 2:
		break;
	case 3:
		goto texHeld;
	case 4:
		goto done;
	default:
		return FALSE;
	}
	switch (g_Language.Get()) {
	case eLANGUAGE_JA:
		wsprintf(path, "A:\\Media\\Ending\\tex_Jpn.dat");
		break;
	case eLANGUAGE_EN:
		wsprintf(path, "A:\\Media\\Ending\\tex_Eng.dat");
		break;
	case eLANGUAGE_FR:
		wsprintf(path, "A:\\Media\\Ending\\tex_Frn.dat");
		break;
	case eLANGUAGE_DE:
		wsprintf(path, "A:\\Media\\Ending\\tex_Ger.dat");
		break;
	case eLANGUAGE_ES:
		wsprintf(path, "A:\\Media\\Ending\\tex_Spa.dat");
		break;
	}
	if (this->BeginReadFromPath(path, &ENDING.texFile)) {
		ENDING.state = 3;
	texHeld:
		if (this->CacheHeldFile()) {
			this->MakeTexHandles(ENDING.texFile);
			VirtualFree(ENDING.texFile, 0, MEM_RELEASE);
			ENDING.state = 4;
		done:
			ENDING.read = TRUE;
			return TRUE;
		}
	}
	return FALSE;
}

// The enemy records: the FileManager table at 0x278 (24 of 0x30 bytes), laid out like the
// people records

// Address: 0x00027C70
// Status: matching
// Quality: stand-in (the ending reader is a struct viewed through a cast over the manager's member)
// Frees the ending files.
void FileManager::freeEnding(UINT id) {
	if (ENDING.file != NULL) {
		VirtualFree(ENDING.file, 0, MEM_RELEASE);
		ENDING.file = NULL;
	}
	for (UINT i = 0; i < 5; i++) {
		if (ENDING.textures[i] != 0) {
			g_textureSlots.ReleaseTexture(ENDING.textures[i]);
			ENDING.textures[i] = 0;
		}
	}
	ENDING.read = FALSE;
}

extern Language g_Language;

extern CDrawFactory * g_drawFactory;
