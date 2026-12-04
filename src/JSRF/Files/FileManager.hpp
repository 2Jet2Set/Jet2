/* JSRF Decompilation: JSRF/Files/FileManager.hpp
Types of the object at 0x0002E740-0x00030D63: the loaders for the graffiti menu files (the Mark files of
FileManager::readMark), the loader for the Misc files, and the mission file
(Bin and Dat) readers of FileManager.

FileManager (0x1920 bytes) continues in other objects; this header declares
the members these functions use, by file name where the member holds a file,
and by offset otherwise.
*/

#ifndef FILEMANAGER_HPP
#define FILEMANAGER_HPP

#include "../Event/Action.hpp"
#include "../Hud/Timer.hpp" // Progress, RelocateCameraMotion, RelocateModels, RelocateEntries
#include "CCacheBuilder.hpp" // SCacheTable
#include "../Core/CBatchBuffer.hpp" // CBatchBuffer, BatchDrawRecord (after CLensFlare.hpp, see the note there)
#include <xtl.h>
#include "Files.hpp"
#include "../Mission/CGizaProgress_MAYBE.hpp"

// File sections ///////////////////////////////////////////////////////////////

// The Mark and Misc files are trees of sections. A section starts with a
// header (the count at +4) and its first entry at +0x10; every entry holds the
// offset of its data and the offset of the next entry, both from the start of
// the section that holds the entry, and the size of the data (0: no data).
// The loaders walk the entries and replace the offsets by pointers.
struct FileSectionEntry {
	UINT offset;  // 0x00
	UINT next;    // 0x04
	UINT size;    // 0x08
	UINT unused_0x0C;
};
struct FileSection {
	UINT             unused_0x00;
	UINT             count; // 0x04
	UINT             unused_0x08;
	UINT             unused_0x0C;
	FileSectionEntry first; // 0x10
};

// Graffiti menu ///////////////////////////////////////////////////////////////

// The part of CGraffitiMenu (the object with the id
// eACTID_GRAFFITIMENU) that the Mark loaders fill: pointers into the loaded
// files and the objects built from them. Only the members written here are
// named, by offset.
// Layout: stand-in (a second declaration of CGraffitiMenu, with only the loaders' members and pads sized as differences of offsets)
struct GraffitiMenuFiles : CActBase {
	BYTE      pad_0x44[0x49C - 0x44];
	DWORD     textureHandles77[80]; // tex_xxx.dat: texture handles of the entries 0x77 to 0xC6
	DWORD     textureHandles27[80]; // those of the entries 0x27 to 0x76
	DWORD     textureHandlesMisc_MAYBE[14];
	DWORD     textureHandleEntry1A; // those of the entries 0x1A, 0xD, 0x25 and 1 (in that order)
	DWORD     textureHandleEntryD;
	DWORD     textureHandleEntry25;
	DWORD     textureHandleEntry1;
	DWORD     textureHandlesOther[80]; // those of the other entries
	BYTE      pad_0x8A4[0x1140 - 0x8A4];
	void *    font1Models[370];   // 0x1140, font1.bin
	Progress * font1Progress[370]; // 0x1708, font1.dat
	Progress * font1Progress2[370]; // 0x1CD0
	void *    modelBin[128];      // 0x2298, model.bin (SetModelBins)
	Progress * modelProgress[128]; // 0x2498, model.dat (BuildModelProgress)
	void *    motionDat[5];       // 0x2698
	void *    keyboard1Bin[70];   // 0x26AC
	void *    keyboard2Bin[70];   // 0x27C4
	Progress * keyboard1Progress[70]; // 0x28DC, keyboard1.dat (BuildKeyboard1Progress)
	void *    wallBin[12];        // 0x29F4, wall.bin (SetWallBins)
	Progress * wallProgress[12];  // 0x2A24, wall.dat (BuildWallProgress)
	void *    listBin[137];       // 0x2A54, List.bin (SetListBins)
	Progress * listProgress[137]; // 0x2C78, List.dat (BuildListProgress)
	BYTE      pad_0x2E9C[0x4148 - 0x2E9C];
	float *   cameraDat0;         // 0x4148
	void *    cameraDat1;         // 0x414C
};

