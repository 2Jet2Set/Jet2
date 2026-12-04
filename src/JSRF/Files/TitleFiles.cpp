/* JSRF Decompilation: JSRF/Files/TitleFiles.cpp
The title files of FileManager and the table of their names by language, whose strings come out ahead of
the title paths in the image.
*/
#include "../Effect/EffectView.hpp"
#include "../Core/CTextureSlots.hpp"
#include "Language.hpp"

// Address: 0x001EFC44
char * g_titleFileNames[6] = {
	"Title",
	"TitleE",
	"TitleF",
	"TitleG",
	"TitleS",
	"TitleE"
};

// Address: 0x00038EB0
// Status: matching
BOOL FileManager::initTitle(DWORD id) {
	this->titleState = 0;
	return TRUE;
}

// Address: 0x00038ED0
// Status: matching
// Whether the title files are read.
DWORD FileManager::checkTitle(DWORD id) {
	return this->titleLoaded;
}

// Address: 0x00038EE0
// Status: matching
// The models of the title (0) or the playdemo of the title (1), once read.
void * FileManager::getTitle(UINT id, int kind, DWORD z) {
	if (this->titleLoaded != 0) {
		switch (kind) {
		case 0:
			return &this->titleModels;
		case 1:
			return &this->playdemo;
		}
	}
	return NULL;
}

// Address: 0x00038F10
// Status: matching
// The entry walk starts at the section and steps over its 16-byte header with entry++
// (VC7 then copies the section to its own register and adds 0x10 in place; &data->first
// gives a lea and other registers).
// Makes the tables of the sections of the title .bin file: the first section
// is a list of data (a pointer or 0), the second of data that are relocated
// by RelocateEntries.
void FileManager::MakeTitleBinTables(void * fileBuf) {
	FileSection * file = (FileSection *)fileBuf;
	FileSectionEntry * fileEntry = &file->first;
	for (UINT section = 0; section < file->count; section++) {
		FileSectionEntry * entry = (FileSectionEntry *)((BYTE *)fileBuf + fileEntry->offset);
		FileSection * data = (FileSection *)entry;
		entry++;
		fileEntry = (FileSectionEntry *)((BYTE *)fileBuf + fileEntry->next);
		UINT i;
		switch (section) {
		case 1:
			this->titleBinBCount = data->count;
			if (this->titleBinBCount > 0) {
				this->titleBinB = (void **)operator new(this->titleBinBCount * 4);
				for (i = 0; i < this->titleBinBCount; i++) {
					if (entry->size > 0) {
						this->titleBinB[i] = (BYTE *)data + entry->offset;
						RelocateEntries(this->titleBinB[i]);
					} else {
						this->titleBinB[i] = NULL;
					}
					entry = (FileSectionEntry *)((BYTE *)data + entry->next);
				}
			} else {
				this->titleBinB = NULL;
			}
			break;
		case 0:
			this->titleBinACount = data->count;
			if (this->titleBinACount > 0) {
				this->titleBinA = (void **)operator new(this->titleBinACount * 4);
				for (i = 0; i < this->titleBinACount; i++) {
					if (entry->size > 0) {
						this->titleBinA[i] = (BYTE *)data + entry->offset;
					} else {
						this->titleBinA[i] = NULL;
					}
					entry = (FileSectionEntry *)((BYTE *)data + entry->next);
				}
			} else {
				this->titleBinA = NULL;
			}
			break;
		}
	}
}

