/* JSRF Decompilation: JSRF/Files/IconAndSprNormLoaders.cpp
Object 0x00033B40-0x000352CF: the character icon files of FileManager
(eFILETYPE 13: the icon of one character, 16: the icons of the current players;
D:\Media\Disp\charicon\charNN.dat) and the SprNorm sprite files (eFILETYPE 10).

*/

#include <string.h>
#include "IconAndSprNormLoaders.hpp"
#include "../Core/CTextureSlots.hpp"
#include "Language.hpp"

// The members of FileManager used here, by offset (its declaration holds them unnamed)
#define ICONS ((CharIconView *)this)
#define SPRNORM ((SprNormView *)this)

extern UINT charIdToIcon_MAYBE[24];             // the icon file of each player
extern ePLAYERCHARID someCharIdMapping[24];      // the player of each character id

// Address: 0x00033B40
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Init of the character icon of one character: queues the read of the icon with this id.
BOOL FileManager::initCharIcon(UINT id) {
	ICONS->readState = 10;
	ICONS->readPending = TRUE;
	ICONS->iconId = id;
	return TRUE;
}

// Address: 0x00033B70
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Check of the character icon files: whether the icon with this id is loaded.
BOOL FileManager::checkCharIcon(UINT id) {
	CharIconRecord * icon = ICONS->icons;
	while (icon != NULL) {
		if (icon->id == id) {
			return TRUE;
		}
		icon = icon->next;
	}
	return FALSE;
}

// Address: 0x00033BA0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Getter of the character icon of one character: the model z (0 to 2) of the icon.
void * FileManager::getCharIcon(UINT id, UINT y, UINT z) {
	CharIconRecord * icon = ICONS->icons;
	while (icon != NULL) {
		if (icon->id == id && z < 3) {
			return icon->models[z];
		}
		icon = icon->next;
	}
	return NULL;
}

// Address: 0x00033BD0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Init of the character icons of the current players: starts with the first player.
BOOL FileManager::initCurrentCharIcon_MAYBE(UINT id) {
	ICONS->readState = 10;
	ICONS->readPending = TRUE;
	ICONS->iconId = 0;
	return TRUE;
}

// Address: 0x00033C00
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Check of the character icons of the current players: whether the read is over.
BOOL FileManager::checkCurrentCharIcon_MAYBE(UINT id) {
	return ICONS->readPending == 0;
}

// Address: 0x00033C10
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Getter of the character icons of the current players: the model z (0 to 2) of the icon
// of the character with this id.
void * FileManager::getCurrentCharIcon_MAYBE(UINT id, UINT y, UINT z) {
	UINT icon_id = charIdToIcon_MAYBE[id];
	CharIconRecord * icon = ICONS->icons;
	while (icon != NULL) {
		if (icon->id == icon_id && z < 3) {
			return icon->models[z];
		}
		icon = icon->next;
	}
	return NULL;
}