// Mission files ///////////////////////////////////////////////////////////////

struct MissionBin;

// A mission file read by FileManager (0x10 bytes)
struct LoadedMissionBin {
	UINT                id;
	MissionBin *        buf;
	LoadedMissionBin ** ptrToNextOfPrev;
	LoadedMissionBin *  next;
};

// The mission file, only the member the data reader needs
// Layout: stand-in (a view of MissionBin that is one pad and the member at 0x21C)
struct MissionBinCount {
	BYTE pad_0x00[0x21C];
	UINT count; // 0x21C, the number of records of the mission data
};

// A record of the mission data file (D:\Media\Mission\mssnCCNN.dat): the first
// 0x50 bytes are copied, the mesh behind them is relocated and drawn with an
// BatchDrawRecord
// Layout: stand-in (the record's members behind the size are one pad to 0x50)
struct MissionDatRecordHead {
	int                 index;      // 0x00, negative at the end of the list
	UINT                size;       // 0x04, bytes to the next record
	BYTE                pad_0x08[0x50 - 0x08];
};
struct MissionDatRecord : MissionDatRecordHead {
	FileSection         mesh;       // 0x50, a section whose first entry is relocated (0x60)
};

// The mission data read by FileManager::readMissionDat (0x18 bytes): the id,
// the list links, and two tables with one entry per record of the file
struct LoadedMissionDat {
	UINT                    id;               // 0x00
	LoadedMissionDat ** ptrToNextOfPrev;  // 0x04
	LoadedMissionDat *  next;             // 0x08
	void **                 tableA;           // 0x0C, 0x50-byte copies of the records
	void **                 tableB;           // 0x10, an BatchDrawRecord for each
	UINT                    count;            // 0x14, from the mission file
};

void resolveMissionBinPtrs(MissionBin * mssn);


// Texture stage key for a draw kind (cdecl): 0x100 for 0,
// 0x101 for 1, else -1
int TextureKeyForKind(int kind);

// Misc files //////////////////////////////////////////////////////////////////

// The Misc table (0x114 bytes, FileManager::miscFiles), built by readMisc from
// Misc.bin (the section offsets) and Misc.dat (the contents)
struct MiscFiles {
	void *       fileBuf;       // 0x00, Misc.bin, freed with the table
	DWORD        textureKeysFirst[3]; // 0x04, texture keys
	DWORD        textures[10];  // 0x10, texture keys
	UINT         textureCount;  // 0x38
	void *       sectionCopies[18]; // 0x3C, copies of the contents of the third section
	Progress *   models[18];    // 0x84
	void *       section5Copy;  // 0xCC, copy of the fifth section
	CGizaProgress_MAYBE * section5Models[1]; // 0xD0
	void *       section7Copy;   // 0xD4, copy of the seventh section
	CSkinProgress * section7Skins[1]; // 0xD8
	void *       entrySections[9]; // 0xDC, relocated by RelocateEntries
	void *       cameraSections[5]; // 0x100, relocated by RelocateCameraMotion
};

// FileManager /////////////////////////////////////////////////////////////////

// A People record (0x30 bytes, the table at FileManager + 0x708): the models and
// the other tables of one people file (D:\Media\People\<name>.dat and .bin)
struct PeopleRecord {
	Progress **   models;        // 0x00, the .dat sections, one Progress each
	UINT          modelCount;    // 0x04
	UINT **       modelData;     // 0x08, from the first section of the .bin, the +0x60 of each model
	UINT          modelDataCount; // 0x0C
	DWORD *       textureKeys;   // 0x10, keys of the textures, -1 for none
	UINT          textureCount;  // 0x14
	void **       animations;    // 0x18, second section of the .bin, relocated
	UINT          animationCount; // 0x1C
	void **       extras_MAYBE;    // 0x20, third section of the .bin, relocated
	UINT          extraCount_MAYBE; // 0x24
	void *        file;          // 0x28, the .bin
	BOOL          present;       // 0x2C
};

