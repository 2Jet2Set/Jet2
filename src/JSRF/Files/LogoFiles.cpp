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
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Whether the logo textures are made (state 2) or have to be read (state 0).
BOOL FileManager::initLogo(DWORD id) {
	TitleView * self = (TitleView *)this;
	self->logoState = (self->logoTexCount < 2) ? 0 : 2;
	return TRUE;
}

// Address: 0x00039760
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
BOOL FileManager::checkLogo(DWORD id) {
	TitleView * self = (TitleView *)this;
	return self->logoTexCount >= 2;
}

// Address: 0x00039770
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
void * FileManager::getLogo(UINT id, DWORD y, DWORD z) {
	TitleView * self = (TitleView *)this;
	if (self->logoTexCount >= 2) {
		return (void *)self->logoFileBufs[id];
	}
	return NULL;
}

// Address: 0x00039790
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Frees the logo textures.
void FileManager::freeLogo(DWORD id) {
	TitleView * self = (TitleView *)this;
	for (UINT i = 0; i < self->logoTexCount; i++) {
		g_textureSlots.ReleaseTexture(self->logoFileBufs[i]);
	}
	self->logoTexCount = 0;
}

// Address: 0x000397E0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Indexing the texture array by i (strength-reduced by VC7) saves ebx only after the guard.
// Makes the textures of the logo file (0xFFFFFFFF when a section has no data).
void FileManager::MakeLogoTextures(void * logoBuf) {
	TitleView * self = (TitleView *)this;
	FileSection * file = (FileSection *)logoBuf;
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		if (entry->size > 0) {
			self->logoFileBufs[i] = g_textureSlots.ParseTexture((BYTE *)file + entry->offset);
		} else {
			self->logoFileBufs[i] = 0xFFFFFFFF;
		}
		entry = (FileSectionEntry *)((BYTE *)file + entry->next);
		self->logoTexCount++;
	}
}

// Address: 0x00039850
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// The state 1 work sits inside `if (CacheHeldFile())` with a break after: an early
// `return FALSE` there lets VC7 cross-jump the state 2 return into the state 1 tail.
// Reads the logo file of the language (Title\<logo>).
BOOL FileManager::readLogo() {
	TitleView * self = (TitleView *)this;
	char path[260];
	switch (self->logoState) {
	case 0:
		wsprintf(path, "A:\\Media\\Title\\%s", logoFilenames[g_Language.Get()]);
		if (!this->BeginReadFromPath(path, &self->logoFile)) {
			return FALSE;
		}
		self->logoState = 1;
	case 1:
		if (this->CacheHeldFile()) {
			this->MakeLogoTextures(self->logoFile);
			VirtualFree(self->logoFile, 0, MEM_RELEASE);
			self->logoFile = NULL;
			self->logoState = 2;
			return TRUE;
		}
		break;
	case 2:
		return TRUE;
	}
	return FALSE;
}
