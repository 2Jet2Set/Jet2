/* JSRF Decompilation: JSRF/Files/CCacheBuilder.cpp
Object 0x00024C90-0x000252DF: CCacheBuilder with the global
functions that start, activate and deactivate it. The next object, from 0x000252E0, is the
core of FileManager (FileTypeReaders): CCacheBuilder calls its FileFree, FileQueue,
FileCheck, FileGet, FileExists and freeCurrentFile, and with those defined in this
object VC7 compiles the callers after them (see FileTypeReaders).
*/

#include <string.h>
#include "CCacheBuilder.hpp"
#include "../Event/ActSequence.hpp"
#include "Files.hpp"

void freeCurrentFile();

// Address: 0x00024C90
// Status: matching
CCacheBuilder::CCacheBuilder(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
	this->active = FALSE;
	this->cacheCounter1 = 0;
	this->cacheTableIndex = 0;
	this->state = eCACHESTATE_UNKNOWN;
	this->cacheTablePaths = NULL;
	this->cacheTableCnt = 0;
	this->cacheCounter2 = -1;
	memset(this->done, 0, sizeof(this->done));
}

// Address: 0x00025020
// Status: matching
// CCacheBuilder::`scalar_deleting_destructor', generated with the vtable of the
// constructor.

// Address: 0x00025040
// Status: matching
// checkCacheCheckpoint is called as a member (the original loads ecx with this before the call).
// The shapes that give the original's registers and layout: both searches are for loops (the
// do/while forms pool 9 and 1 in registers); the table search tests the bit of
// this->cacheTableIndex, not of the loop index (its load is hoisted, the count reloaded in the
// loop); case 1 tests active == 1 around the search; case 2 is an if/else whose else returns
// (VC7 moves that block behind case 3); the failures of cases 3, 4 and 7 each store
// eCACHESTATE_UNKNOWN and return (a shared reset label after the switch keeps 0 out of edi in
// cases 3 to 7).
void CCacheBuilder::Exec0Default() {
	switch (this->state) {
	case eCACHESTATE_UNKNOWN:
		if (this->active != 1) {
			return;
		}
		if (this->cacheCounter2 == this->cacheCounter1) {
			this->state = 1;
			this->cacheTableIndex++;
		} else {
			UINT tried;
			for (tried = 0; tried < 9; tried++) {
				if (!this->checkCacheCheckpoint(this->cacheCounter1)) {
					this->cacheCounter2 = this->cacheCounter1;
					this->cacheTableIndex = 0;
					if (this->cacheTablePaths != NULL) {
						FileFree((eFILETYPE)eFILETYPE_CACHE, 0);
					}
					this->cacheTablePaths = NULL;
					this->state = eCACHESTATE_PREPFILEMANAGER;
					return;
				}
				this->cacheCounter1++;
				if (this->cacheCounter1 >= 9) {
					this->cacheCounter1 = 0;
				}
			}
			if (tried == 9) {
				this->cacheCounter2 = 9;
				this->state = 5;
				return;
			}
		}
	case 1: {
		if (this->active == 1) {
			// Defect of the original: the test does not use the index that the loop
			// counts up, only the bit of the first one, so the loop either stops at
			// once or runs to the end of the table.
			UINT index;
			for (index = this->cacheTableIndex; index < this->cacheTableCnt; index++) {
				UINT word = this->cacheTableIndex / 32;
				UINT bit = this->cacheTableIndex - word * 32;
				if (((1 << bit) & this->done[this->cacheCounter2 * 8 + word]) == 0) {
					this->cacheTableIndex = index;
					this->state = eCACHESTATE_QUEUEFILE;
					break;
				}
			}
			if (index == this->cacheTableCnt) {
				this->state = 5;
			}
			return;
		}
		this->state = eCACHESTATE_UNKNOWN;
		return;
	}
	case eCACHESTATE_QUEUEFILE:
		if (!this->cacheTablePathExists(this->cacheTableIndex)) {
			if (!FileQueue((eFILETYPE)eFILETYPE_CACHETABLEENTRY, (UINT)this->cacheTablePaths[this->cacheTableIndex])) {
				return;
			}
			this->state = 3;
		} else {
			this->state = 4;
			return;
		}
	case 3:
		if (!FileCheck((eFILETYPE)eFILETYPE_CACHETABLEENTRY, 0)) {
			return;
		}
		if (FileGet((eFILETYPE)eFILETYPE_CACHETABLEENTRY, 0, 0, 0) == NULL) {
			this->state = eCACHESTATE_UNKNOWN;
			return;
		}
		this->state = 4;
		FileFree((eFILETYPE)eFILETYPE_CACHETABLEENTRY, 0);
	case 4:
		this->SetDoneBit(this->cacheTableIndex, 1);
		if (!this->IsTableDone()) {
			this->state = eCACHESTATE_UNKNOWN;
			return;
		}
		this->state = 5;
	case 5:
		if (!this->writeCacheCheckpoint()) {
			return;
		}
		if (this->cacheCounter2 != 9) {
			this->state = eCACHESTATE_UNKNOWN;
			this->cacheCounter1 = this->cacheCounter2 + 1;
			if (this->cacheCounter1 < 9) {
				return;
			}
			this->cacheCounter1 = 0;
			return;
		}
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		return;
	case eCACHESTATE_PREPFILEMANAGER:
		if (!FileQueue((eFILETYPE)eFILETYPE_CACHE, this->cacheCounter2)) {
			return;
		}
		this->state = eCACHESTATE_READCACHEFILE;
	case eCACHESTATE_READCACHEFILE: {
		if (!FileCheck((eFILETYPE)eFILETYPE_CACHE, 0)) {
			return;
		}
		SCacheTable * cacheTbl = (SCacheTable *)FileGet((eFILETYPE)eFILETYPE_CACHE, 0, 0, 0);
		if (cacheTbl != NULL) {
			this->cacheTableCnt = cacheTbl->count;
			this->cacheTablePaths = cacheTbl->paths;
			this->state = 1;
			return;
		}
		this->cacheCounter1++;
		if (this->cacheCounter1 >= 9) {
			this->cacheCounter1 = 0;
		}
		this->state = eCACHESTATE_UNKNOWN;
		return;
	}
	default:
		return;
	}
}

