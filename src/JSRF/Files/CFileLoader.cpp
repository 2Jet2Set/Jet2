/* JSRF Decompilation: JSRF/Files/CFileLoader.cpp
Object 0x0007E0E0-0x0007E2ED: CFileLoader and the two
functions that look it up by its id. Functions are in original address order;
the scalar deleting destructor 0x0007E2D0 is generated with the vtable by the
constructor, which is inlined in AllocFileLoader.
*/

#include "CFileLoader.hpp"
#include "Files.hpp"

void freeCurrentFile();

// The files that CFileLoader queues, by index: type and id
// Address: 0x0020D438
static eFILETYPE g_fileLoaderTypes[12] = {
	eFILETYPE_TITLE, eFILETYPE_MISSIONBIN, eFILETYPE_MISSIONDAT, eFILETYPE_MISC,
	eFILETYPE_STAGEOBJ, eFILETYPE_EFFECT, eFILETYPE_PEOPLE, eFILETYPE_CAROBJ,
	eFILETYPE_STAGE1, eFILETYPE_STAGE2, eFILETYPE_MARKPRESSORTEX, eFILETYPE_MARKDEFAULT
};

// Address: 0x0020D468
static UINT g_fileLoaderIds[12] = {
	0, 0x5A, 0x5A, 0, 1, 1, 0, 1, 0x10000, 0x10000, 0, 0
};

// Address: 0x0007E0E0
// Status: matching
void CancelFileLoader() {
	CFileLoader * loader = (CFileLoader *)g_lpActMan->GetAction(eACTID_UNKNOWN_0x1DF3);
	if (loader != NULL) {
		loader->cancelRequested = 1;
	}
}

// Address: 0x0007E100
// Status: matching
BOOL IsFileLoaderNotAllocated() {
	return g_lpActMan->GetAction(eACTID_UNKNOWN_0x1DF3) == NULL;
}

// Address: 0x0007E120
// Status: matching
CFileLoader::~CFileLoader() {
	if (this->loadState == 1) {
		freeCurrentFile();
	}
}

// Address: 0x0007E180
// Status: matching
// Quality: stand-in (a test of this against NULL, folded away, keeps the two copies of the delete apart)
// The test of this is folded away, but the break it leaves keeps the last copy of the delete after the switch and
// stops the two copies merging.
void CFileLoader::Exec0Default() {
	switch (this->loadState) {
	case 0:
		if (this->cancelRequested == 1) break;
		if (!FileCheck(g_fileLoaderTypes[this->fileIndex], g_fileLoaderIds[this->fileIndex])) {
			if (!FileQueue(g_fileLoaderTypes[this->fileIndex], g_fileLoaderIds[this->fileIndex])) {
				return;
			}
			this->loadState = 1;
		} else {
			this->loadState = 2;
		}
	case 1:
		if (!FileCheck(g_fileLoaderTypes[this->fileIndex], g_fileLoaderIds[this->fileIndex])) {
			return;
		}
		this->loadState = 2;
	case 2:
		this->loadState = 0;
		if (++this->fileIndex < 12) {
			return;
		}
		if (this != NULL) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
			return;
		}
		break;
	default:
		return;
	}
	if (this != NULL) {
			this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		}
}

// Address: 0x0007E260
// Status: matching
void AllocFileLoader(CActBase * parent) {
	new CFileLoader(parent, eACTID_UNKNOWN_0x1DF3, eACTFLAG_NONE);
}

// Address: 0x0007E2D0
// Status: matching
// CFileLoader::`scalar_deleting_destructor', generated here with the
// vtable by the constructor inlined in AllocFileLoader.
