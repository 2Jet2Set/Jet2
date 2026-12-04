/* JSRF Decompilation: JSRF/Files/PeopleFiles.cpp
The object after FileManager: the order the compiler emits FileManager in ends there.
*/

#include <string.h>
#include "FileManager.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Sound/TrtSoundXbox.hpp"

extern char * g_peopleFileNames[2]; // the People file names, indexed by id
// Layout: stand-in (fourteen declarations of FileManager.cpp's data and FormatGraffitiName that nothing in this file uses)
extern char * g_markDefaultFileNames[4]; // the format strings of readMarkDefault (pointers to the paths)
extern DWORD playerTagIDsPerChapter[11][4][5];
extern void * g_customTagFileBuf;
extern unsigned short g_graffitiSaveName[16];
extern char * g_combinedImageFileNames[4];
extern char * g_chapterPressFileNames[11];
extern char * g_chapterPressAltFileNames_MAYBE[11];
extern UINT g_defaultTagIds[4][5];
extern char * g_MarkPressTextFilenames[150];
extern char * g_tagTextureFileNames[4];
extern char * g_tagSaveFileName;
extern UINT g_tagFileLayouts[5][4];
extern UINT g_tagDwordCounts[5];
extern UINT g_tagRects[5][4];
void FormatGraffitiName(int index);

// Address: 0x00030D00
// Status: matching
BOOL FileManager::initPeople(UINT id) {
	this->peopleId = 0;
	this->peopleState = 0;
	return TRUE;
}

// Address: 0x00030D20
// Status: matching
BOOL FileManager::checkPeople(UINT id) {
	return this->peopleRecords[id].present;
}

// Address: 0x00030D40
// Status: matching
void * FileManager::getPeople(UINT id, UINT y, UINT z) {
	if (this->peopleRecords[id].present != 0) {
		return &this->peopleRecords[id];
	}
	return NULL;
}

// Address: 0x00030D70
// Status: matching
// Quality: stand-in (the section taken as an entry pointer, copied and stepped over its own header, and the counter zeroed in two of the three cases)
// Source forms the bytes depend on: the section is reached as an entry pointer and
// stepped over its 16-byte header with e++ (the original computes file + offset once
// and copies it before the step); j is set to 0 inside cases 2 and 1 rather than at
// the top of the loop, which lets VC7 keep the zero in ebp for case 0 as well.
// Relocates the .bin of the People record in use: three sections, each a
// table of pointers to the contents of its entries (the second and the third
// are relocated with RelocateEntries). The cases are in descending order in the
// original code.
void FileManager::RelocatePeopleBin(FileSection * file) {
	PeopleRecord * rec = &this->peopleRecords[this->peopleId];
	FileSectionEntry * entry = &file->first;
	UINT i = 0;
	UINT j = 0;
	FileSection * section;
	FileSectionEntry * e;
	if (file->count > 0) {
		do {
			e = (FileSectionEntry *)((BYTE *)file + entry->offset);
			entry = (FileSectionEntry *)((BYTE *)file + entry->next);
			section = (FileSection *)e;
			e++;
			switch (i) {
			case 2:
				rec->extraCount_MAYBE = section->count;
				if (rec->extraCount_MAYBE > 0) {
					rec->extras_MAYBE = (void **)operator new(rec->extraCount_MAYBE * 4);
					j = 0;
					if (rec->extraCount_MAYBE > 0) {
						do {
							if (e->size > 0) {
								rec->extras_MAYBE[j] = (BYTE *)section + e->offset;
								RelocateEntries(rec->extras_MAYBE[j]);
							} else {
								rec->extras_MAYBE[j] = NULL;
							}
							e = (FileSectionEntry *)((BYTE *)section + e->next);
							j++;
						} while (j < rec->extraCount_MAYBE);
					}
				} else {
					rec->extras_MAYBE = NULL;
				}
				break;
			case 1:
				rec->animationCount = section->count;
				if (rec->animationCount > 0) {
					rec->animations = (void **)operator new(rec->animationCount * 4);
					j = 0;
					if (rec->animationCount > 0) {
						do {
							if (e->size > 0) {
								rec->animations[j] = (BYTE *)section + e->offset;
								RelocateEntries(rec->animations[j]);
							} else {
								rec->animations[j] = NULL;
							}
							e = (FileSectionEntry *)((BYTE *)section + e->next);
							j++;
						} while (j < rec->animationCount);
					}
				} else {
					rec->animations = NULL;
				}
				break;
			case 0:
				rec->modelDataCount = section->count;
				if (rec->modelDataCount > 0) {
					rec->modelData = (UINT **)operator new(rec->modelDataCount * 4);
					UINT k = 0;
					if (rec->modelDataCount > 0) {
						do {
							if (e->size > 0) {
								rec->modelData[k] = (UINT *)((BYTE *)section + e->offset);
							} else {
								rec->modelData[k] = NULL;
							}
							e = (FileSectionEntry *)((BYTE *)section + e->next);
							k++;
						} while (k < rec->modelDataCount);
					}
				} else {
					rec->modelData = NULL;
				}
				break;
			}
			i++;
		} while (i < file->count);
	}
}

