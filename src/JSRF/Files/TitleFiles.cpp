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
// Quality: stand-in (the manager's members reached through a view struct cast over this)
BOOL FileManager::initTitle(DWORD id) {
	TitleView * self = (TitleView *)this;
	self->titleState = 0;
	return TRUE;
}

// Address: 0x00038ED0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Whether the title files are read.
DWORD FileManager::checkTitle(DWORD id) {
	TitleView * self = (TitleView *)this;
	return self->titleLoaded;
}

// Address: 0x00038EE0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// The models of the title (0) or the playdemo of the title (1), once read.
void * FileManager::getTitle(UINT id, int kind, DWORD z) {
	TitleView * self = (TitleView *)this;
	if (self->titleLoaded != 0) {
		switch (kind) {
		case 0:
			return &self->titleModels;
		case 1:
			return &self->playdemo;
		}
	}
	return NULL;
}

// Address: 0x00038F10
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// The entry walk starts at the section and steps over its 16-byte header with entry++
// (VC7 then copies the section to its own register and adds 0x10 in place; &data->first
// gives a lea and other registers).
// Makes the tables of the sections of the title .bin file: the first section
// is a list of data (a pointer or 0), the second of data that are relocated
// by RelocateEntries.
void FileManager::MakeTitleBinTables(void * fileBuf) {
	TitleView * self = (TitleView *)this;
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
			self->titleBinBCount = data->count;
			if (self->titleBinBCount > 0) {
				self->titleBinB = (void **)operator new(self->titleBinBCount * 4);
				for (i = 0; i < self->titleBinBCount; i++) {
					if (entry->size > 0) {
						self->titleBinB[i] = (BYTE *)data + entry->offset;
						RelocateEntries(self->titleBinB[i]);
					} else {
						self->titleBinB[i] = NULL;
					}
					entry = (FileSectionEntry *)((BYTE *)data + entry->next);
				}
			} else {
				self->titleBinB = NULL;
			}
			break;
		case 0:
			self->titleBinACount = data->count;
			if (self->titleBinACount > 0) {
				self->titleBinA = (void **)operator new(self->titleBinACount * 4);
				for (i = 0; i < self->titleBinACount; i++) {
					if (entry->size > 0) {
						self->titleBinA[i] = (BYTE *)data + entry->offset;
					} else {
						self->titleBinA[i] = NULL;
					}
					entry = (FileSectionEntry *)((BYTE *)data + entry->next);
				}
			} else {
				self->titleBinA = NULL;
			}
			break;
		}
	}
}