// OVERLAPPED of the read of one file

struct FileManager;
struct LoadedCharacter;
struct LoadedSharedAnims;
// The five tables at 0x001EC068 (init), 0x001EC0F0 (read), 0x001EC178 (check),
// 0x001EC200 (get) and 0x001EC288 (free), indexed by the file type
typedef BOOL   (FileManager::*FileInitializer)(UINT id);
typedef BOOL   (FileManager::*FileReader)();
typedef BOOL   (FileManager::*FileChecker)(UINT id);
typedef void * (FileManager::*FileGetter)(UINT id, UINT y, UINT z);
typedef void   (FileManager::*FileFreer)(UINT id);

// Layout: stand-in (the readers' members are byte areas, DWORD arrays and pads sized as differences of offsets, read through casts to the structs of FileTypeReaders.hpp)
struct FileManager : CActBase {
	BOOL readPending; // 0x44
	UINT currentFileType; // 0x48, eFILETYPE of the file being read
	UINT currentFileId; // 0x4C
	BOOL pathFilePending; // 0x50, BeginReadFromPath started a read that CacheHeldFile has not finished
	BOOL tempFileExists; // 0x54
	BOOL pathFileShouldBeCached; // 0x58
	void ** pathFileBuf; // 0x5C, where the file buffer goes
	HANDLE file; // 0x60
	OVERLAPPED pathFileOverlapped; // 0x64
	char pathFileName[260]; // 0x78, the D: path of the file
	UINT fileSize; // 0x17C
	UINT readAttempts; // 0x180, read attempts, cleared when a read starts
	BYTE pad_0x184[0x188 - 0x184];
	LARGE_INTEGER pathFilePerfCount; // 0x188
	LARGE_INTEGER perfCount2; // 0x190, when the file was queued
	LoadedMissionBin *       missionBins;                  // 0x198
	LoadedMissionBin **      ptrToNextOfLastMissionBin;    // 0x19C
	LoadedMissionBin *       pendingMissionBin;            // 0x1A0
	UINT                     nextMissionBinReadSwitch;     // 0x1A4
	UINT                     missionId;                    // 0x1A8
	LoadedMissionDat *   missionDats;                    // 0x1AC, the mission data read
	LoadedMissionDat **  missionDatsTail;                    // 0x1B0
	LoadedMissionDat *   missionDatReading;                    // 0x1B4, the one being read
	UINT                     missionDatState;                    // 0x1B8, its read state
	UINT                     missionDatId;                    // 0x1BC, its id
	void *                   missionDatFile;                    // 0x1C0, its file
	void * missionList_MAYBE; // 0x1C4, list head
	void ** missionListTail_MAYBE; // 0x1C8, its tail
	BYTE pad_0x1CC[0x1E4 - 0x1CC];
	void * characters; // 0x1E4, list head
	void ** ptrToNextOfLastCharacter; // 0x1E8, its tail
	BYTE pad_0x1EC[0x1F0 - 0x1EC];
	void * sharedAnims; // 0x1F0, list head
	void ** ptrToNextOfLastSharedAnims; // 0x1F4, its tail
	BYTE pad_0x1F8[0x1FC - 0x1F8];
	DWORD playerSoundUsers[0x18]; // 0x1FC
	BYTE pad_0x25C[0x274 - 0x25C];
	DWORD commonSoundUsers; // 0x274
	DWORD enemyRecords[0x120]; // 0x278
	BYTE enemyReader[0x708 - 0x6F8];
	PeopleRecord    peopleRecords[1];                 // 0x708, indexed by the people id
	UINT                     peopleId;                     // 0x738
	UINT                     peopleState;                  // 0x73C, read state
	void *                   peopleFile;                   // 0x740, the .dat
	void *                   peopleSound;                  // 0x744, the sound effect file
	BYTE eventState[0x750 - 0x748];
	DWORD eventBin; // 0x750
	DWORD eventFiles[300]; // 0x754
	BYTE eventReader[0xC0C - 0xC04];
	DWORD events[300]; // 0xC0C
	DWORD eventLoaded[300]; // 0x10BC
	BYTE pad_0x156C[0x1574 - 0x156C];
	DWORD eventFlag_MAYBE; // 0x1574
	BYTE pad_0x1578[0x1584 - 0x1578];
	DWORD talkEvents_MAYBE; // 0x1584
	MiscFiles *          miscFiles;                   // the Misc files loaded
	MiscFiles *          miscFilesLoading;                   // the Misc files being loaded
	UINT                     miscReadState;                   // read state
	void *                   miscDat;                   // Misc.dat
	union {
		BYTE readerArea[0x1810 - 0x1598];
		struct {
			DWORD fontTextures[6]; // 0x1598
			BYTE pad_0x15B0[0x15BC - 0x15B0];
			DWORD fontLoaded; // 0x15BC
			DWORD fontFreshLoad_MAYBE; // 0x15C0
			BYTE pad_0x15C4[0x15C8 - 0x15C4];
			void * soundBankList_MAYBE; // 0x15C8, list head
			void ** soundBankListTail_MAYBE; // 0x15CC, its tail
			DWORD stageObjLoaded_MAYBE; // 0x15D0
			BYTE pad_0x15D4[0x15E0 - 0x15D4];
			DWORD stageObjCount_MAYBE; // 0x15E0
			DWORD stageObjFlag_MAYBE; // 0x15E4
			BYTE pad_0x15E8[0x15F8 - 0x15E8];
			DWORD stageObjRead_MAYBE; // 0x15F8
			DWORD stageObjState_MAYBE; // 0x15FC
			DWORD stageObjIndex_MAYBE; // 0x1600
			BYTE pad_0x1604[0x160C - 0x1604];
			DWORD stageObjWaiting_MAYBE; // 0x160C
			BYTE pad_0x1610[0x1618 - 0x1610];
			DWORD stageObjTotal_MAYBE; // 0x1618
			void * carObjectList; // 0x161C, list head
			void ** carObjectListTail; // 0x1620, its tail
			DWORD carObjectCur; // 0x1624
			BYTE pad_0x1628[0x1630 - 0x1628];
			DWORD carObjectSubState_MAYBE; // 0x1630
			DWORD carObjectFile; // 0x1634
			BYTE pad_0x1638[0x1640 - 0x1638];
			DWORD carObjectPending; // 0x1640
			BYTE pad_0x1644[0x1658 - 0x1644];
			void * dispList_MAYBE; // 0x1658, list head
			void ** dispListTail_MAYBE; // 0x165C, its tail
			DWORD dispFlag1_MAYBE; // 0x1660
			BYTE pad_0x1664[0x166C - 0x1664];
			DWORD dispFlag2_MAYBE; // 0x166C
			DWORD dispFlag3_MAYBE; // 0x1670
			BYTE pad_0x1674[0x167C - 0x1674];
			DWORD dispFlag4_MAYBE; // 0x167C
			void * charIconList_MAYBE; // 0x1680, list head
			void ** charIconListTail_MAYBE; // 0x1684, its tail
			DWORD charIconFlag_MAYBE; // 0x1688
			BYTE pad_0x168C[0x1694 - 0x168C];
			DWORD charIconCount_MAYBE; // 0x1694
			DWORD charIconFlag2_MAYBE; // 0x1698
			BYTE pad_0x169C[0x16AC - 0x169C];
			DWORD charIconCount2_MAYBE; // 0x16AC
			BYTE pad_0x16B0[0x1724 - 0x16B0];
			void * garageList; // 0x1724, list head
			void ** garageListTail; // 0x1728, its tail
			DWORD garageCur; // 0x172C
			BYTE pad_0x1730[0x1738 - 0x1730];
			DWORD garageSubState_MAYBE; // 0x1738
			DWORD garageFile; // 0x173C
			BYTE pad_0x1740[0x1748 - 0x1740];
			DWORD garageReady; // 0x1748
			DWORD garageHandles_MAYBE[10]; // 0x174C
			BYTE pad_0x1774[0x179C - 0x1774];
			DWORD endingSlots_MAYBE[7]; // 0x179C
			BYTE pad_0x17B8[0x17E8 - 0x17B8];
			DWORD endingFlag_MAYBE; // 0x17E8
			BYTE pad_0x17EC[0x17F0 - 0x17EC];
			DWORD endingFlag2_MAYBE; // 0x17F0
			DWORD endingHandles_MAYBE[5]; // 0x17F4
			BYTE pad_0x1808[0x1810 - 0x1808];

		};
	};
	DWORD                    markBinHandles_MAYBE[9];                // 0x1810, zeroed with the 7 members after it
	void *                   listBin;                      // 0x1834, A:\Media\Mark\List_xxx.bin
	void *                   modelBin;                     // 0x1838
	void *                   wallBin;                      // 0x183C
	void *                   keyboard1Bin;                 // 0x1840
	void *                   keyboard2Bin;                 // 0x1844
	void *                   font1Bin;                     // 0x1848
	BOOL                     markRead;                     // 0x184C
	UINT                     markReadState;                // 0x1850
	void *                   listDat;                      // 0x1854
	void *                   modelDat;                     // 0x1858
	void *                   wallDat;                      // 0x185C
	void *                   keyboard1Dat;                 // 0x1860
	void *                   font1Dat;                     // 0x1864
	void *                   texDat;                       // 0x1868
	void *                   motionDat;                    // 0x186C
	void *                   cameraDat;                    // 0x1870
	DWORD markTexHandles_MAYBE[3]; // 0x1874
	BYTE pad_0x1880[0x1888 - 0x1880];
	void *                   tagFile;                   // a Mark file being copied
	UINT                     tagDone;                   // the graffiti (tag) state: set by initMarkPressOrTex
	BOOL                     multiplayer;                  // 0x1890
	UINT                     tagGangOrPlayer;              // 0x1894
	UINT                     tagSize;                      // 0x1898
	UINT                     tagReadState;
	UINT                     tagGangCount;                   // the number of players or gangs
	UINT                     tagFallbackUsed;
	UINT                     returnChapterNo;              // 0x18A8
	void *                   markDefaultFile;                   // the file of readMarkDefault
	BOOL                     markDefaultDone;                   // its read is done
	BOOL                     markDefaultIndex;
	UINT                     markDefaultState;                   // its read state
	BYTE pad_0x18BC[0x18C0 - 0x18BC];
	DWORD file27Handles_MAYBE[3]; // 0x18C0
	BYTE pad_0x18CC[0x18DC - 0x18CC];
	DWORD file28Handles_MAYBE[3]; // 0x18DC
	BYTE pad_0x18E8[0x18F4 - 0x18E8];
	BOOL cacheTableEntryReadDone; // 0x18F4
	UINT cacheTableEntryReadState; // 0x18F8
	void * cacheTableEntryBuf; // 0x18FC
	SCacheTable * cacheTableFileBuf; // 0x1900
	UINT cacheTableReadState; // 0x1904, read state of readCacheTable
	int cacheCounter; // 0x1908
	BOOL cacheTableRead; // 0x190C
	void * dmCacheTableBuffer; // 0x1910
	UINT dmCacheTableReadState; // 0x1914, read state of readDmCacheTable
	int dmCacheCounter; // 0x1918
	BOOL dmCacheTableRead; // 0x191C, dmCacheTableBuffer read

	FileManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~FileManager();
	virtual void Exec0Default();
	virtual void Exec0Event()          { this->Exec0Default(); } // folded into 0x000AECC0
	virtual void Exec0CoveredPause()   { this->Exec0Default(); }
	virtual void Exec0FreezeCam()      { this->Exec0Default(); }

	BOOL methodReturn0() { return FALSE; }   // what the table holds for a file type with nothing to read
	void Nop1Arg(UINT type) { }
	static FileInitializer fileInitializers[33];
	static FileReader      fileReaders[33];
	static FileChecker     fileCheckers[33];
	static FileGetter      fileGetters[33];
	static FileFreer       fileFreers[33];

	BOOL QueueFile(eFILETYPE FileType, UINT dwFileId);
	BOOL BeginReadFromPath(char * filePath, void ** buf);
	BOOL CacheHeldFile();
	void AbandonRead();
	BOOL CacheCreateDirectory(char * lpcPath);

	BOOL readCacheTableEntry();
	BOOL checkCacheTableEntry(char * id);
	void * getCacheTableEntry(char * id, UINT y, UINT z);
	BOOL initCacheTableEntry(char * path);
	void freeCacheTableEntry(UINT id);
	BOOL readCacheTable();
	BOOL checkCacheTable(int id);
	SCacheTable * getCacheTable(int id, UINT y, UINT z);
	BOOL readDmCacheTable();
	void SetupEffectDirectories();