// Address: 0x00033C50
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this, and the icon allocated and cleared by the number 0x30, not by sizeof)
// Reader of the character icon of one character (D:\Media\Disp\charicon\charNN.dat):
// a tree of sections, read in steps. The first section holds the two textures, the second
// three data tables (copied), the third three models (built over the data of the
// second, sharing no texture here). Every section is relocated (RelocateSection) when it
// is entered, the entry of the next one is kept at 0x1678.
// The states 1 and 2, 4 and 5, 7 and 8 fall through: the entry of the section is set in
// the first one of the pair (so a read that entered the second one directly would use
// an unset entry, which cannot happen).
// The data copies take four times the size of the entry (the original allocates
// size * 4 and copies size bytes).
// A section head takes the next entry through `entry` and the first entry through `section`: VC7 orders
// `pendingIcon + offset` by a hash of each operand's symbol number, and that number depends on how the
// heads are written. Other spellings swap the operands of the loops below.
BOOL FileManager::readCharIcon() {
	char path[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (ICONS->readState) {
	case 0:
		ICONS->readState = 1;
	case 1:
		entry = ICONS->nextSection;
		ICONS->section = (FileSection *)entry->offset;
		ICONS->nextSection = (FileSectionEntry *)entry->next;
		RelocateSection(ICONS->section);
		section = ICONS->section;
		entry = &section->first;
		ICONS->readState = 2;
	case 2:
		for (UINT j = 0; j < 2; j++) {
			if (entry->size != 0) {
				ICONS->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {
				ICONS->pendingIcon->textureKeys[j] = 0;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		ICONS->readState = 3;
		break;
	case 3:
		ICONS->readState = 4;
	case 4:
		entry = ICONS->nextSection;
		ICONS->section = (FileSection *)entry->offset;
		ICONS->nextSection = (FileSectionEntry *)entry->next;
		RelocateSection(ICONS->section);
		section = ICONS->section;
		entry = &section->first;
		ICONS->readState = 5;
	case 5:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ICONS->pendingIcon->data[j] = operator new(entry->size * 4);
				memcpy(ICONS->pendingIcon->data[j], (void *)entry->offset, entry->size);
			} else {
				ICONS->pendingIcon->data[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		ICONS->readState = 6;
		break;
	case 6:
		ICONS->readState = 7;
	case 7:
		entry = ICONS->nextSection;
		ICONS->section = (FileSection *)entry->offset;
		ICONS->nextSection = (FileSectionEntry *)entry->next;
		RelocateSection(ICONS->section);
		section = ICONS->section;
		entry = &section->first;
		ICONS->readState = 8;
	case 8:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				void * node = (void *)(entry->offset + 0x10);
				RelocateModels((void *)entry->offset, node);
				ICONS->pendingIcon->models[j] = new Progress;
				ICONS->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)node);
				ICONS->pendingIcon->models[j]->partTextures = (UINT *)ICONS->pendingIcon->data[j];
				ICONS->pendingIcon->models[j]->flags &= ~1;
			} else {
				ICONS->pendingIcon->models[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		ICONS->readState = 9;
		break;
	case 9:
		ICONS->pendingIcon->ptrToNextOfPrev = ICONS->ptrToNextOfLastIcon;
		*ICONS->ptrToNextOfLastIcon = ICONS->pendingIcon;
		ICONS->ptrToNextOfLastIcon = &ICONS->pendingIcon->next;
		ICONS->pendingIcon = NULL;
		VirtualFree(ICONS->fileBuf, 0, MEM_RELEASE);
		ICONS->fileBuf = NULL;
		ICONS->readState = 0xC;
		break;
	case 10: {
		CharIconRecord * icon = ICONS->icons;
		while (icon != NULL) {
			if (icon->id == ICONS->iconId) {
				ICONS->readState = 0xC;
				return FALSE;
			}
			icon = icon->next;
		}
		ICONS->pendingIcon = (CharIconRecord *)operator new(0x30);
		memset(ICONS->pendingIcon, 0, 0x30);
		ICONS->pendingIcon->id = ICONS->iconId;
		ICONS->pendingIcon->current = FALSE;
		wsprintf(path, "D:\\Media\\Disp\\charicon\\char%02d.dat", ICONS->pendingIcon->id);
		if (this->BeginReadFromPath(path, &ICONS->fileBuf)) {
			ICONS->readState = 0xB;
		}
		break;
	}
	case 0xB:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)ICONS->fileBuf);
			ICONS->nextSection = &((FileSection *)ICONS->fileBuf)->first;
			ICONS->readState = 0;
		}
		break;
	case 0xC:
		ICONS->readPending = FALSE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00034070
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Free function of the character icon of one character: drops the read in progress
// (the icon being built and its file), then the icon with this id unless it is held for
// the current players. An icon is released as its models, data copies and textures.
// The search is a for loop with a break and a separate null test: it makes VC7 keep a zero
// in edi for the whole function (a while loop returning from inside used immediates and
// other registers).
void FileManager::freeCharIcon(UINT id) {
	ReleaseSpeakerWindow(id);
	if (ICONS->pendingIcon != NULL) {
		for (UINT j = 0; j < 3; j++) {
			if (ICONS->pendingIcon->models[j] != NULL) {
				delete ICONS->pendingIcon->models[j];
			}
		}
		for (UINT j = 0; j < 3; j++) {
			if (ICONS->pendingIcon->data[j] != NULL) {
				operator delete(ICONS->pendingIcon->data[j]);
			}
		}
		for (UINT j = 0; j < 2; j++) {
			g_textureSlots.ReleaseTexture(ICONS->pendingIcon->textureKeys[j]);
		}
		operator delete(ICONS->pendingIcon);
		ICONS->pendingIcon = NULL;
		if (ICONS->fileBuf != NULL) {
			VirtualFree(ICONS->fileBuf, 0, MEM_RELEASE);
			ICONS->fileBuf = NULL;
		}
	}
	CharIconRecord * icon;
	for (icon = ICONS->icons; icon != NULL; icon = icon->next) {
		if (icon->id == id) break;
	}
	if (icon != NULL) {
		if (icon->current == 0) {
			for (UINT j = 0; j < 3; j++) {
				if (icon->models[j] != NULL) {
					delete icon->models[j];
				}
			}
			for (UINT j = 0; j < 3; j++) {
				if (icon->data[j] != NULL) {
					operator delete(icon->data[j]);
				}
			}
			for (UINT j = 0; j < 2; j++) {
				g_textureSlots.ReleaseTexture(icon->textureKeys[j]);
			}
			*icon->ptrToNextOfPrev = icon->next;
			if (icon->next != NULL) {
				icon->next->ptrToNextOfPrev = icon->ptrToNextOfPrev;
			} else {
				ICONS->ptrToNextOfLastIcon = icon->ptrToNextOfPrev;
			}
			operator delete(icon);
		}
	}
}

// Address: 0x00034200
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this, and the icon allocated and cleared by the number 0x30, not by sizeof)
// Reader of the character icons of the current players (the same icon loader as 0x33C50
// in the states 0 to 9, see there for the states that fall through): the state 10 takes
// the players one after another (iconId is the player index, up to 0x20 as in the original)
// and starts the read of the icon of the first one whose icon is not loaded yet; the state
// is 0xC (read the file) when one is started, and 0xD (done) when no player is left. The
// original sets state 0xC after a start that was refused too (BeginReadFromPath
// returned 0), which then reads nothing.
BOOL FileManager::readCurrentCharIcon_MAYBE() {
	char path[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (ICONS->readState) {
	case 0:
		ICONS->readState = 1;
	case 1:
		entry = ICONS->nextSection;
		ICONS->section = (FileSection *)entry->offset;
		ICONS->nextSection = (FileSectionEntry *)entry->next;
		RelocateSection(ICONS->section);
		section = ICONS->section;
		entry = &section->first;
		ICONS->readState = 2;
	case 2:
		for (UINT j = 0; j < 2; j++) {
			if (entry->size != 0) {
				ICONS->pendingIcon->textureKeys[j] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {
				ICONS->pendingIcon->textureKeys[j] = 0;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		ICONS->readState = 3;
		break;
	case 3:
		ICONS->readState = 4;
	case 4:
		entry = ICONS->nextSection;
		ICONS->section = (FileSection *)entry->offset;
		ICONS->nextSection = (FileSectionEntry *)entry->next;
		RelocateSection(ICONS->section);
		section = ICONS->section;
		entry = &section->first;
		ICONS->readState = 5;
	case 5:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				ICONS->pendingIcon->data[j] = operator new(entry->size * 4);
				memcpy(ICONS->pendingIcon->data[j], (void *)entry->offset, entry->size);
			} else {
				ICONS->pendingIcon->data[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		ICONS->readState = 6;
		break;
	case 6:
		ICONS->readState = 7;
	case 7:
		entry = ICONS->nextSection;
		ICONS->section = (FileSection *)entry->offset;
		ICONS->nextSection = (FileSectionEntry *)entry->next;
		RelocateSection(ICONS->section);
		section = ICONS->section;
		entry = &section->first;
		ICONS->readState = 8;
	case 8:
		for (UINT j = 0; j < 3; j++) {
			if (entry->size != 0) {
				void * node = (void *)(entry->offset + 0x10);
				RelocateModels((void *)entry->offset, node);
				ICONS->pendingIcon->models[j] = new Progress;
				ICONS->pendingIcon->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)node);
				ICONS->pendingIcon->models[j]->partTextures = (UINT *)ICONS->pendingIcon->data[j];
				ICONS->pendingIcon->models[j]->flags &= ~1;
			} else {
				ICONS->pendingIcon->models[j] = NULL;
			}
			entry = (FileSectionEntry *)entry->next;
		}
		ICONS->readState = 9;
		break;
	case 9:
		ICONS->pendingIcon->ptrToNextOfPrev = ICONS->ptrToNextOfLastIcon;
		*ICONS->ptrToNextOfLastIcon = ICONS->pendingIcon;
		ICONS->ptrToNextOfLastIcon = &ICONS->pendingIcon->next;
		ICONS->pendingIcon = NULL;
		VirtualFree(ICONS->fileBuf, 0, MEM_RELEASE);
		ICONS->fileBuf = NULL;
		ICONS->readState = 10;
		break;
	case 0xC:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)ICONS->fileBuf);
			ICONS->nextSection = &((FileSection *)ICONS->fileBuf)->first;
			ICONS->readState = 0;
		}
		break;
	case 10:
		while (ICONS->iconId < 0x20) {
			UINT charId = g_lpActMan->GetGlobal((eGLOBAL)(eGLOBAL_CHARID_P1 + ICONS->iconId));
			if (charId != 0xFFFFFFFF) {
				UINT icon = charIdToIcon_MAYBE[someCharIdMapping[charId]];
				if (!this->checkCharIcon(icon)) {
					ICONS->pendingIcon = (CharIconRecord *)operator new(0x30);
					memset(ICONS->pendingIcon, 0, 0x30);
					ICONS->pendingIcon->id = icon;
					ICONS->pendingIcon->current = TRUE;
					wsprintf(path, "D:\\Media\\Disp\\charicon\\char%02d.dat", ICONS->pendingIcon->id);
					if (this->BeginReadFromPath(path, &ICONS->fileBuf)) {
						ICONS->readState = 0xC;
					}
					break;
				}
			}
			ICONS->iconId++;
		}
		if (ICONS->iconId < 0x20) {
			ICONS->readState = 0xC;
			break;
		}
		ICONS->readState = 0xD;
	case 0xD:
		ICONS->readPending = FALSE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00034680
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Free function of the character icons of the current players: drops the read in progress
// as 0x34070 does, then every icon held for the current players.
void FileManager::freeCurrentCharIcon_MAYBE(UINT id) {
	ReleaseSpeakerWindow(charIdToIcon_MAYBE[id]);
	if (ICONS->pendingIcon != NULL) {
		for (UINT j = 0; j < 3; j++) {
			if (ICONS->pendingIcon->models[j] != NULL) {
				delete ICONS->pendingIcon->models[j];
			}
		}
		for (UINT j = 0; j < 3; j++) {
			if (ICONS->pendingIcon->data[j] != NULL) {
				operator delete(ICONS->pendingIcon->data[j]);
			}
		}
		for (UINT j = 0; j < 2; j++) {
			g_textureSlots.ReleaseTexture(ICONS->pendingIcon->textureKeys[j]);
		}
		operator delete(ICONS->pendingIcon);
		ICONS->pendingIcon = NULL;
		if (ICONS->fileBuf != NULL) {
			VirtualFree(ICONS->fileBuf, 0, MEM_RELEASE);
			ICONS->fileBuf = NULL;
		}
	}
	CharIconRecord * icon = ICONS->icons;
	while (icon != NULL) {
		CharIconRecord * next = icon->next;
		if (icon->current) {
			for (UINT j = 0; j < 3; j++) {
				if (icon->models[j] != NULL) {
					delete icon->models[j];
				}
			}
			for (UINT j = 0; j < 3; j++) {
				if (icon->data[j] != NULL) {
					operator delete(icon->data[j]);
				}
			}
			for (UINT j = 0; j < 2; j++) {
				g_textureSlots.ReleaseTexture(icon->textureKeys[j]);
			}
			*icon->ptrToNextOfPrev = icon->next;
			if (icon->next != NULL) {
				icon->next->ptrToNextOfPrev = icon->ptrToNextOfPrev;
			} else {
				ICONS->ptrToNextOfLastIcon = icon->ptrToNextOfPrev;
			}
			operator delete(icon);
		}
		icon = next;
	}
}

// Address: 0x00034810
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Init of the SprNorm files: starts the read.
BOOL FileManager::initSprNorm(UINT id) {
	SPRNORM->readState = 0;
	SPRNORM->readPending = TRUE;
	return TRUE;
}

// Address: 0x00034830
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this, and an inner test whose two arms return the same value, kept for the branch form)
// Check of the SprNorm files: whether they are loaded.
// The original tests and branches (test; je; mov eax, 1; ret; xor eax, eax; ret) where every
// single test compiles to setne. The inner test on id with two identical returns gives it
// (the shape found for 0x2BFF0): VC7 decides setne before it merges identical tails, so the
// inner test keeps the two returns and then disappears; `id == 0` stands in for the test.
BOOL FileManager::checkSprNorm(UINT id) {
	if (SPRNORM->loaded != NULL) {
		if (id == 0) {
			return TRUE;
		}
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00034850
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Getter of the SprNorm files: y selects the table, z the entry: the texture handles
// (0), the models (1) or the sprite tables (2).
void * FileManager::getSprNorm(UINT id, UINT y, UINT z) {
	SprNormFiles * files = SPRNORM->loaded;
	if (files != NULL) {
		switch (y) {
		case 0:
			return (void *)files->textures[z];
		case 1:
			return files->models[z];
		case 2:
			return files->sprites[z];
		}
	}
	return NULL;
}

// Address: 0x000348A0
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this, a dead test of the state with a goto into its block, the table allocated and cleared by the number 0x28, not by sizeof, and a cast written twice)
// The test in state 0x14 is dead, and keeps the zero of the store from being hoisted to the switch head.
// Reader of the SprNorm files (D:\Media\Disp\SprNorm<language>.bin and .dat, or the plain
// SprNorm.bin and .dat for the other languages): the .bin holds the sprite data, one entry
// per sprite, and the sprite tables; the .dat the textures and the models. A tree of
// sections, read in steps like the character icons (the states 4 and 5, 7 and 8, 0xD and
// 0xE, 0x10 and 0x11 fall through: the section of the pair is set in the first one).
// The models of the second section of the .dat are built over the data of the .bin, with a
// flag and a texture chosen by the index of the model: the first list of indexes (section
// of the heart-shaped and the other sprites that wait for the model interface) gets the flag 0x40,
// a second list the flag 2 and the draw kind 3, and the third gives the texture 1 and the
// kind 2 (or the kind 5). The indexes are the sprite numbers of the game.
// The section/entry assignments of the states 5, 8 and 0xE are written entry first (the
// order decides which register each reload of the uninitialized pair takes in the next
// state), and the model section of state 0x12 goes through a one-use local.
BOOL FileManager::readSprNorm() {
	char binPath[256];
	char datPath[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (SPRNORM->readState) {
	case 0:
		if (SPRNORM->loaded != NULL) {
			SPRNORM->readState = 0x14;
		} else {
			SPRNORM->pending = (SprNormFiles *)operator new(0x28);
			memset(SPRNORM->pending, 0, 0x28);
			SPRNORM->readState = 1;
		}
		break;
	case 1:
		switch (g_Language.Get()) {
		case eLANGUAGE_EN:
			strcpy(binPath, "D:\\Media\\Disp\\SprNorm1.bin");
			break;
		case eLANGUAGE_FR:
			strcpy(binPath, "D:\\Media\\Disp\\SprNorm2.bin");
			break;
		case eLANGUAGE_DE:
			strcpy(binPath, "D:\\Media\\Disp\\SprNorm3.bin");
			break;
		case eLANGUAGE_ES:
			strcpy(binPath, "D:\\Media\\Disp\\SprNorm4.bin");
			break;
		default:
			strcpy(binPath, "D:\\Media\\Disp\\SprNorm.bin");
		}
		if (this->BeginReadFromPath(binPath, &SPRNORM->fileBuf)) {
			SPRNORM->readState = 2;
		}
		break;
	case 2:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)SPRNORM->fileBuf);
			SPRNORM->nextSection = &((FileSection *)SPRNORM->fileBuf)->first;
			SPRNORM->readState = 4;
		}
		break;
	case 4:
		SPRNORM->readState = 5;
	case 5:
		SPRNORM->section = (FileSection *)SPRNORM->nextSection->offset;
		SPRNORM->nextSection = (FileSectionEntry *)SPRNORM->nextSection->next;
		RelocateSection(SPRNORM->section);
		entry = &SPRNORM->section->first;
		section = SPRNORM->section;
		SPRNORM->pending->data = (void **)operator new(section->count << 2);
		SPRNORM->readState = 6;
	case 6:
		for (UINT j = 0; j < section->count; j++) {
			if (entry->size != 0) {
				SPRNORM->pending->data[j] = (void *)entry->offset;
			} else {
				SPRNORM->pending->data[j] = NULL;
			}
			SPRNORM->pending->dataCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		SPRNORM->readState = 7;
		break;
	case 7:
		SPRNORM->readState = 8;
	case 8:
		SPRNORM->section = (FileSection *)SPRNORM->nextSection->offset;
		SPRNORM->nextSection = (FileSectionEntry *)SPRNORM->nextSection->next;
		RelocateSection(SPRNORM->section);
		entry = &SPRNORM->section->first;
		section = SPRNORM->section;
		SPRNORM->pending->sprites = (void **)operator new(section->count << 2);
		SPRNORM->readState = 9;
	case 9:
		for (UINT j = 0; j < section->count; j++) {
			if (entry->size != 0) {
				SPRNORM->pending->sprites[j] = (void *)entry->offset;
				RelocateEntries(SPRNORM->pending->sprites[j]);
			} else {
				SPRNORM->pending->sprites[j] = NULL;
			}
			SPRNORM->pending->spriteCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		SPRNORM->readState = 3;
		break;
	case 3:
		SPRNORM->pending->common = SPRNORM->fileBuf;
		SPRNORM->fileBuf = NULL;
		SPRNORM->readState = 10;
	case 10:
		switch (g_Language.Get()) {
		case eLANGUAGE_EN:
			strcpy(datPath, "D:\\Media\\Disp\\SprNorm1.dat");
			break;
		case eLANGUAGE_FR:
			strcpy(datPath, "D:\\Media\\Disp\\SprNorm2.dat");
			break;
		case eLANGUAGE_DE:
			strcpy(datPath, "D:\\Media\\Disp\\SprNorm3.dat");
			break;
		case eLANGUAGE_ES:
			strcpy(datPath, "D:\\Media\\Disp\\SprNorm4.dat");
			break;
		default:
			strcpy(datPath, "D:\\Media\\Disp\\SprNorm.dat");
		}
		if (this->BeginReadFromPath(datPath, &SPRNORM->fileBuf)) {
			SPRNORM->readState = 0xB;
		}
		break;
	case 0xB:
		if (this->CacheHeldFile()) {
			RelocateSection((FileSection *)SPRNORM->fileBuf);
			SPRNORM->nextSection = &((FileSection *)SPRNORM->fileBuf)->first;
			SPRNORM->readState = 0xD;
		}
		break;
	case 0xD:
		SPRNORM->readState = 0xE;
	case 0xE:
		SPRNORM->section = (FileSection *)SPRNORM->nextSection->offset;
		SPRNORM->nextSection = (FileSectionEntry *)SPRNORM->nextSection->next;
		RelocateSection(SPRNORM->section);
		entry = &SPRNORM->section->first;
		section = SPRNORM->section;
		SPRNORM->pending->textures = (DWORD *)operator new(section->count << 2);
		SPRNORM->readState = 0xF;
	case 0xF:
		for (UINT j = 0; j < section->count; j++) {
			if (entry->size != 0) {
				SPRNORM->pending->textures[j] = g_textureSlots.ParseTexture((void *)entry->offset);
			}
			SPRNORM->pending->textureCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		SPRNORM->readState = 0x10;
		break;
	case 0x10:
		SPRNORM->readState = 0x11;
	case 0x11:
		SPRNORM->section = (FileSection *)SPRNORM->nextSection->offset;
		SPRNORM->nextSection = (FileSectionEntry *)SPRNORM->nextSection->next;
		RelocateSection(SPRNORM->section);
		section = SPRNORM->section;
		entry = &section->first;
		SPRNORM->pending->models = (Progress **)operator new(section->count << 2);
		SPRNORM->readState = 0x12;
	case 0x12: {
		UINT total = 0;
		FileSectionEntry * sized = entry;
		for (UINT n = section->count; n > 0; n--) {
			if (sized->size != 0) {
				FileSection * model = (FileSection *)sized->offset;
				total += model->count;
			}
			sized = (FileSectionEntry *)sized->next;
		}
		g_drawFactory->CreateEntryList(total, 0, (CBufferEntryList * *)(CBufferEntryList **)&SPRNORM->pending->device);
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				void * nodes = (void *)(entry->offset + 0x10);
				RelocateModels((void *)entry->offset, nodes);
				SPRNORM->pending->models[i] = new Progress;
				switch (i) {
				case 5: case 6: case 7: case 8: case 9: case 0xB:
				case 0x1C: case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22: case 0x23:
				case 0x24: case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B:
				case 0x2C: case 0x2D: case 0x2E: case 0x2F: case 0x30: case 0x31: case 0x32: case 0x33:
				case 0x34: case 0x35: case 0x36: case 0x37: case 0x38:
				case 0x3A: case 0x3B: case 0x3C: case 0x3D: case 0x3E: case 0x3F: case 0x40: case 0x41:
				case 0x42: case 0x43: case 0x44: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49:
				case 0x4B: case 0x4C: case 0x4D: case 0x4E: case 0x4F: case 0x50: case 0x51: case 0x52:
				case 0x53: case 0x54: case 0x55: case 0x56: case 0x57: case 0x58: case 0x59: case 0x5A:
				case 0x5B: case 0x5C: case 0x5D: case 0x5E: case 0x5F: case 0x60: case 0x61: case 0x62:
				case 0x63: case 0x64: case 0x65: case 0x66: case 0x67: case 0x68:
				case 0x6C: case 0x6D: case 0x6E: case 0x6F: case 0x70: case 0x71: case 0x72: case 0x73:
				case 0x74: case 0x75: case 0x76: case 0x77: case 0x78: case 0x79: case 0x7A:
				case 0x7C: case 0x7D: case 0x7E: case 0x7F: case 0x80:
				case 0x94: case 0x95: case 0x97: case 0x98: case 0x99: case 0x9A: case 0x9B:
				case 0x9E:
				case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5: case 0xA6:
				case 0xF4: case 0xF5: case 0xF6: case 0xF7: case 0xF8: case 0xF9:
				case 0xFB: case 0xFC: case 0xFD: case 0x103:
					SPRNORM->pending->models[i]->flags &= ~0x40;
					SPRNORM->pending->models[i]->flags |= 0x40;
				}
				switch (i) {
				case 0x3A: case 0x90: case 0x96: case 0xFB: case 0xFC: case 0xFD: case 0x103:
					SPRNORM->pending->models[i]->flags &= ~2;
					SPRNORM->pending->models[i]->flags |= 2;
					SPRNORM->pending->models[i]->shaderIndex = 3;
				}
				SPRNORM->pending->models[i]->CreateShared(g_pMGameGLInterface, (CBufferEntryList *)SPRNORM->pending->device, (ProgressNode *)nodes);
				SPRNORM->pending->models[i]->partTextures = (UINT *)SPRNORM->pending->data[i];
				switch (i) {
				case 0: case 2: case 3: case 4: case 0xEE: case 0xF0:
					SPRNORM->pending->models[i]->stage1Key = SPRNORM->pending->textures[1];
					SPRNORM->pending->models[i]->drawMode = 2;
					break;
				case 0x3A: case 0xFB: case 0xFC: case 0xFD: case 0x103:
					SPRNORM->pending->models[i]->drawMode = 5;
				}
				SPRNORM->pending->models[i]->flags &= ~8;
				SPRNORM->pending->models[i]->flags &= ~1;
			} else {
				SPRNORM->pending->models[i] = NULL;
			}
			SPRNORM->pending->modelCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		SPRNORM->readState = 0x13;
		break;
	}
	case 0x13:
		SPRNORM->loaded = SPRNORM->pending;
		SPRNORM->pending = NULL;
		SPRNORM->readState = 0x14;
		virtualFree(SPRNORM->fileBuf);
		SPRNORM->fileBuf = NULL;
		goto done;
	case 0x14:
		if ((WORD)SPRNORM->readState != 0) {
			SPRNORM->readPending = FALSE;
			return TRUE;
		}
	done:
		SPRNORM->readPending = FALSE;
		return TRUE;
	}
	return FALSE;
}

extern UINT charIdToIcon_MAYBE[24];

extern ePLAYERCHARID someCharIdMapping[24];
