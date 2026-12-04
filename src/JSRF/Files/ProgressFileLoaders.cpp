/* JSRF Decompilation: JSRF/Files/ProgressFileLoaders.cpp
Object 0x00033800-0x00033B3F: the file types 27 and 28 of FileManager
(empty types: one init for both, a check and a get each) and eFILETYPE_PROGRESS_MAYBE
(23): the Progress file A:\Media\Progress\Progress.dat, whose first three sections
become Progress objects and whose fourth is copied. Functions are in original
address order, and the callee BuildProgressObjects comes before its caller readProgress.

*/

#include <string.h>
#include "ProgressFileLoaders.hpp"

// Address: 0x00033800
// Status: matching
// Symbol: ?methodReturnTrue@FileManager@@QAEHI@Z
// The init of the file types 27 and 28: nothing to prepare, so the read is not
// started (the folded copy shared with the identical methods of other classes).
BOOL FileManager::methodReturnTrue(UINT id) {
	return TRUE;
}

// Address: 0x00033810
// Status: matching
// Quality: stand-in (the type's loaded flag is the second word of a member array)
// Check of the file type 27.
BOOL FileManager::CheckFile27(UINT id) {
	return this->file27Handles_MAYBE[1];
}

// Address: 0x00033820
// Status: matching
// Quality: stand-in (the type's loaded flag is the second word of a member array)
// Getter of the file type 27: its members, once it is set.
void * FileManager::GetFile27(UINT id, UINT y, UINT z) {
	if (this->file27Handles_MAYBE[1] != 0) {
		return this->file27Handles_MAYBE;
	}
	return NULL;
}

// Address: 0x00033840
// Status: matching
// Quality: stand-in (the type's loaded flag is the second word of a member array)
// Check of the file type 28.
BOOL FileManager::CheckFile28(UINT id) {
	return this->file28Handles_MAYBE[1];
}

// Address: 0x00033850
// Status: matching
// Quality: stand-in (the type's loaded flag is the second word of a member array)
// Getter of the file type 28: its members, once it is set.
void * FileManager::GetFile28(UINT id, UINT y, UINT z) {
	if (this->file28Handles_MAYBE[1] != 0) {
		return this->file28Handles_MAYBE;
	}
	return NULL;
}

// Address: 0x00033870
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Init of the Progress file: nothing read yet.
BOOL FileManager::initProgress(UINT id) {
	FileManagerProgress * self = (FileManagerProgress *)this;
	self->progressReadStatus = 0;
	return TRUE;
}

// Address: 0x00033890
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Check of the Progress file: whether it is read.
BOOL FileManager::checkProgress(UINT id) {
	FileManagerProgress * self = (FileManagerProgress *)this;
	return self->progressRead;
}

// Address: 0x000338A0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Getter of the Progress file: the three Progress objects and the table, once read.
void * FileManager::getProgress(UINT id, UINT y, UINT z) {
	FileManagerProgress * self = (FileManagerProgress *)this;
	if (self->progressRead != 0) {
		return self->progressObjects;
	}
	return NULL;
}

// Address: 0x000338C0
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Free function of the Progress file: forgets that it is read and deletes the table and
// the Progress objects.
void FileManager::freeProgress(UINT id) {
	FileManagerProgress * self = (FileManagerProgress *)this;
	self->progressRead = 0;
	if (self->progressTable != NULL) {
		operator delete(self->progressTable);
		self->progressTable = NULL;
	}
	for (UINT i = 0; i < 3; i++) {
		if (self->progressObjects[i] != NULL) {
			delete self->progressObjects[i];
			self->progressObjects[i] = NULL;
		}
	}
}

// Address: 0x00033920
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this, and the file's first entry at a bare + 0x10)
// Builds the objects of Progress.dat: the sections 0 to 2 each make a Progress (flag
// 0x40 set, drawn through the model interface), the section 3 is copied and its
// offsets relocated; an empty section leaves a null.
// The entry of each pass is taken from `next` at the top of the body (entry = next;
// next = ...): VC7 then enters the loop by a jump over that copy, as the original does.
// Advancing entry in the for increment or at the bottom reloads it there instead and
// swaps the registers of i and this.
void FileManager::BuildProgressObjects(void * fileBuf) {
	FileManagerProgress * self = (FileManagerProgress *)this;
	BYTE * file = (BYTE *)fileBuf;
	FileSectionEntry * next = (FileSectionEntry *)(file + 0x10);
	for (UINT i = 0; i < ((FileSection *)file)->count; i++) {
		FileSectionEntry * entry = next;
		next = (FileSectionEntry *)(file + entry->next);
		switch (i) {
		case 0:
		case 1:
		case 2:
			if (entry->size > 0) {
				FileSectionEntry * data = (FileSectionEntry *)(file + entry->offset + 0x10);
				RelocateModels(file + entry->offset, data);
				self->progressObjects[i] = new Progress;
				self->progressObjects[i]->flags &= ~0x40;
				self->progressObjects[i]->flags |= 0x40;
				self->progressObjects[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				self->progressObjects[i]->flags &= ~1;
				self->progressObjects[i]->flags &= ~8;
			} else {
				self->progressObjects[i] = NULL;
			}
			break;
		case 3: {
			UINT size = entry->size;
			if (size > 0) {
				self->progressTable = operator new(size);
				memcpy(self->progressTable, file + entry->offset, size);
				RelocateEntries(self->progressTable);
			} else {
				self->progressTable = NULL;
			}
		}
		}
	}
}

// Address: 0x00033A80
// Status: matching
// Quality: stand-in (FileManager's members reached through a view struct cast over this)
// Reader of the Progress file.
BOOL FileManager::readProgress() {
	FileManagerProgress * self = (FileManagerProgress *)this;
	char path[256];
	switch (self->progressReadStatus) {
	case 0:
		if (self->progressRead != 0) {
			return TRUE;
		}
		wsprintf(path, "A:\\Media\\Progress\\Progress.dat");
		if (!this->BeginReadFromPath(path, &self->progressBuf)) {
			return FALSE;
		}
		self->progressReadStatus = 1;
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->BuildProgressObjects(self->progressBuf);
		VirtualFree(self->progressBuf, 0, MEM_RELEASE);
		self->progressBuf = NULL;
		self->progressReadStatus = 2;
	case 2:
		self->progressRead = 1;
		return TRUE;
	}
	return FALSE;
}
