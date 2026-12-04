/* JSRF Decompilation: JSRF/Files/FontGarageFiles.cpp
The mark font, garage and default mark files of FileManager. The font path table is this object's data:
the image has its string right behind EventFiles's event paths and ahead of the garage paths, where an
object's own data comes out.
*/
#include <string.h>
#include "FileTypeReaders.hpp"
#include "../Event/ActSequence.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Sound/TrtSoundXbox.hpp"

void RelocateSection(FileSection * file);
#define FONT_READER (*(FontReader *)&this->readerArea[0])
#define GARAGE_READER (*(GarageReader *)&this->garageList)

// Address: 0x001EDE3C
char * g_fontFileNames[1] = {
	"D:\\Media\\Font\\jetfont.dat"
};

// Address: 0x0002BFB0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
BOOL FileManager::initMarkFontOrDefault(UINT id) {
	if (FONT_READER.loaded != FALSE) {
		FONT_READER.freshLoad_MAYBE = 0;
		FONT_READER.state = 6;
	} else {
		FONT_READER.state = 0;
		FONT_READER.soundLoaded = FALSE;
		FONT_READER.freshLoad_MAYBE = 1;
	}
	return TRUE;
}

// Address: 0x0002BFF0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address, and an inner test whose two arms return the same value, kept for the branch form)
// Whether the Mark fonts are loaded. The inner test of id (the bound of getMarkFontOrDefault) has two
// identical arms: VC7 drops it only when it merges the identical returns, after the point
// where a plain `if (loaded) return TRUE; return FALSE;` (every spelling) becomes setne, so it
// is what keeps the original's test/je and two return blocks.
BOOL FileManager::checkMarkFontOrDefault(UINT id) {
	if (FONT_READER.loaded) {
		if (id < 6) {
			return TRUE;
		}
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0002C010
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
DWORD FileManager::getMarkFontOrDefault(UINT id, UINT y, UINT z) {
	if (FONT_READER.loaded && id < 6) return FONT_READER.textures[id];
	return 0;
}

// Address: 0x0002C040
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
// Reads six font textures, then sound bank 8. State 1 falls into state 2 only
// after BeginReadFromPath succeeds, as in the neighbouring readPeople FONT_READER.
BOOL FileManager::readMarkFontOrDefault() {
	switch (FONT_READER.state) {
	case 0:
		FONT_READER.index = 0;
		FONT_READER.state = 1;
	case 1:
		if (!this->BeginReadFromPath(g_fontFileNames[FONT_READER.index], &FONT_READER.file)) break;
		FONT_READER.state = 2;
	case 2:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)FONT_READER.file);
			FileSectionEntry * entry = &((FileSection *)FONT_READER.file)->first;
			DWORD * out = FONT_READER.textures;
			for (int n = 6; n != 0; n--) {
				*out = g_textureSlots.ParseTexture((void *)entry->offset);
				entry = (FileSectionEntry *)entry->next;
				out++;
			}
			VirtualFree(FONT_READER.file, 0, MEM_RELEASE);
			FONT_READER.file = NULL;
			FONT_READER.index++;
			FONT_READER.state = 3;
		}
		break;
	case 3:
		FONT_READER.state = 4;
	case 4:
		if (this->BeginReadFromPath(makeSoundEffectFilepath(8), &FONT_READER.file)) {
			FONT_READER.state = 5;
			return FALSE;
		}
		break;
	case 5:
		if (this->CacheHeldFile()) {
			AddWavInfo(8, FONT_READER.file);
			virtualFree(FONT_READER.file);
			FONT_READER.state = 6;
			FONT_READER.file = NULL;
			FONT_READER.soundLoaded = TRUE;
			return FALSE;
		}
		break;
	case 6:
		FONT_READER.loaded = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0002C1D0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
// Based on the matched ending-texture cleanup at 0x27C70.
void FileManager::freeMarkFontOrDefault(UINT id) {
	if (FONT_READER.file != NULL) {
		VirtualFree(FONT_READER.file, 0, MEM_RELEASE);
		FONT_READER.file = NULL;
		if (FONT_READER.soundLoaded) {
			ReleaseWavInfo(eSFXFILE_SYS);
			FONT_READER.soundLoaded = FALSE;
		}
	}
	if (FONT_READER.loaded) {
		DWORD * texture = FONT_READER.textures;
		for (int n = 6; n != 0; n--) {
			if (*texture != 0) g_textureSlots.ReleaseTexture(*texture);
			texture++;
		}
		FONT_READER.loaded = FALSE;
		ReleaseWavInfo(eSFXFILE_SYS);
	}
}

// Address: 0x0002C270
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
BOOL FileManager::initGarage(UINT id) {
	GARAGE_READER.state = 0;
	GARAGE_READER.ready = TRUE;
	GARAGE_READER.id = id;
	return TRUE;
}

// Address: 0x0002C2A0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
BOOL FileManager::checkGarage(UINT id) {
	GarageRecord * obj = GARAGE_READER.list;
	if (GARAGE_READER.ready == FALSE) {
		for (; obj != NULL; obj = obj->next) {
			if (obj->id == id) return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0002C2D0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
void * FileManager::getGarage(UINT id, UINT y, UINT z) {
	for (GarageRecord * obj = GARAGE_READER.list; obj != NULL; obj = obj->next) {
		if (obj->id == id) {
			switch (y) {
			case 0: return (void *)obj->textures1[z];
			case 1: return (void *)obj->textures2[z];
			case 2: return obj->models[z];
			case 3: return obj->animations[z];
			case 4: return obj->extras_MAYBE[z];
			}
		}
	}
	return NULL;
}

// Address: 0x0002C360
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address, one-case switches on i and on the id where an if is meant, and the first entry of each file reached at the raw offset 0x10)
// The order of the section and entry assignments in the states that start a section
// decides which of the two (uninitialized on direct entry, sharing the home [esp+0x10])
// gets which register: entry first except in states 20 and 23, as in readCarObj. The
// model 0xD test is a one-case switch on i so that i is not folded to 13.
// Garage .bin holds the three data tables, .dat holds two texture sections and
// the models. The section-processing states complete in the call that sets
// their locals; entering one of those states directly would use uninitialized
// locals in the original too.
BOOL FileManager::readGarage() {
	GarageReader & reader = GARAGE_READER;
	char binPath[256];
	char datPath[256];
	FileSection * section;
	FileSectionEntry * entry;
	void * data;
	UINT i;
	eLANGUAGE language;
	GarageRecord * obj;
	switch (reader.state) {
	case 0:
		for (obj = reader.list; obj != NULL; obj = obj->next) {
			if (obj->id == reader.id) {
				reader.state = 0x1F;
				return FALSE;
			}
		}
		reader.cur = (GarageRecord *)operator new(sizeof(GarageRecord));
		memset(reader.cur, 0, sizeof(GarageRecord));
		reader.cur->id = reader.id;
		reader.state = 1;
		break;
	case 1:
		language = g_Language.Get();
		wsprintf(binPath, "D:\\Media\\Garage\\Garage%1d%1d.bin", language, reader.cur->id);
		if (this->BeginReadFromPath(binPath, &reader.file)) reader.state = 2;
		break;
	case 2:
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
		reader.cur->modelData = (void **)operator new(section->count * 4);
		reader.state = 6;
	case 6:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->modelData[i] = (void *)entry->offset;
				} else {
					reader.cur->modelData[i] = NULL;
				}
				reader.cur->modelDataCount++;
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
		reader.cur->animations = (void **)operator new(section->count * 4);
		reader.state = 9;
	case 9:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->animations[i] = (void *)entry->offset;
					RelocateEntries(reader.cur->animations[i]);
				} else {
					reader.cur->animations[i] = NULL;
				}
				reader.cur->animationCount++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 10;
		break;
	case 10:
		reader.state = 11;
	case 11:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->extras_MAYBE = (void **)operator new(section->count * 4);
		reader.state = 12;
	case 12:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					reader.cur->extras_MAYBE[i] = (void *)entry->offset;
				} else {
					reader.cur->extras_MAYBE[i] = NULL;
				}
				reader.cur->extraCount_MAYBE++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 3;
		break;
	case 3:
		reader.cur->file = reader.file;
		reader.file = NULL;
		reader.state = 0xD;
		break;
	case 0xD:
		language = g_Language.Get();
		wsprintf(datPath, "D:\\Media\\Garage\\Garage%1d%1d.dat", language, reader.cur->id);
		if (this->BeginReadFromPath(datPath, &reader.file)) reader.state = 0xE;
		break;
	case 0xE:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)reader.file);
			reader.entry = (FileSectionEntry *)((BYTE *)reader.file + 0x10);
			reader.state = 0x10;
		}
		break;
	case 16:
		reader.state = 17;
	case 17:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		entry = &reader.section->first;
		section = reader.section;
		reader.cur->textures1 = (DWORD *)operator new(section->count * 4);
		reader.state = 18;
	case 18:
		i = 0;
		if (section->count > 0) {
			do {
				reader.cur->textures1[i] = g_textureSlots.ParseTexture((void *)entry->offset);
				reader.cur->textures1Count++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 19;
		break;
	case 19:
		reader.state = 20;
	case 20:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;
		entry = &section->first;
		reader.cur->textures2 = (DWORD *)operator new(section->count * 4);
		reader.state = 21;
	case 21:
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
		reader.state = 22;
		break;
	case 0x16:
		reader.state = 0x17;
	case 0x17:
		reader.section = (FileSection *)reader.entry->offset;
		reader.entry = (FileSectionEntry *)reader.entry->next;
		RelocateSection(reader.section);
		section = reader.section;
		entry = &section->first;
		reader.cur->models = (Progress **)operator new(section->count * 4);
		reader.state = 0x18;
	case 0x18:
		i = 0;
		if (section->count > 0) {
			do {
				if (entry->size != 0) {
					data = (BYTE *)entry->offset + 0x10;
					RelocateModels((void *)entry->offset, data);
					reader.cur->models[i] = new Progress;
					switch (reader.cur->id) {
					case 1:
						switch (i) {
						case 3: case 4: case 5: case 6: case 8: case 9:
							reader.cur->models[i]->flags &= ~0x40;
							reader.cur->models[i]->flags |= 0x40;
						}
						break;
					case 0:
						switch (i) {
						case 0x13: case 0x15: case 0x17: case 0x19:
						case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x3C:
						case 0x44: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49:
						case 0x4C: case 0x4D: case 0x50: case 0x51:
							reader.cur->models[i]->flags &= ~0x40;
							reader.cur->models[i]->flags |= 0x40;
						}
						break;
					}
					reader.cur->models[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
					reader.cur->models[i]->partTextures = (UINT *)reader.cur->modelData[i];
					if (reader.cur->id == 0) {
						switch (i) {
						case 0xD:
							reader.cur->models[i]->stage1Key = reader.cur->textures2[0];
							reader.cur->models[i]->drawMode = 2;
						}
					}
					reader.cur->models[i]->flags &= ~1;
					reader.cur->models[i]->flags &= ~8;
				} else {
					reader.cur->models[i] = NULL;
				}
				reader.cur->modelCount++;
				entry = (FileSectionEntry *)entry->next;
				i++;
			} while (i < section->count);
		}
		reader.state = 0x1E;
		break;
	case 0x1E:
		reader.state = reader.cur->id != 0 ? 0x19 : 0x1F;
		reader.cur->ptrToNextOfPrev = reader.tail;
		*reader.tail = reader.cur;
		reader.tail = &reader.cur->next;
		reader.cur = NULL;
		virtualFree(reader.file);
		reader.file = NULL;
		break;
	case 0x19:
		reader.state = 0x1A;
	case 0x1A:
		if (this->BeginReadFromPath(makeSoundEffectFilepath(0x38), &reader.file)) reader.state = 0x1B;
		break;
	case 0x1B:
		if (this->CacheHeldFile()) {
			AddWavInfo(0x38, reader.file);
			virtualFree(reader.file);
			FONT_READER.soundLoaded = TRUE;
			reader.state = 0x1F;
		}
		break;
	case 0x1F:
		reader.ready = FALSE;
		return TRUE;
	}
	return FALSE;
}
// Address: 0x0002CC90
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over a member's address)
// Frees the pending garage, then unlinks and frees the requested resident garage.
void FileManager::freeGarage(UINT id) {
	GarageReader & reader = *(GarageReader *)&this->garageList;
	UINT i;
	GarageRecord * obj;
	if (reader.cur != NULL) {
		if (reader.cur->extras_MAYBE != NULL) {
			operator delete(reader.cur->extras_MAYBE);
			reader.cur->extras_MAYBE = NULL;
		}
		if (reader.cur->animations != NULL) {
			operator delete(reader.cur->animations);
			reader.cur->animations = NULL;
		}
		if (reader.cur->modelData != NULL) {
			operator delete(reader.cur->modelData);
			reader.cur->modelData = NULL;
		}
		if (reader.cur->models != NULL) {
			for (i = 0; i < reader.cur->modelCount; i++) {
				if (reader.cur->models[i] != NULL) {
					delete reader.cur->models[i];
				}
			}
			operator delete(reader.cur->models);
			reader.cur->models = NULL;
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
		if (reader.cur->file != NULL) {
			VirtualFree(reader.cur->file, 0, MEM_RELEASE);
			reader.cur->file = NULL;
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
		while (obj != NULL && obj->id != id) obj = obj->next;
		if (obj == NULL) return;
		if (obj->extras_MAYBE != NULL) {
			operator delete(obj->extras_MAYBE);
			obj->extras_MAYBE = NULL;
		}
		if (obj->animations != NULL) {
			operator delete(obj->animations);
			obj->animations = NULL;
		}
		if (obj->modelData != NULL) {
			operator delete(obj->modelData);
			obj->modelData = NULL;
		}
		if (obj->models != NULL) {
			for (i = 0; i < obj->modelCount; i++) {
				if (obj->models[i] != NULL) {
					delete obj->models[i];
				}
			}
			operator delete(obj->models);
			obj->models = NULL;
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
		if (obj->file != NULL) {
			VirtualFree(obj->file, 0, MEM_RELEASE);
			obj->file = NULL;
		}
		if (obj->id == 1) ReleaseWavInfo(eSFXFILE_SE_GRG);
		*obj->ptrToNextOfPrev = obj->next;
		if (obj->next != NULL) {
			obj->next->ptrToNextOfPrev = obj->ptrToNextOfPrev;
		} else {
			reader.tail = obj->ptrToNextOfPrev;
		}
		operator delete(obj);
	}
}