	// Defined in FileTypeReaders.cpp (the FileTypeReaders.hpp view structs hold the members)
	BOOL checkDmCacheTable(UINT id);
	void * getDmCacheTable(UINT id, UINT y, UINT z);
	BOOL initCache(int counter);
	void freeCacheTable(UINT id);
	BOOL initDmCacheTable(int counter);
	void freeDmCacheTable_MAYBE(int id);
	BOOL initCarObj(UINT id);
	BOOL checkCarObj(UINT id);
	void * getCarObj(UINT id, UINT y, UINT z);
	BOOL readCarObj();
	void freeCarObj(UINT id);
	BOOL initEnding(UINT id);
	BOOL checkEnding(UINT id);
	void * getEnding(UINT id, UINT y, UINT z);
	void MakeTexHandles(void * file);
	void KeepPlayDemo(void * file);
	BOOL readEnding();
	void freeEnding(UINT id);
	BOOL initEnemy(UINT id);
	BOOL checkEnemy(UINT id);
	void * getEnemy(UINT id, UINT y, UINT z);
	void ReadEnemySections(void * file);
	void ReadEnemyModels(void * file);

	// Loaders of the Mark files (called by readMark with the file; the first
	// seven are in front of this object). They do not read this.
	BOOL readMarkDefault();
	BOOL readMarkPressOrTex();
	BOOL initMarkPressOrTex(UINT id);
	BOOL ReadCustomTagFile(UINT id);
	BOOL WriteCombinedImage0();
	BOOL WriteCombinedImage1();
	BOOL WriteTagTexture(UINT index);
	void CopyTagToImage(UINT size, UINT gang);
	UINT checkMarkPressOrTex(UINT id);
	void * getMarkPressOrTex(UINT id, UINT y, UINT z);
	BOOL initMark(UINT id);
	BOOL checkMark(UINT id);
	void * getMark(UINT id, UINT y, UINT z);
	void BuildListProgress(void * file);
	void SetListBins(void * file);
	void BuildModelProgress(void * file);
	void SetModelBins(void * file);
	void BuildWallProgress(void * file);
	void SetWallBins(void * file);
	void BuildKeyboard1Progress(void * file);
	void SetKeyboard1Bins(FileSection * file);
	void SetKeyboard2Bins(FileSection * file);
	void BuildFont1Progress(FileSection * file);
	void SetFont1Models(FileSection * file);
	void ParseMarkTextures(FileSection * file);
	void SetMotionDat(FileSection * file);
	void SetCameraDat(FileSection * file);