// Address: 0x00030F20
// Status: matching
// Quality: stand-in (the new model's flags read through a volatile cast, to keep the read ahead of the test of j)
// Builds the textures (first section) and the models (second section) of the
// People record in use from its .dat. The model 0x27 has no draw setup of its
// own (VC7 turns models[j] into models[0x27] in that arm).
// Each section is reached as an entry pointer stepped over its 16-byte header
// (e = file + offset; section = e; e++), as in RelocatePeopleBin: this gives the
// original frame and the section slots.
// The record index read into a local (id) renumbers VC7's temporaries so that
// the sub-section address is formed as [offset + section] (docs/compiler.md
// section 7, the count of earlier copies); with `&this->peopleRecords[this->peopleId]`
// it comes out [section + offset]. The data pointer is written out from section
// and offset again rather than as &sub->first: VC7 then shares the sum and forms
// it with lea (`mov ecx, [ebp]; lea eax, [ecx+ebx]`), as in BuildModelProgress; from
// sub it adds in place and the scratch registers after `new` rotate.
// The flags of the new model are read before the 0x27 test and cleared in a
// register in the other arm (`mov eax, [ecx+0x24]; je; and eax, ~2; mov [ecx+0x24],
// eax`). VC7 sinks every plain read into the branch, so the read is volatile, as in
// ParsePlayerDat.
void FileManager::BuildPeople(FileSection * file) {
	UINT id = this->peopleId;
	PeopleRecord * rec = &this->peopleRecords[id];
	FileSectionEntry * entry = (FileSectionEntry *)((BYTE *)file + file->first.next);
	{
		FileSectionEntry * e = (FileSectionEntry *)((BYTE *)file + file->first.offset);
		FileSection * section = (FileSection *)e;
		e++;
		rec->textureCount = section->count;
		if (rec->textureCount > 0) {
			rec->textureKeys = (DWORD *)operator new(rec->textureCount * 4);
			for (UINT j = 0; j < rec->textureCount; j++) {
				if (e->size > 0) {
					rec->textureKeys[j] = g_textureSlots.ParseTexture((BYTE *)section + e->offset);
				} else {
					rec->textureKeys[j] = (DWORD)-1;
				}
				e = (FileSectionEntry *)((BYTE *)section + e->next);
			}
		} else {
			rec->textureKeys = NULL;
		}
	}
	{
		FileSectionEntry * e = (FileSectionEntry *)((BYTE *)file + entry->offset);
		FileSection * section = (FileSection *)e;
		e++;
		rec->modelCount = section->count;
		if (rec->modelCount > 0) {
			rec->models = (Progress **)operator new(rec->modelCount * 4);
			for (UINT j = 0; j < rec->modelCount; j++) {
				if (e->size > 0) {
					FileSection * sub = (FileSection *)((BYTE *)section + e->offset);
					void * data = (BYTE *)section + e->offset + 0x10;
					RelocateModels(sub, data);
					rec->models[j] = new Progress;
					rec->models[j]->flags &= ~8;
					DWORD flags = *(volatile DWORD *)&rec->models[j]->flags;
					if (j != 0x27) {
						rec->models[j]->flags = flags & ~2;
						rec->models[j]->flags |= 2;
						rec->models[j]->shaderIndex = 2;
						rec->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
						rec->models[j]->stage1Key = TextureKeyForKind(0);
						rec->models[j]->stage1Colour.y = 0.25f;
						rec->models[j]->stage1Colour.x = 0.25f;
						rec->models[j]->stage1Colour.w = 0.0f;
						rec->models[j]->stage1Colour.z = 0.0f;
					} else {
						rec->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
						rec->models[j]->flags &= ~1;
					}
				} else {
					rec->models[j] = NULL;
				}
				e = (FileSectionEntry *)((BYTE *)section + e->next);
			}
		} else {
			rec->models = NULL;
		}
	}
}