// Address: 0x00024CF0
// Status: matching
CCacheBuilder::~CCacheBuilder() {
	if (this->state == 3) {
		freeCurrentFile();
	}
	FileFree((eFILETYPE)eFILETYPE_CACHE, 0);
	this->cacheTablePaths = NULL;
}

// Address: 0x00024D60
// Status: matching
// Sets the done bit of a path of the table being worked on to value.
void CCacheBuilder::SetDoneBit(UINT cacheTableIndex, int value) {
	UINT word = cacheTableIndex / 32;
	UINT bit = cacheTableIndex - word * 32;
	this->done[this->cacheCounter2 * 8 + word] &= ~(1 << bit);
	this->done[this->cacheCounter2 * 8 + word] |= value << bit;
}

// Address: 0x00024DB0
// Status: matching
// The row (cacheCounter2 * 8) is written out at both uses as in 0x24D50; a row
// local swaps the operands of the first index lea and keeps a lea for the loop
// pointer (docs/smilebit.md).
// Whether every path of the table has its done bit. Defect of the original: the
// check of the words in front of the last one counts its index up from
// last - 1 and only stops at the first word that is not all ones, so it reads
// past the row when all of them are.
BOOL CCacheBuilder::IsTableDone() {
	UINT last = (this->cacheTableCnt - 1) / 32;
	int bit = this->cacheTableCnt - last * 32 - 1;
	if ((((1 << bit) * 2 - 2) | 1) != this->done[this->cacheCounter2 * 8 + last]) {
		return FALSE;
	}
	int n = last - 1;
	if (n >= 0) {
		DWORD * word = &this->done[this->cacheCounter2 * 8 + n];
		do {
			if (*word != 0xFFFFFFFF) {
				return FALSE;
			}
			n++;
			word++;
		} while (n >= 0);
	}
	return TRUE;
}

// Address: 0x00024E10
// Status: matching
// Whether the file of a path of the cache table is already on the Z: drive.
BOOL CCacheBuilder::cacheTablePathExists(UINT index) {
	char pathBuf[260];
	if (this->cacheTablePaths != NULL) {
		char * src = this->cacheTablePaths[index];
		char * dst = pathBuf;
		char c;
		do {
			c = *src;
			src++;
			*dst = c;
			dst++;
		} while (c != '\0');
		pathBuf[0] = 'Z';
		return FileExists(pathBuf) != 0;
	}
	return TRUE;
}

// Address: 0x00024E70
// Status: matching
// Quality: stand-in (the file flag is written as 0x20000000, which is FILE_FLAG_NO_BUFFERING)
// Creates the marker file of the table being worked on.
BOOL CCacheBuilder::writeCacheCheckpoint() {
	char pathBuf[260];
	if (this->cacheCounter2 != 9) {
		wsprintf(pathBuf, "Z:\\Media\\Cache\\JSRF_CACHE_COMPLETE%02d.CMP", this->cacheCounter2);
	} else {
		strcpy(pathBuf, "Z:\\Media\\Cache\\JSRF_CACHE_COMPLETE.CMP");
	}
	HANDLE f = CreateFile(pathBuf, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0x20000000, NULL);
	if (f != INVALID_HANDLE_VALUE) {
		CloseHandle(f);
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00024EF0
// Status: matching
BOOL CCacheBuilder::checkCacheCheckpoint(UINT checkpointId) {
	char pathBuf[260];
	if (checkpointId != 9) {
		wsprintf(pathBuf, "Z:\\Media\\Cache\\JSRF_CACHE_COMPLETE%02d.CMP", checkpointId);
	} else {
		strcpy(pathBuf, "Z:\\Media\\Cache\\JSRF_CACHE_COMPLETE.CMP");
	}
	return FileExists(pathBuf) != 0;
}

// Address: 0x00024F50
// Status: matching
void StartBuildCacheIfNeeded(CActSequence * lpSeq) {
	if (!FileExists("Z:\\Media\\Cache\\JSRF_CACHE_COMPLETE.CMP")) {
		if (g_lpActMan->GetAction(eACTID_CACHEBUILDER) == NULL) {
			new CCacheBuilder(lpSeq, eACTID_CACHEBUILDER, (eACTFLAG)0);
		}
	}
}

// Address: 0x00024FD0
// Status: matching
void activateCacheBuilder(UINT cacheCounter) {
	CCacheBuilder * cacheBuilder = (CCacheBuilder *)g_lpActMan->GetAction(eACTID_CACHEBUILDER);
	if (cacheBuilder != NULL) {
		cacheBuilder->active = TRUE;
		if (cacheCounter < 9) {
			cacheBuilder->cacheCounter1 = cacheCounter;
		}
	}
}

// Address: 0x00025000
// Status: matching
void deactivateCacheBuilder() {
	CCacheBuilder * cacheBuilder = (CCacheBuilder *)g_lpActMan->GetAction(eACTID_CACHEBUILDER);
	if (cacheBuilder != NULL) {
		cacheBuilder->active = FALSE;
	}
}
