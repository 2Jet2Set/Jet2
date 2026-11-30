/* JSRF Decompilation: JSRF/FileTypeReaders.cpp
Object 0x000252E0-0x00029F4F and on (edges provisional; the end is not known): the core of
FileManager. A relocation helper for loaded files, FileManager::Exec0Default (runs the
reader of the file being read), the file queue and its global wrappers (FileQueue,
FileCheck, FileGet, FileFree, FileExists), the constructor, the read of one file into a
buffer (BeginReadFromPath and CacheHeldFile, which copies a disc file to the Z: drive),
the destructor, the cache table readers, and the readers of the car object files
(CarObj<id>.bin and .dat), the ending files and the enemy files (0x264A0 to 0x28B7F:
readEnemy, its free function, SetHorizontalNormals and the 23 initializers that point modelFlags at the
flags table of an enemy), and the first event functions (initEvent, checkEvent, the
getter and parseEventDatScene_LTCG, 0x28B80 to 0x29F4F). The event readers continue
after 0x29F50 (parseEventDat*, readEvent at 0x2AD60, which calls parseEventDatScene_LTCG
and so decides its register convention: it has to be a static function of the object).
The FileManager class is declared in FileManager.hpp, which is also the front of this
class' other objects; FileTypeReaders.hpp has the views of the members these readers use.

The car, ending and enemy readers are in this object because of the calls between them
(readEnding calls MakeTexHandles and KeepPlayDemo, ReadEnemyModels calls the static
ChooseStage1Operation defined before it) and because nothing in 0x264A0-0x284FA has an edge to the
neighbouring FileManager objects; no forward call proves it (a lower address calling a
higher one), so the boundary at 0x264A0 is by the continuity of the class only.

Edge from CCacheBuilder (CCacheBuilder): that class calls FileFree, FileQueue,
FileCheck, FileGet, FileExists and freeCurrentFile, which are defined here. VC7 compiles
a function after the functions of its unit that it calls, so the classes' functions would
not be in address order in one object (the destructor of CCacheBuilder, which calls
freeCurrentFile, came out after the FileManager functions); in two objects both are.

Literal order (not matching): the original .rdata holds the strings of each function in
reverse order of first use, with the vtable of FileManager between the constructor's
strings and "Z:\Media". readCacheTable and readDmCacheTable name literals that follow it.

The collision manager call of readCarObj and ReadEnemySections is CSysColiManager::RelocateTree
on g_collisionManager as CSysColiManager.hpp declares it.

Open: ChooseStage1Operation, whose register arguments (flags in eax, the Progress in ecx) the
compiler assigns the other way round (parameter order, int/USHORT/UINT flags, __fastcall,
__stdcall and permute.py all give flags in ecx); the static helpers RelocateSection and
FileCheck, which take the other scratch register for their first value.
*/

#include <string.h>
#include "FileTypeReaders.hpp"
#include "ActSequence.hpp"

void freeCurrentFile();
void RelocateSection(FileSection * file);
#define ENEMIES ((PeopleRecord *)this->enemyRecords)

// Address: 0x000252E0
// Status: matching
// The next offset is relocated in place and then read back (a local for the relocated
// value swaps the count and counter registers).
// Relocates a section of a loaded file (the layout of FileSection: a count at +4
// and entries from +0x10, each holding the offset of its data and of the next
// entry): both offsets become pointers.
void RelocateSection(FileSection * file) {
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		entry->offset += (UINT)file;
		entry->next += (UINT)file;
		entry = (FileSectionEntry *)entry->next;
	}
}

// Address: 0x00025310
// Status: matching
// Runs the reader of the file being read. A read that has not finished after
// 15 million ticks of the performance counter is reported as a disc problem.
void FileManager::Exec0Default() {
	if (this->readPending == 1 && this->currentFileType < eFILETYPE_NUM) {
		if (FileManager::fileReaders[this->currentFileType] != NULL &&
			!(this->*FileManager::fileReaders[this->currentFileType])()) {
			LARGE_INTEGER perfCount;
			QueryPerformanceCounter(&perfCount);
			g_timer.calculateElapsedTime(&perfCount, this->perfCount2, perfCount);
			if (perfCount.u.HighPart < 0) {
				return;
			}
			if (perfCount.u.HighPart <= 0 && perfCount.u.LowPart < 15000000) {
				return;
			}
			ShowProblemWithDisc();
			return;
		}
		this->readPending = 0;
	}
}