// Address: 0x00031160
// Status: matching
// Quality: stand-in (the sound file's id is a bare 0x32 where freePeople names eSFXFILE_SE_PPLE)
// The present test of the unit 0 record (the original reads FileManager + 0x734,
// not the record in use) has the start of the read as its then-branch and the
// return TRUE in an else: an early `if (present) return TRUE;` returns inline
// where the original jumps to a return block after the common return FALSE.
// Reads the .dat, the .bin and the sound effect file of the People record
// being loaded (peopleId) and sets the model texture keys.
BOOL FileManager::readPeople() {
	PeopleRecord * rec = &this->peopleRecords[this->peopleId];
	char path[256];
	switch (this->peopleState) {
	case 0:
		if (this->peopleRecords[0].present == 0) {
			wsprintf(path, "D:\\Media\\People\\%s.dat", g_peopleFileNames[this->peopleId]);
			if (!this->BeginReadFromPath(path, &this->peopleFile)) {
				return FALSE;
			}
			this->peopleState = 1;
		} else {
			return TRUE;
		}
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->BuildPeople((FileSection *)this->peopleFile);
		VirtualFree(this->peopleFile, 0, MEM_RELEASE);
		this->peopleFile = NULL;
		this->peopleState = 2;
	case 2:
		wsprintf(path, "D:\\Media\\People\\%s.bin", g_peopleFileNames[this->peopleId]);
		if (!this->BeginReadFromPath(path, &rec->file)) {
			return FALSE;
		}
		this->peopleState = 3;
	case 3:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->RelocatePeopleBin((FileSection *)rec->file);
		this->peopleState = 4;
	case 4:
		if (!this->BeginReadFromPath(makeSoundEffectFilepath(0x32), &this->peopleSound)) {
			return FALSE;
		}
		this->peopleState = 5;
		return FALSE;
	case 5:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		AddWavInfo(0x32, this->peopleSound);
		virtualFree(this->peopleSound);
		this->peopleState = 6;
		return FALSE;
	case 6:
		for (UINT i = 0; i < rec->modelCount; i++) {
			if (i < rec->modelDataCount) {
				rec->models[i]->partTextures = rec->modelData[i];
			} else {
				rec->models[i]->partTextures = NULL;
			}
		}
		rec->present = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00031360
// Status: matching
// Quality: stand-in (the two fixed-count loops written as countdowns with the decrement between the statements)
// Frees the People record id: the sound effects, the models, the texture keys,
// the table of the first section and the .bin. The two loops in front step
// 18 and 40 times over the same member (the original source indexed a
// pointer it did not step).
void FileManager::freePeople(UINT id) {
	PeopleRecord * rec = &this->peopleRecords[id];
	rec->present = FALSE;
	ReleaseWavInfo(eSFXFILE_SE_PPLE);
	UINT n = 0x12;
	do {
		operator delete(rec->extras_MAYBE);
		n--;
		rec->extras_MAYBE = NULL;
	} while (n != 0);
	n = 0x28;
	do {
		operator delete(rec->animations);
		n--;
		rec->animations = NULL;
	} while (n != 0);
	if (rec->models != NULL) {
		for (UINT i = 0; i < rec->modelCount; i++) {
			if (rec->models[i] != NULL) {
				delete rec->models[i];
			}
		}
		operator delete(rec->models);
		rec->models = NULL;
	}
	if (rec->textureKeys != NULL) {
		for (UINT i = 0; i < rec->textureCount; i++) {
			g_textureSlots.ReleaseTexture(rec->textureKeys[i]);
		}
		operator delete(rec->textureKeys);
		rec->textureKeys = NULL;
	}
	if (rec->modelData != NULL) {
		operator delete(rec->modelData);
		rec->modelData = NULL;
	}
	if (rec->file != NULL) {
		VirtualFree(rec->file, 0, MEM_RELEASE);
		rec->file = NULL;
	}
}

// Address: 0x001EE5F0
char * g_peopleFileNames[2] = {
	"People01",
	NULL
};