// Address: 0x00039070
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this, and the file's first entry at a bare + 0x10)
// A FileManager method (it uses ecx).
// The entries are walked as in 0x38F10 (entry++ over the section header); the one section
// variable is reused for the second section.
// Makes the tables of the sections of the title .dat file: the textures
// (0xFFFFFFFF when a section has no data) and the models.
void FileManager::MakeTitleDatTables(void * fileBuf) {
	TitleView * self = (TitleView *)this;
	FileSectionEntry * fileEntry = (FileSectionEntry *)((BYTE *)fileBuf + 0x10);
	FileSectionEntry * entry = (FileSectionEntry *)((BYTE *)fileBuf + fileEntry->offset);
	FileSectionEntry * secondEntry = (FileSectionEntry *)((BYTE *)fileBuf + fileEntry->next);
	FileSection * section = (FileSection *)entry;
	entry++;
	UINT i = 0;
	self->titleTextureCount = section->count;
	if (self->titleTextureCount > 0) {
		self->titleTextures = (DWORD *)operator new(self->titleTextureCount * 4);
		for (i = 0; i < self->titleTextureCount; i++) {
			if (entry->size > 0) {
				self->titleTextures[i] = g_textureSlots.ParseTexture((BYTE *)section + entry->offset);
			} else {
				self->titleTextures[i] = 0xFFFFFFFF;
			}
			entry = (FileSectionEntry *)((BYTE *)section + entry->next);
		}
	} else {
		self->titleTextures = NULL;
	}
	entry = (FileSectionEntry *)((BYTE *)fileBuf + secondEntry->offset);
	section = (FileSection *)entry;
	entry++;
	self->titleModelCount = section->count;
	if (self->titleModelCount > 0) {
		self->titleModels = (Progress **)operator new(self->titleModelCount * 4);
		for (i = 0; i < self->titleModelCount; i++) {
			if (entry->size > 0) {
				BYTE * data = (BYTE *)section + entry->offset + 0x10;
				RelocateModels((BYTE *)section + entry->offset, data);
				self->titleModels[i] = new Progress;
				self->titleModels[i]->flags &= ~0x40;
				self->titleModels[i]->flags |= 0x40;
				self->titleModels[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				self->titleModels[i]->flags &= ~1;
				self->titleModels[i]->flags &= ~8;
			} else {
				self->titleModels[i] = NULL;
			}
			entry = (FileSectionEntry *)((BYTE *)section + entry->next);
		}
	} else {
		self->titleModels = NULL;
	}
}

// Address: 0x00039260
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Keeps the header of the title playdemo file and relocates the pointers of
// its entries (offsets from the start of the file); the same as KeepPlayDemo
// does for the ending.
void FileManager::KeepTitlePlayDemo(void * fileBuf) {
	TitleView * self = (TitleView *)this;
	UINT * demo = (UINT *)fileBuf;
	self->playdemo.count = demo[0];
	self->playdemo.chapterAndMission = demo[1];
	self->playdemo.charId0 = demo[2];
	self->playdemo.charId1 = demo[3];
	self->playdemo.charId2 = demo[4];
	self->playdemo.charId3 = demo[5];
	self->playdemo.entries = (PlaydemoEntry *)(demo + 6);
	for (UINT i = 0; i < self->playdemo.count; i++) {
		for (UINT k = 0; k < 4; k++) {
			if (self->playdemo.entries[i].parts[k] != NULL) {
				self->playdemo.entries[i].parts[k] = (PlaydemoPart *)((BYTE *)self->playdemo.entries[i].parts[k] + (UINT)demo);
				self->playdemo.entries[i].parts[k]->dataPointer = &self->playdemo.entries[i].parts[k]->data;
			}
		}
		if (self->playdemo.entries[i].textures != NULL) {
			self->playdemo.entries[i].textures = (PlaydemoTexture *)((BYTE *)self->playdemo.entries[i].textures + (UINT)demo);
			for (UINT t = 0; t < self->playdemo.entries[i].textureCount; t++) {
				if (self->playdemo.entries[i].textures[t].cameraMotion != NULL) {
					self->playdemo.entries[i].textures[t].cameraMotion = (BYTE *)self->playdemo.entries[i].textures[t].cameraMotion + (UINT)demo;
					RelocateCameraMotion(self->playdemo.entries[i].textures[t].cameraMotion);
				}
			}
		}
	}
}

// Address: 0x00039410
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Reads the title files of the language: Title\<language>.dat (textures and
// models), <language>.bin, then playdemoNN.dat; the last state binds the
// models to their data.
BOOL FileManager::readTitle() {
	TitleView * self = (TitleView *)this;
	char path[256];
	switch (self->titleState) {
	case 0:
		if (self->titleLoaded != 0) {
			return TRUE;
		}
		wsprintf(path, "A:\\Media\\Title\\%s.dat", g_titleFileNames[g_Language.Get()]);
		if (!this->BeginReadFromPath(path, &self->titleDat)) {
			return FALSE;
		}
		self->titleState = 1;
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->MakeTitleDatTables(self->titleDat);
		VirtualFree(self->titleDat, 0, MEM_RELEASE);
		self->titleDat = NULL;
		self->titleState = 2;
	case 2:
		wsprintf(path, "A:\\Media\\Title\\%s.bin", g_titleFileNames[g_Language.Get()]);
		if (!this->BeginReadFromPath(path, &self->titleBin)) {
			return FALSE;
		}
		self->titleState = 3;
	case 3:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->MakeTitleBinTables(self->titleBin);
		self->titleState = 4;
	case 4:
		wsprintf(path, "A:\\Media\\Title\\playdemo%02d.dat", g_lpActMan->GetGlobal((eGLOBAL)8));
		if (!this->BeginReadFromPath(path, &self->playdemo.file)) {
			return FALSE;
		}
		self->titleState = 5;
	case 5:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->KeepTitlePlayDemo(self->playdemo.file);
		self->titleState = 6;
	case 6:
		for (UINT i = 0; i < self->titleModelCount; i++) {
			if (self->titleModels[i] != NULL) {
				self->titleModels[i]->partTextures = (UINT *)self->titleBinA[i];
			}
		}
		self->titleLoaded = TRUE;
		return TRUE;
	default:
		return FALSE;
	}
}

// Address: 0x00039620
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Frees the title files.
void FileManager::freeTitle(DWORD id) {
	TitleView * self = (TitleView *)this;
	self->titleLoaded = FALSE;
	if (self->titleBinB != NULL) {
		operator delete(self->titleBinB);
		self->titleBinB = NULL;
	}
	if (self->titleBinA != NULL) {
		operator delete(self->titleBinA);
		self->titleBinA = NULL;
	}
	if (self->titleModels != NULL) {
		for (UINT i = 0; i < self->titleModelCount; i++) {
			if (self->titleModels[i] != NULL) {
				delete self->titleModels[i];
			}
		}
		operator delete(self->titleModels);
		self->titleModels = NULL;
	}
	if (self->titleTextures != NULL) {
		for (UINT i = 0; i < self->titleTextureCount; i++) {
			g_textureSlots.ReleaseTexture(self->titleTextures[i]);
		}
		operator delete(self->titleTextures);
		self->titleTextures = NULL;
	}
	if (self->playdemo.file != NULL) {
		VirtualFree(self->playdemo.file, 0, MEM_RELEASE);
		self->playdemo.file = NULL;
	}
	if (self->titleBin != NULL) {
		VirtualFree(self->titleBin, 0, MEM_RELEASE);
		self->titleBin = NULL;
	}
}