	BOOL readMark();
	void freeMark(UINT id);
	BOOL initMisc(UINT id);
	BOOL checkMisc(UINT id);
	void * getMisc(UINT id, UINT y, UINT z);
	void SetMiscFiles(FileSection * file, MiscFiles * misc);
	void ReadMisc(FileSection * file, MiscFiles * misc);
	BOOL readMisc();
	void freeMisc(UINT id);
	BOOL initMissionBin(UINT id);
	BOOL readMissionBin();
	BOOL checkMissionBin(UINT missionId);
	MissionBin * getMissionBin(UINT id, int y, int z);
	BOOL initMissionDat(UINT id);
	BOOL checkMissionDat(UINT id);
	void * getMissionDat(UINT id, UINT y, UINT z);
	void freeMissionBin(UINT fileId);
	BOOL readMissionDat();
	void freeMissionDat(UINT id);
	BOOL initPeople(UINT id);
	BOOL checkPeople(UINT id);
	void * getPeople(UINT id, UINT y, UINT z);
	void RelocatePeopleBin(FileSection * file);
	void BuildPeople(FileSection * file);
	BOOL readPeople();
	void freePeople(UINT id);

	// Player files (PlayerFileLoaders.hpp declares the types)
	BOOL initCurrentPlayer(UINT id);
	BOOL checkCurrentPlayer(UINT id);
	BOOL initPlayer(UINT id);
	BOOL checkPlayer(UINT id);
	LoadedSharedAnims * GetLoadedSharedAnims(UINT id);
	void ParseSharedAnims(void * file, LoadedSharedAnims * anims);
	void ParsePlayerBin(void * file, LoadedCharacter * character);
	void ParsePlayerDat(void * charDatBuf, LoadedCharacter * character);
	BOOL readCurrentPlayer();
	void * getCurrentPlayer(UINT id, UINT y, UINT z);
	void freeCurrentPlayer(UINT id);
	BOOL readPlayer();

