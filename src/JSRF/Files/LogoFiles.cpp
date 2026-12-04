/* JSRF Decompilation: JSRF/Files/LogoFiles.cpp
The logo files of FileManager and the table of their names by language, whose strings come out ahead of
the logo path in the image.
*/
#include "../Effect/EffectView.hpp"
#include "../Core/CTextureSlots.hpp"
#include "Language.hpp"

// Address: 0x001EFC5C
char * logoFilenames[6] = {
	"LogoJ.dat",
	"LogoE.dat",
	"LogoF.dat",
	"LogoG.dat",
	"LogoS.dat",
	"LogoE.dat"
};

// Address: 0x00039740
// Status: matching
// Whether the logo textures are made (state 2) or have to be read (state 0).
BOOL FileManager::initLogo(DWORD id) {
	this->logoState = (this->logoTexCount < 2) ? 0 : 2;
	return TRUE;
}

// Address: 0x00039760
// Status: matching
BOOL FileManager::checkLogo(DWORD id) {
	return this->logoTexCount >= 2;
}

// Address: 0x00039770
// Status: matching
void * FileManager::getLogo(UINT id, DWORD y, DWORD z) {
	if (this->logoTexCount >= 2) {
		return (void *)this->logoFileBufs[id];
	}
	return NULL;
}

// Address: 0x00039790
// Status: matching
// Frees the logo textures.
void FileManager::freeLogo(DWORD id) {
	for (UINT i = 0; i < this->logoTexCount; i++) {
		g_textureSlots.ReleaseTexture(this->logoFileBufs[i]);
	}
	this->logoTexCount = 0;
}

// Address: 0x000397E0
// Status: matching
// Indexing the texture array by i (strength-reduced by VC7) saves ebx only after the guard.
// Makes the textures of the logo file (0xFFFFFFFF when a section has no data).
void FileManager::MakeLogoTextures(void * logoBuf) {
	FileSection * file = (FileSection *)logoBuf;
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		if (entry->size > 0) {
			this->logoFileBufs[i] = g_textureSlots.ParseTexture((BYTE *)file + entry->offset);
		} else {
			this->logoFileBufs[i] = 0xFFFFFFFF;
		}
		entry = (FileSectionEntry *)((BYTE *)file + entry->next);
		this->logoTexCount++;
	}
}

// Address: 0x00039850
// Status: matching
// The state 1 work sits inside `if (CacheHeldFile())` with a break after: an early
// `return FALSE` there lets VC7 cross-jump the state 2 return into the state 1 tail.
// Reads the logo file of the language (Title\<logo>).
BOOL FileManager::readLogo() {
	char path[260];
	switch (this->logoState) {
	case 0:
		wsprintf(path, "A:\\Media\\Title\\%s", logoFilenames[g_Language.Get()]);
		if (!this->BeginReadFromPath(path, &this->logoFile)) {
			return FALSE;
		}
		this->logoState = 1;
	case 1:
		if (this->CacheHeldFile()) {
			this->MakeLogoTextures(this->logoFile);
			VirtualFree(this->logoFile, 0, MEM_RELEASE);
			this->logoFile = NULL;
			this->logoState = 2;
			return TRUE;
		}
		break;
	case 2:
		return TRUE;
	}
	return FALSE;
}