// Address: 0x00039070
// Status: matching
// Quality: stand-in (the file's first entry at a bare + 0x10)
// A FileManager method (it uses ecx).
// The entries are walked as in 0x38F10 (entry++ over the section header); the one section
// variable is reused for the second section.
// Makes the tables of the sections of the title .dat file: the textures
// (0xFFFFFFFF when a section has no data) and the models.
void FileManager::MakeTitleDatTables(void * fileBuf) {
	FileSectionEntry * fileEntry = (FileSectionEntry *)((BYTE *)fileBuf + 0x10);
	FileSectionEntry * entry = (FileSectionEntry *)((BYTE *)fileBuf + fileEntry->offset);
	FileSectionEntry * secondEntry = (FileSectionEntry *)((BYTE *)fileBuf + fileEntry->next);
	FileSection * section = (FileSection *)entry;
	entry++;
	UINT i = 0;
	this->titleTextureCount = section->count;
	if (this->titleTextureCount > 0) {
		this->titleTextures = (DWORD *)operator new(this->titleTextureCount * 4);
		for (i = 0; i < this->titleTextureCount; i++) {
			if (entry->size > 0) {
				this->titleTextures[i] = g_textureSlots.ParseTexture((BYTE *)section + entry->offset);
			} else {
				this->titleTextures[i] = 0xFFFFFFFF;
			}
			entry = (FileSectionEntry *)((BYTE *)section + entry->next);
		}
	} else {
		this->titleTextures = NULL;
	}
	entry = (FileSectionEntry *)((BYTE *)fileBuf + secondEntry->offset);
	section = (FileSection *)entry;
	entry++;
	this->titleModelCount = section->count;
	if (this->titleModelCount > 0) {
		this->titleModels = (Progress **)operator new(this->titleModelCount * 4);
		for (i = 0; i < this->titleModelCount; i++) {
			if (entry->size > 0) {
				BYTE * data = (BYTE *)section + entry->offset + 0x10;
				RelocateModels((BYTE *)section + entry->offset, data);
				this->titleModels[i] = new Progress;
				this->titleModels[i]->flags &= ~0x40;
				this->titleModels[i]->flags |= 0x40;
				this->titleModels[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				this->titleModels[i]->flags &= ~1;
				this->titleModels[i]->flags &= ~8;
			} else {
				this->titleModels[i] = NULL;
			}
			entry = (FileSectionEntry *)((BYTE *)section + entry->next);
		}
	} else {
		this->titleModels = NULL;
	}
}

// Address: 0x00039260
// Status: matching
// Keeps the header of the title playdemo file and relocates the pointers of
// its entries (offsets from the start of the file); the same as KeepPlayDemo
// does for the ending.
void FileManager::KeepTitlePlayDemo(void * fileBuf) {
	UINT * demo = (UINT *)fileBuf;
	this->playdemo.count = demo[0];
	this->playdemo.chapterAndMission = demo[1];
	this->playdemo.charId0 = demo[2];
	this->playdemo.charId1 = demo[3];
	this->playdemo.charId2 = demo[4];
	this->playdemo.charId3 = demo[5];
	this->playdemo.entries = (PlaydemoEntry *)(demo + 6);
	for (UINT i = 0; i < this->playdemo.count; i++) {
		for (UINT k = 0; k < 4; k++) {
			if (this->playdemo.entries[i].parts[k] != NULL) {
				this->playdemo.entries[i].parts[k] = (PlaydemoPart *)((BYTE *)this->playdemo.entries[i].parts[k] + (UINT)demo);
				this->playdemo.entries[i].parts[k]->dataPointer = &this->playdemo.entries[i].parts[k]->data;
			}
		}
		if (this->playdemo.entries[i].textures != NULL) {
			this->playdemo.entries[i].textures = (PlaydemoTexture *)((BYTE *)this->playdemo.entries[i].textures + (UINT)demo);
			for (UINT t = 0; t < this->playdemo.entries[i].textureCount; t++) {
				if (this->playdemo.entries[i].textures[t].cameraMotion != NULL) {
					this->playdemo.entries[i].textures[t].cameraMotion = (BYTE *)this->playdemo.entries[i].textures[t].cameraMotion + (UINT)demo;
					RelocateCameraMotion(this->playdemo.entries[i].textures[t].cameraMotion);
				}
			}
		}
	}
}

// Address: 0x00039410
// Status: matching
// Reads the title files of the language: Title\<language>.dat (textures and
// models), <language>.bin, then playdemoNN.dat; the last state binds the
// models to their data.
BOOL FileManager::readTitle() {
	char path[256];
	switch (this->titleState) {
	case 0:
		if (this->titleLoaded != 0) {
			return TRUE;
		}
		wsprintf(path, "A:\\Media\\Title\\%s.dat", g_titleFileNames[g_Language.Get()]);
		if (!this->BeginReadFromPath(path, &this->titleDat)) {
			return FALSE;
		}
		this->titleState = 1;
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->MakeTitleDatTables(this->titleDat);
		VirtualFree(this->titleDat, 0, MEM_RELEASE);
		this->titleDat = NULL;
		this->titleState = 2;
	case 2:
		wsprintf(path, "A:\\Media\\Title\\%s.bin", g_titleFileNames[g_Language.Get()]);
		if (!this->BeginReadFromPath(path, &this->titleBin)) {
			return FALSE;
		}
		this->titleState = 3;
	case 3:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->MakeTitleBinTables(this->titleBin);
		this->titleState = 4;
	case 4:
		wsprintf(path, "A:\\Media\\Title\\playdemo%02d.dat", g_lpActMan->GetGlobal((eGLOBAL)8));
		if (!this->BeginReadFromPath(path, &this->playdemo.file)) {
			return FALSE;
		}
		this->titleState = 5;
	case 5:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->KeepTitlePlayDemo(this->playdemo.file);
		this->titleState = 6;
	case 6:
		for (UINT i = 0; i < this->titleModelCount; i++) {
			if (this->titleModels[i] != NULL) {
				this->titleModels[i]->partTextures = (UINT *)this->titleBinA[i];
			}
		}
		this->titleLoaded = TRUE;
		return TRUE;
	default:
		return FALSE;
	}
}

// Address: 0x00039620
// Status: matching
// Frees the title files.
void FileManager::freeTitle(DWORD id) {
	this->titleLoaded = FALSE;
	if (this->titleBinB != NULL) {
		operator delete(this->titleBinB);
		this->titleBinB = NULL;
	}
	if (this->titleBinA != NULL) {
		operator delete(this->titleBinA);
		this->titleBinA = NULL;
	}
	if (this->titleModels != NULL) {
		for (UINT i = 0; i < this->titleModelCount; i++) {
			if (this->titleModels[i] != NULL) {
				delete this->titleModels[i];
			}
		}
		operator delete(this->titleModels);
		this->titleModels = NULL;
	}
	if (this->titleTextures != NULL) {
		for (UINT i = 0; i < this->titleTextureCount; i++) {
			g_textureSlots.ReleaseTexture(this->titleTextures[i]);
		}
		operator delete(this->titleTextures);
		this->titleTextures = NULL;
	}
	if (this->playdemo.file != NULL) {
		VirtualFree(this->playdemo.file, 0, MEM_RELEASE);
		this->playdemo.file = NULL;
	}
	if (this->titleBin != NULL) {
		VirtualFree(this->titleBin, 0, MEM_RELEASE);
		this->titleBin = NULL;
	}
}