	// The rest of the player files, Progress, CharIcon, CurrentCharIcon and SprNorm
	// (FileManagerPlayerGet.hpp and the units after it)
	void * getPlayer(UINT id, UINT y, UINT z);
	void freePlayer(UINT id);
	BOOL methodReturnTrue(UINT id);
	BOOL CheckFile27(UINT id);
	void * GetFile27(UINT id, UINT y, UINT z);
	BOOL CheckFile28(UINT id);
	void * GetFile28(UINT id, UINT y, UINT z);
	BOOL initProgress(UINT id);
	BOOL checkProgress(UINT id);
	void * getProgress(UINT id, UINT y, UINT z);
	void freeProgress(UINT id);
	void BuildProgressObjects(void * fileBuf);
	BOOL readProgress();
	BOOL initCharIcon(UINT id);
	BOOL checkCharIcon(UINT id);
	void * getCharIcon(UINT id, UINT y, UINT z);
	BOOL initCurrentCharIcon_MAYBE(UINT id);
	BOOL checkCurrentCharIcon_MAYBE(UINT id);
	void * getCurrentCharIcon_MAYBE(UINT id, UINT y, UINT z);
	BOOL readCharIcon();
	void freeCharIcon(UINT id);
	BOOL readCurrentCharIcon_MAYBE();
	void freeCurrentCharIcon_MAYBE(UINT id);
	BOOL initSprNorm(UINT id);
	BOOL checkSprNorm(UINT id);
	void * getSprNorm(UINT id, UINT y, UINT z);
	BOOL readSprNorm();

	// Enemy and event files (FileTypeReaders.cpp), from 0x28500
	BOOL readEnemy();
	void freeEnemy(UINT id);
	void SetAkumuModelFlags();
	void SetArmModelFlags();
	void SetArmedModelFlags();
	void SetBarricadModelFlags();
	void SetBenzModelFlags();
	void SetEffectModelFlags();
	void SetFireModelFlags();
	void SetHarrierModelFlags();
	void SetHayashiModelFlags();
	void SetHeliModelFlags();
	void SetKeikanModelFlags();
	void SetKigurumiModelFlags();
	void SetLastStageModelFlags();
	void SetLightModelFlags();
	void SetManikinModelFlags();
	void SetNoiseModelFlags();
	void SetPatcarModelFlags();
	void SetRoboModelFlags();
	void SetSwitchModelFlags();
	void SetTankModelFlags();
	void SetTowerModelFlags();
	void SetTrainModelFlags();
	void SetZakoModelFlags();
	void SetHorizontalNormals();
	BOOL initEvent(UINT id);
	BOOL checkEvent(UINT id);
	void * getEvent(UINT id, UINT y, UINT z);