// Address: 0x00025390
// Status: matching
// Starts a file of the type: its init function in the table prepares the read.
// One result variable and a single return give the original's lazy pushes.
BOOL FileManager::QueueFile(eFILETYPE FileType, UINT dwFileId) {
	BOOL result;
	if (this->readPending == 0) {
		if ((UINT)FileType < eFILETYPE_NUM) {
			if (FileManager::fileInitializers[FileType] != NULL) {
				if ((this->*FileManager::fileInitializers[FileType])(dwFileId)) {
					this->currentFileType = FileType;
					this->currentFileId = dwFileId;
					this->readAttempts = 0;
					this->readPending = 1;
				}
				QueryPerformanceCounter(&this->perfCount2);
			} else {
				this->readPending = 0;
			}
		}
		result = TRUE;
	} else {
		result = FALSE;
	}
	return result;
}

// Address: 0x00025400
// Status: matching
// Finishes the read BeginReadFromPath started. A file that came from the disc
// is written to the Z: drive (to a ~ file first, which stays until the copy is
// done), so the next read finds it there.
BOOL FileManager::CacheHeldFile() {
	char pathBuf[260];
	if (this->pathFilePending != 0) {
		if (this->pathFileOverlapped.Internal != 0x103) {
			CloseHandle(this->file);
			if (this->tempFileExists == 0) {
				if (this->pathFileShouldBeCached != 0) {
					char * thisPath = this->unknownPathBuffer;
					*thisPath = 'Z';
					char * src = thisPath;
					char c;
					do {
						c = *src;
						src[pathBuf - thisPath] = c;
						src++;
					} while (c != '\0');
					strcat(pathBuf, "~");
					HANDLE file = CreateFile(pathBuf, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0x80, NULL);
					this->file = file;
					if (file != INVALID_HANDLE_VALUE) {
						CloseHandle(file);
						file = CreateFile(thisPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0x60000000, NULL);
						this->file = file;
						if (file != INVALID_HANDLE_VALUE) {
							DWORD sectorMask = XGetDiskSectorSize("D:\\") - 1;
							DWORD writeSize = (this->fileSize + sectorMask) & ~sectorMask;
							BOOL writeOk = WriteFile(this->file, *this->pathFileBuf, writeSize, NULL, &this->pathFileOverlapped);
							DWORD status = GetLastError();
							if (writeOk != 0 || status == 0x3E5) {
								this->tempFileExists = 1;
								return FALSE;
							}
						}
					}
				}
			}
			if (this->tempFileExists != 0) {
				char * thisPath = this->unknownPathBuffer;
				int diff = pathBuf - thisPath;
				char c;
				do {
					c = *thisPath;
					thisPath[diff] = c;
					thisPath++;
				} while (c != '\0');
				strcat(pathBuf, "~");
				DeleteFile(pathBuf);
				this->tempFileExists = 0;
			}
			this->pathFilePending = 0;
		} else {
			LARGE_INTEGER perfCount;
			QueryPerformanceCounter(&perfCount);
			g_timer.calculateElapsedTime(&perfCount, this->pathFilePerfCount, perfCount);
			if (perfCount.u.HighPart >= 0 && (perfCount.u.HighPart > 0 || perfCount.u.LowPart >= 15000000)) {
				ShowProblemWithDisc();
			}
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x000255C0
// Status: matching
// Gives up the read: closes the file and deletes the Z: file and its ~ file.
void FileManager::AbandonRead() {
	char pathBuf[260];
	if (this->pathFilePending != 0) {
		CloseHandle(this->file);
		if (this->tempFileExists != 0) {
			char * fname = this->unknownPathBuffer;
			char * src = fname;
			char c;
			do {
				c = *src;
				src[pathBuf - fname] = c;
				src++;
			} while (c != '\0');
			strcat(pathBuf, "~");
			DeleteFile(fname);
			DeleteFile(pathBuf);
			this->tempFileExists = 0;
		}
		this->pathFilePending = 0;
	}
}

// Address: 0x00025640
// Status: matching
// Makes a directory on the Z: drive from a D: (or A:) path.
BOOL FileManager::CacheCreateDirectory(char * lpcPath) {
	char pathNameCache[260];
	int diff = pathNameCache - lpcPath;
	char c;
	do {
		c = *lpcPath;
		lpcPath[diff] = c;
		lpcPath++;
	} while (c != '\0');
	pathNameCache[0] = 'Z';
	return CreateDirectory(pathNameCache, NULL);
}

// Address: 0x00025680
// Status: matching
BOOL IsReadPending() {
	FileManager * fileManager = (FileManager *)g_lpActMan->GetAction(eACTID_FILEMANAGER);
	return fileManager->readPending;
}

// Address: 0x000256A0
// Status: matching
BOOL FileQueue(eFILETYPE fileType, UINT id) {
	FileManager * fileManager = (FileManager *)g_lpActMan->GetAction(eACTID_FILEMANAGER);
	return fileManager->QueueFile(fileType, id);
}

// Address: 0x000256C0
// Status: matching
// A single result variable (one return) gives the original's register choice.
BOOL FileCheck(eFILETYPE fileType, UINT id) {
	int result;
	FileManager * fileManager = (FileManager *)g_lpActMan->GetAction(eACTID_FILEMANAGER);
	if ((UINT)fileType < eFILETYPE_NUM) {
		FileChecker checker = FileManager::fileCheckers[fileType];
		if (checker) {
			result = (fileManager->*checker)(id);
		} else {
			result = TRUE;
		}
	} else {
		result = FALSE;
	}
	return result;
}

// Address: 0x00025700
// Status: matching
void * FileGet(eFILETYPE fileType, UINT id, UINT unknown3, UINT unknown4) {
	FileManager * fileManager = (FileManager *)g_lpActMan->GetAction(eACTID_FILEMANAGER);
	if ((UINT)fileType < eFILETYPE_NUM && FileManager::fileGetters[fileType] != NULL) {
		return (fileManager->*FileManager::fileGetters[fileType])(id, unknown3, unknown4);
	}
	return NULL;
}

// Address: 0x00025740
// Status: matching
void FileFree(eFILETYPE fileType, UINT id) {
	FileManager * fileManager = (FileManager *)g_lpActMan->GetAction(eACTID_FILEMANAGER);
	if ((UINT)fileType < eFILETYPE_NUM && FileManager::fileFreers[fileType] != NULL) {
		(fileManager->*FileManager::fileFreers[fileType])(id);
	}
}

// Address: 0x00025770
// Status: matching
BOOL FileExists(char * path) {
	WIN32_FIND_DATA wfd;
	HANDLE search = FindFirstFile(path, &wfd);
	if (search != INVALID_HANDLE_VALUE) {
		CloseHandle(search);
		return TRUE;
	}
	return FALSE;
}

// Address: 0x000257B0
// Status: matching
UINT GetReadAttempts() {
	FileManager * fileManager = (FileManager *)g_lpActMan->GetAction(eACTID_FILEMANAGER);
	return fileManager->readAttempts;
}

// Makes the Z: copy of a D: or A: directory path (the inlined loop of the
// constructor, the literal is indexed directly).
inline void makeCacheDirectory(const char * path) {
	char pathBuf[260];
	int i = 0;
	char c;
	do {
		c = path[i];
		pathBuf[i] = c;
		i++;
	} while (c != '\0');
	pathBuf[0] = 'Z';
	CreateDirectory(pathBuf, NULL);
}

// Address: 0x000257D0
// Status: matching
FileManager::FileManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
	this->readPending = 0;
	this->pathFilePending = 0;
	this->tempFileExists = 0;
	this->pathFileBuf = NULL;
	this->file = NULL;
	this->readAttempts = 0;
	CreateDirectory("Z:\\Media", NULL);
	this->CacheCreateDirectory("D:\\Media\\Mission\\");
	this->missionBins = NULL;
	this->ptrToNextOfLastMissionBin = &this->missionBins;
	this->missionDats = NULL;
	this->missionDatsTail = &this->missionDats;
	this->missionList_MAYBE = NULL;
	this->missionListTail_MAYBE = &this->missionList_MAYBE;
	this->CacheCreateDirectory("D:\\Media\\Stage\\");
	this->characters = NULL;
	this->ptrToNextOfLastCharacter = &this->characters;
	this->sharedAnims = NULL;
	this->ptrToNextOfLastSharedAnims = &this->sharedAnims;
	this->commonSoundUsers = 0;
	for (int i = 0; i < 0x18; i++) {
		this->playerSoundUsers[i] = 0;
	}
	makeCacheDirectory("D:\\Media\\Player\\");
	memset(this->enemyRecords, 0, sizeof(this->enemyRecords));
	makeCacheDirectory("D:\\Media\\Enemy\\");
	memset(this->peopleRecords, 0, sizeof(this->peopleRecords));
	this->peopleSound = NULL;
	makeCacheDirectory("D:\\Media\\People\\");
	this->eventBin = 0;
	for (int i = 0; i < 300; i++) {
		this->events[i] = 0;
		this->eventFiles[i] = 0;
		this->eventLoaded[i] = 0;
	}
	makeCacheDirectory("D:\\Media\\Event\\");
	makeCacheDirectory("D:\\Media\\Event\\Event\\");
	this->eventFlag_MAYBE = 0;
	this->talkEvents_MAYBE = 0;
	makeCacheDirectory("D:\\Media\\Event\\");
	makeCacheDirectory("D:\\Media\\Event\\TalkEvent\\");
	this->miscFiles = NULL;
	this->miscFilesLoading = NULL;
	this->miscDat = NULL;
	makeCacheDirectory("D:\\Media\\Misc\\");
	this->fontLoaded = 0;
	this->fontFreshLoad_MAYBE = 0;
	for (int i = 0; i < 6; i++) {
		this->fontTextures[i] = 0;
	}
	this->soundBankList_MAYBE = NULL;
	this->soundBankListTail_MAYBE = &this->soundBankList_MAYBE;
	this->stageObjRead_MAYBE = 0;
	this->stageObjLoaded_MAYBE = 0;
	this->stageObjFlag_MAYBE = 0;
	this->stageObjCount_MAYBE = 0;
	makeCacheDirectory("D:\\Media\\StgObj\\");
	this->stageObjState_MAYBE = 0;
	this->stageObjIndex_MAYBE = 0;
	this->stageObjTotal_MAYBE = 0;
	this->stageObjWaiting_MAYBE = 0;
	makeCacheDirectory("D:\\Media\\Disp\\");
	this->carObjectList = NULL;
	this->carObjectListTail = &this->carObjectList;
	this->dispList_MAYBE = NULL;
	this->dispListTail_MAYBE = &this->dispList_MAYBE;
	this->carObjectPending = 0;
	this->carObjectCur = 0;
	this->carObjectFile = 0;
	this->carObjectSubState_MAYBE = 0;
	this->dispFlag4_MAYBE = 0;
	this->dispFlag1_MAYBE = 0;
	this->dispFlag3_MAYBE = 0;
	this->dispFlag2_MAYBE = 0;
	makeCacheDirectory("D:\\Media\\Disp\\");
	makeCacheDirectory("D:\\Media\\Disp\\charicon\\");
	this->charIconList_MAYBE = NULL;
	this->charIconListTail_MAYBE = &this->charIconList_MAYBE;
	this->charIconCount2_MAYBE = 0;
	this->charIconFlag_MAYBE = 0;
	this->charIconFlag2_MAYBE = 0;
	this->charIconCount_MAYBE = 0;
	makeCacheDirectory("D:\\Media\\Disp\\");
	makeCacheDirectory("D:\\Media\\Disp\\map\\");
	this->SetupEffectDirectories();
	this->garageList = NULL;
	this->garageListTail = &this->garageList;
	this->garageCur = 0;
	this->garageReady = 0;
	this->garageFile = 0;
	this->garageSubState_MAYBE = 0;
	makeCacheDirectory("D:\\Media\\Garage\\");
	memset(this->garageHandles_MAYBE, 0, sizeof(this->garageHandles_MAYBE));
	makeCacheDirectory("A:\\Media\\Title\\");
	memset(this->endingSlots_MAYBE, 0, sizeof(this->endingSlots_MAYBE));
	this->endingFlag_MAYBE = 0;
	this->endingFlag2_MAYBE = 0;
	memset(this->endingHandles_MAYBE, 0, sizeof(this->endingHandles_MAYBE));
	makeCacheDirectory("A:\\Media\\Progress\\");
	memset(this->markBinHandles_MAYBE, 0, 16 * sizeof(DWORD)); // up to markRead
	makeCacheDirectory("A:\\Media\\Mark\\");
	memset(this->markTexHandles_MAYBE, 0, sizeof(this->markTexHandles_MAYBE));
	makeCacheDirectory("Z:\\Media\\Mark\\DEFAULT\\");
	memset(&this->tagFile, 0, 3 * sizeof(DWORD)); // tagFile, tagDone, multiplayer
	memset(&this->markDefaultFile, 0, 3 * sizeof(DWORD)); // markDefaultFile, markDefaultDone, markDefaultIndex
	makeCacheDirectory("Z:\\Media\\Mark\\DEFAULT\\");
	memset(this->file27Handles_MAYBE, 0, sizeof(this->file27Handles_MAYBE));
	memset(this->file28Handles_MAYBE, 0, sizeof(this->file28Handles_MAYBE));
	this->cacheTableEntryReadDone = 0;
	this->cacheTableEntryBuf = NULL;
	this->cacheTableFileBuf = NULL;
	this->cacheTableRead = 0;
	this->dmCacheTableBuffer = NULL;
	this->dmCacheTableRead = 0;
	makeCacheDirectory("D:\\Media\\Cache\\");
}

// Address: 0x00025DD0
// Status: matching
// Starts the read of a file into a new buffer. A D: file is looked up on the Z:
// drive first: if the ~ file of an unfinished copy is there, both are deleted
// (the file is read from the disc again and copied again), otherwise the
// finished copy is read if there is one. An A: file is read from D:. The path
// copies are the strcpy intrinsic (hand-written byte loops fold the destination
// offset differently).
BOOL FileManager::BeginReadFromPath(char * filePath, void ** buf) {
	char pathTemp[260];
	char pathFinal[260];
	WIN32_FIND_DATA wfd;
	DWORD readSize;
	this->pathFileBuf = buf;
	if (this->pathFilePending == 0) {
		if (*filePath == 'D') {
			strcpy(this->unknownPathBuffer, filePath);
			strcpy(pathFinal, filePath);
			pathFinal[0] = 'Z';
			strcpy(pathTemp, pathFinal);
			strcat(pathTemp, "~");
			this->pathFileShouldBeCached = 1;
			HANDLE find = FindFirstFile(pathTemp, &wfd);
			if (find == INVALID_HANDLE_VALUE) {
				HANDLE file = CreateFile(pathFinal, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0x60000000, NULL);
				this->file = file;
				if (file != INVALID_HANDLE_VALUE) {
					readSize = GetFileSize(file, NULL);
					this->pathFileShouldBeCached = 0;
					goto opened;
				}
			} else {
				CloseHandle(find);
				DeleteFile(pathFinal);
				DeleteFile(pathTemp);
			}
		} else {
			this->pathFileShouldBeCached = 0;
		}
		{
			strcpy(pathTemp, filePath);
			if (pathTemp[0] == 'A') {
				pathTemp[0] = 'D';
			}
			HANDLE file = CreateFile(pathTemp, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0x60000000, NULL);
			this->file = file;
			if (file != INVALID_HANDLE_VALUE) {
				this->fileSize = GetFileSize(file, NULL);
				DWORD sectorMask = XGetDiskSectorSize("D:\\") - 1;
				readSize = (this->fileSize + sectorMask) & ~sectorMask;
			}
		}
opened:
		if (this->file != INVALID_HANDLE_VALUE) {
			*this->pathFileBuf = VirtualAlloc(NULL, readSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
			if (*this->pathFileBuf != NULL) {
				memset(&this->pathFileOverlapped, 0, sizeof(this->pathFileOverlapped));
				BOOL readOk = ReadFile(this->file, *this->pathFileBuf, readSize, NULL, &this->pathFileOverlapped);
				DWORD lastError = GetLastError();
				if (readOk != 0 || lastError == 0x3E5) {
					this->pathFilePending = 1;
					this->readAttempts = 0;
					QueryPerformanceCounter(&this->pathFilePerfCount);
					return TRUE;
				}
				virtualFree(*this->pathFileBuf);
				*this->pathFileBuf = NULL;
			}
			CloseHandle(this->file);
		}
		this->readAttempts++;
	}
	return FALSE;
}

// Address: 0x00026010
// Status: matching
void initFileManager(CActRoot * parent) {
	if (g_lpActMan->GetAction(eACTID_FILEMANAGER) == NULL) {
		new FileManager(parent, eACTID_FILEMANAGER, (eACTFLAG)0);
	}
}

// Address: 0x00026080
// Status: matching
void freeCurrentFile() {
	FileManager * fileManager = (FileManager *)g_lpActMan->GetAction(eACTID_FILEMANAGER);
	if (fileManager->readPending == 1) {
		fileManager->AbandonRead();
		if (fileManager->currentFileType < eFILETYPE_NUM) {
			if (FileManager::fileFreers[fileManager->currentFileType] != NULL) {
				(fileManager->*FileManager::fileFreers[fileManager->currentFileType])(fileManager->currentFileId);
			}
			fileManager->readPending = 0;
		}
	}
}

// Address: 0x000260D0
// Status: matching
FileManager::~FileManager() {
	if (this->readPending == 1) {
		this->AbandonRead();
		if (this->currentFileType < eFILETYPE_NUM) {
			UINT id = this->currentFileId;
			if (FileManager::fileFreers[this->currentFileType] != NULL) {
				(this->*FileManager::fileFreers[this->currentFileType])(id);
			}
			this->readPending = 0;
		}
	}
}

// Address: 0x00026150
// Status: matching
// FileManager::`scalar_deleting_destructor', generated with the vtable of the
// constructor.

// Address: 0x001EC068
FileInitializer FileManager::fileInitializers[33] = {
	(FileInitializer)&FileManager::initMissionBin, (FileInitializer)&FileManager::initCurrentPlayer, (FileInitializer)&FileManager::initPlayer,
	(FileInitializer)&FileManager::initStage_MAYBE1, (FileInitializer)&FileManager::initStage_MAYBE2, (FileInitializer)&FileManager::initEnemy,
	(FileInitializer)&FileManager::initStageObj, (FileInitializer)&FileManager::initCarObj, (FileInitializer)&FileManager::initTalkEvent,
	(FileInitializer)&FileManager::initEvent, (FileInitializer)&FileManager::initSprNorm, (FileInitializer)&FileManager::initMisc,
	(FileInitializer)&FileManager::initPeople, (FileInitializer)&FileManager::initCharIcon, (FileInitializer)&FileManager::initEffect,
	(FileInitializer)&FileManager::initMap, (FileInitializer)&FileManager::initCurrentCharIcon_MAYBE, (FileInitializer)&FileManager::initMarkFontOrDefault,
	(FileInitializer)&FileManager::initGarage, (FileInitializer)&FileManager::initMark, (FileInitializer)&FileManager::initTitle,
	(FileInitializer)&FileManager::initEnding, (FileInitializer)&FileManager::initLogo, (FileInitializer)&FileManager::initProgress,
	(FileInitializer)&FileManager::initMarkTex, (FileInitializer)&FileManager::initMarkPressOrTex, (FileInitializer)&FileManager::initMarkDefault,
	(FileInitializer)&FileManager::methodReturnTrue, (FileInitializer)&FileManager::methodReturnTrue, (FileInitializer)&FileManager::initMissionDat,
	(FileInitializer)&FileManager::initCacheTableEntry, (FileInitializer)&FileManager::initCache, (FileInitializer)&FileManager::initDmCacheTable,
};

// Address: 0x001EC0F0
FileReader FileManager::fileReaders[33] = {
	(FileReader)&FileManager::readMissionBin, (FileReader)&FileManager::readCurrentPlayer, (FileReader)&FileManager::readPlayer,
	(FileReader)&FileManager::readStage_MAYBE1, (FileReader)&FileManager::readStage_MAYBE2, (FileReader)&FileManager::readEnemy,
	(FileReader)&FileManager::readStageObj, (FileReader)&FileManager::readCarObj, (FileReader)&FileManager::readTalkEvent,
	(FileReader)&FileManager::readEvent, (FileReader)&FileManager::readSprNorm, (FileReader)&FileManager::readMisc,
	(FileReader)&FileManager::readPeople, (FileReader)&FileManager::readCharIcon, (FileReader)&FileManager::readEffect,
	(FileReader)&FileManager::readMap, (FileReader)&FileManager::readCurrentCharIcon_MAYBE, (FileReader)&FileManager::readMarkFontOrDefault,
	(FileReader)&FileManager::readGarage, (FileReader)&FileManager::readMark, (FileReader)&FileManager::readTitle,
	(FileReader)&FileManager::readEnding, (FileReader)&FileManager::readLogo, (FileReader)&FileManager::readProgress,
	(FileReader)&FileManager::readMarkTex, (FileReader)&FileManager::readMarkPressOrTex, (FileReader)&FileManager::readMarkDefault,
	(FileReader)&FileManager::methodReturn0, (FileReader)&FileManager::methodReturn0, (FileReader)&FileManager::readMissionDat,
	(FileReader)&FileManager::readCacheTableEntry, (FileReader)&FileManager::readCacheTable, (FileReader)&FileManager::readDmCacheTable,
};

// Address: 0x001EC178
FileChecker FileManager::fileCheckers[33] = {
	(FileChecker)&FileManager::checkMissionBin, (FileChecker)&FileManager::checkCurrentPlayer, (FileChecker)&FileManager::checkPlayer,
	(FileChecker)&FileManager::checkStage_MAYBE1, (FileChecker)&FileManager::checkStage_MAYBE2, (FileChecker)&FileManager::checkEnemy,
	(FileChecker)&FileManager::checkStageObj, (FileChecker)&FileManager::checkCarObj, (FileChecker)&FileManager::checkTalkEvent,
	(FileChecker)&FileManager::checkEvent, (FileChecker)&FileManager::checkSprNorm, (FileChecker)&FileManager::checkMisc,
	(FileChecker)&FileManager::checkPeople, (FileChecker)&FileManager::checkCharIcon, (FileChecker)&FileManager::checkEffect,
	(FileChecker)&FileManager::checkMap, (FileChecker)&FileManager::checkCurrentCharIcon_MAYBE, (FileChecker)&FileManager::checkMarkFontOrDefault,
	(FileChecker)&FileManager::checkGarage, (FileChecker)&FileManager::checkMark, (FileChecker)&FileManager::checkTitle,
	(FileChecker)&FileManager::checkEnding, (FileChecker)&FileManager::checkLogo, (FileChecker)&FileManager::checkProgress,
	(FileChecker)&FileManager::checkMarkTex, (FileChecker)&FileManager::checkMarkPressOrTex, (FileChecker)&FileManager::checkMarkDefault,
	(FileChecker)&FileManager::CheckFile27, (FileChecker)&FileManager::CheckFile28, (FileChecker)&FileManager::checkMissionDat,
	(FileChecker)&FileManager::checkCacheTableEntry, (FileChecker)&FileManager::checkCacheTable, (FileChecker)&FileManager::checkDmCacheTable,
};

// Address: 0x001EC200
FileGetter FileManager::fileGetters[33] = {
	(FileGetter)&FileManager::getMissionBin, (FileGetter)&FileManager::getCurrentPlayer, (FileGetter)&FileManager::getPlayer,
	(FileGetter)&FileManager::getStage_MAYBE1, (FileGetter)&FileManager::getStage_MAYBE2, (FileGetter)&FileManager::getEnemy,
	(FileGetter)&FileManager::getStageObj, (FileGetter)&FileManager::getCarObj, (FileGetter)&FileManager::getTalkEvent,
	(FileGetter)&FileManager::getEvent, (FileGetter)&FileManager::getSprNorm, (FileGetter)&FileManager::getMisc,
	(FileGetter)&FileManager::getPeople, (FileGetter)&FileManager::getCharIcon, (FileGetter)&FileManager::getEffect,
	(FileGetter)&FileManager::getMap, (FileGetter)&FileManager::getCurrentCharIcon_MAYBE, (FileGetter)&FileManager::getMarkFontOrDefault,
	(FileGetter)&FileManager::getGarage, (FileGetter)&FileManager::getMark, (FileGetter)&FileManager::getTitle,
	(FileGetter)&FileManager::getEnding, (FileGetter)&FileManager::getLogo, (FileGetter)&FileManager::getProgress,
	(FileGetter)&FileManager::getMarkTex, (FileGetter)&FileManager::getMarkPressOrTex, (FileGetter)&FileManager::getMarkDefault,
	(FileGetter)&FileManager::GetFile27, (FileGetter)&FileManager::GetFile28, (FileGetter)&FileManager::getMissionDat,
	(FileGetter)&FileManager::getCacheTableEntry, (FileGetter)&FileManager::getCacheTable, (FileGetter)&FileManager::getDmCacheTable,
};

// Address: 0x001EC288
FileFreer FileManager::fileFreers[33] = {
	(FileFreer)&FileManager::freeMissionBin, (FileFreer)&FileManager::freeCurrentPlayer, (FileFreer)&FileManager::freePlayer,
	(FileFreer)&FileManager::freeStage_MAYBE1, (FileFreer)&FileManager::freeStage_MAYBE2, (FileFreer)&FileManager::freeEnemy,
	(FileFreer)&FileManager::freeStageObj, (FileFreer)&FileManager::freeCarObj, (FileFreer)&FileManager::freeTalkEvent,
	(FileFreer)&FileManager::freeEvent, (FileFreer)&FileManager::freeSprNorm, (FileFreer)&FileManager::freeMisc,
	(FileFreer)&FileManager::freePeople, (FileFreer)&FileManager::freeCharIcon, (FileFreer)&FileManager::freeEffect,
	(FileFreer)&FileManager::freeMap, (FileFreer)&FileManager::freeCurrentCharIcon_MAYBE, (FileFreer)&FileManager::freeMarkFontOrDefault,
	(FileFreer)&FileManager::freeGarage, (FileFreer)&FileManager::freeMark, (FileFreer)&FileManager::freeTitle,
	(FileFreer)&FileManager::freeEnding, (FileFreer)&FileManager::freeLogo, (FileFreer)&FileManager::freeProgress,
	(FileFreer)&FileManager::freeMarkTex, (FileFreer)&FileManager::Nop1Arg, (FileFreer)&FileManager::freeMarkDefault,
	(FileFreer)&FileManager::Nop1Arg, (FileFreer)&FileManager::Nop1Arg, (FileFreer)&FileManager::freeMissionDat,
	(FileFreer)&FileManager::freeCacheTableEntry, (FileFreer)&FileManager::freeCacheTable, (FileFreer)&FileManager::freeDmCacheTable_MAYBE,
};