	// Event, font and garage readers (FileTypeReaders.cpp, 0x29F50-0x2D07F)
	BOOL readEvent();
	void freeEvent(UINT id);
	BOOL initMarkFontOrDefault(UINT id);
	BOOL checkMarkFontOrDefault(UINT id);
	DWORD getMarkFontOrDefault(UINT id, UINT y, UINT z);
	BOOL readMarkFontOrDefault();
	void freeMarkFontOrDefault(UINT id);
	BOOL initGarage(UINT id);
	BOOL checkGarage(UINT id);
	void * getGarage(UINT id, UINT y, UINT z);
	BOOL readGarage();
	void freeGarage(UINT id);
	BOOL initMarkDefault(UINT id);
	BOOL checkMarkDefault(UINT id);
	void * getMarkDefault(UINT id, UINT y, UINT z);
	void freeMarkDefault(UINT id);

	// Map, stage and effect file readers (MapStageLoaders.cpp).
	void freeSprNorm(UINT id);
	BOOL initMap(UINT id);
	BOOL checkMap(UINT id);
	void * getMap(UINT id, UINT y, UINT z);
	BOOL readMap();
	void freeMap(UINT id);
	BOOL initStage_MAYBE1(UINT stageId);
	BOOL checkStage_MAYBE1(UINT stageId);
	StageBin * getStage_MAYBE1(UINT stageId, UINT y, UINT z);
	BOOL initStage_MAYBE2(UINT stageId);
	BOOL checkStage_MAYBE2(UINT stageId);
	BOOL getStage_MAYBE2(UINT stageId, UINT y, UINT z);
	void freeStage_MAYBE2(UINT id);
	void makeStagePath(char * dst, char * suffix);
	BOOL readStage_MAYBE1();
	void freeStage_MAYBE1(char * path);
	BOOL readStage_MAYBE2();
	BOOL initEffect(UINT id);
	BOOL checkEffect(UINT id);
	void * getEffect(UINT id, UINT y, UINT z);

	// Effect and stage object files (EffectView.cpp, from 0x370A0)
	BOOL readEffect();
	void freeEffect(UINT id);
	BOOL initStageObj(UINT id);
	BOOL checkStageObj(UINT id);
	void * getStageObj(UINT kind, UINT y, UINT z);
	BOOL readStageObj();
	void freeStageObj(UINT id);
	BOOL initTalkEvent(UINT id);

	// Talk events, the Mark texture list, title and logo files (TalkEventFiles.cpp to LogoFiles.cpp, to 0x39917)
	BOOL readTalkEvent();
	BOOL checkTalkEvent(UINT id);
	void * getTalkEvent(UINT id, BOOL skipResult_MAYBE, DWORD z);
	void freeTalkEvent(UINT id);
	BOOL initMarkTex(UINT index);
	DWORD checkMarkTex(DWORD id);
	void * getMarkTex(DWORD id, DWORD y, DWORD z);
	BOOL readMarkTex();
	void freeMarkTex(DWORD id);
	BOOL initTitle(DWORD id);
	DWORD checkTitle(DWORD id);
	void * getTitle(UINT id, int kind, DWORD z);
	void MakeTitleBinTables(void * fileBuf);
	void MakeTitleDatTables(void * fileBuf);
	void KeepTitlePlayDemo(void * fileBuf);
	BOOL readTitle();
	void freeTitle(DWORD id);
	BOOL initLogo(DWORD id);
	BOOL checkLogo(DWORD id);
	void * getLogo(UINT id, DWORD y, DWORD z);
	void freeLogo(DWORD id);
	void MakeLogoTextures(void * logoBuf);
	BOOL readLogo();
};

// People sound effects
char * makeSoundEffectFilepath(int id);
UINT AddWavInfo(UINT id, void * fileBuf);
BOOL ReleaseWavInfo(UINT id);

// The wrapper of VirtualFree (cdecl, 0x000243B0)
void virtualFree(void * ptr);

#endif
