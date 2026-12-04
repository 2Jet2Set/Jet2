/* JSRF Decompilation: JSRF/Files/FileTypeReaders.hpp
Views of the members of FileManager (declared in FileManager.hpp) that the
file type readers of FileTypeReaders.cpp use from 0x000264A0: the car object
reader at 0x161C, the ending files at 0x179C and the enemy reader at 0x6F8.
Each is the layout of a range of the class, reached by casting the address of the
first member (the class header holds those ranges as byte arrays).
*/

#ifndef FILETYPEREADERS_HPP
#define FILETYPEREADERS_HPP

#include "FileManager.hpp"

// CSysColiManager::RelocateTree (RelocNode * node, int offset) is declared in
// CSysColiManager.hpp, which does not compile together with the headers this one
// includes (it redefines ColliderSphere and ColliderSphereQuery of
// CPlayer.hpp and the query types of CLensFlare.hpp). readCarObj calls it from section 3 of the .bin.
struct RelocNode;
#include "../Stage/CSysTagManager.hpp" // TagData, RelocateTagRecord
#include "../Mission/CWeightedProgress_MAYBE.hpp" // CWeightedProgress_MAYBE, CLayeredProgress_MAYBE

// A car object (D:\Media\StgObj\CarObj<id>.bin and .dat; 0x70 bytes, a list
// node of the car objects loaded). Each array is built from a section of the
// files: a table of one pointer per entry and its count.
struct CarObject {
	UINT          id;               // 0x00
	void **       bin1;             // 0x04, section 0 of the .bin
	UINT          bin1Count;        // 0x08
	DWORD *       textures1;        // 0x0C, section 0 of the .dat: texture handles
	UINT          textures1Count;   // 0x10
	DWORD *       textures2;        // 0x14, section 1 of the .dat: texture handles
	UINT          textures2Count;   // 0x18
	void **       bin2;             // 0x1C, section 1 of the .bin
	UINT          bin2Count;        // 0x20
	void **       bin3;             // 0x24, section 2 of the .bin
	UINT          bin3Count;        // 0x28
	Progress **   models1;          // 0x2C, section 2 of the .dat: models (their +0x60 is bin2[i])
	UINT          models1Count;     // 0x30
	Progress **   models2;          // 0x34, section 3 of the .dat: models (their +0x60 is bin3[i])
	UINT          models2Count;     // 0x38
	void **       table4_MAYBE;     // 0x3C, the table FileGet kind 4 returns; the reader does not fill it
	UINT          table4Count_MAYBE; // 0x40
	RelocNode ** colliders;     // 0x44, section 3 of the .bin, relocated by RelocateTree
	UINT          colliderCount;    // 0x48
	TagData **    tags;             // 0x4C, section 4 of the .bin, relocated by RelocateTagRecord
	UINT          tagCount;         // 0x50
	void **       bin7;             // 0x54, section 5 of the .bin
	UINT          bin7Count;        // 0x58
	void **       bin8;             // 0x5C, section 6 of the .bin
	UINT          bin8Count;        // 0x60
	void *        dat;              // 0x64, the .dat file
	CarObject ** ptrToNextOfPrev;  // 0x68
	CarObject *  next;             // 0x6C
};

// FileManager + 0x161C: the list of the car objects and the read of one
// Layout: stand-in (a view of a range of FileManager, read through a cast over the address of one member)
struct CarObjectReader {
	CarObject *    list;     // 0x161C
	CarObject **   tail;     // 0x1620
	CarObject *    cur;      // 0x1624, the one being read
	UINT            id;       // 0x1628
	UINT            state;    // 0x162C
	DWORD           subState_MAYBE;   // 0x1630, only cleared by the constructor
	void *          file;     // 0x1634, the .bin, then the .dat
	FileSection *   section;  // 0x1638
	FileSectionEntry * entry; // 0x163C, the next section of the file
	BOOL            pending;  // 0x1640, set by initCarObj, cleared when the read is over
};

// The preset of a player of the ending (a SomePerPlayerObjMember of playdemo01.dat,
// handed to the mission through globals 0x14D to 0x150, followed by bytes of its own
// that its +0x2C points to)
struct EndingPlayer {
	BYTE   pad_0x00[0x2C];
	void * trailer;       // 0x2C, set to &trailerStart
	BYTE   pad_0x30[4];
	BYTE   trailerStart;  // 0x34
};
// A camera of an entry (0x30 bytes, the layout of DemoCamEntry)
struct EndingCamera {
	BYTE   pad_0x00[0xC];
	void * keys;      // 0x0C, an offset, then a pointer, relocated by RelocateCameraMotion
	BYTE   pad_0x10[0x30 - 0x10];
};
// An entry of playdemo01.dat (0x1C bytes, DemoEntry); the pointers are offsets from
// the start of the file until KeepPlayDemo relocates them
struct EndingEntry {
	UINT                frames;       // 0x00, how long the entry plays
	EndingPlayer *    players[4];   // 0x04
	EndingCamera * cameras;      // 0x14
	UINT                cameraCount;  // 0x18
};
// The start of playdemo01.dat (DemoFile)
struct EndingFile {
	UINT   count;
	DWORD  chapterAndMission;         // 0x04, mission digits 3-4 in the low byte, the chapter in the next
	int    charIds[4];                // 0x08, character id + 1 of players 1-4
	EndingEntry entries[1];       // 0x18
};

// FileManager + 0x179C: the ending files (A:\Media\Ending\playdemo01.dat and
// tex_<language>.dat)
// Layout: stand-in (a view of a range of FileManager, read through a cast over the address of one member)
struct EndingReader {
	void * texFile;       // 0x179C, tex_xxx.dat, freed after MakeTexHandles
	DWORD  textures[5];   // 0x17A0, the texture handles of tex_xxx.dat
	BOOL   read;          // 0x17B4
	UINT   state;         // 0x17B8
	DWORD  unused_0x17BC;
	UINT   count;         // 0x17C0, the header of playdemo01.dat
	DWORD  chapterAndMission; // 0x17C4
	int    charIds[4];    // 0x17C8
	EndingEntry * entries; // 0x17D8
	void * file;          // 0x17DC, playdemo01.dat
};

// FileManager + 0x6F8: the enemy being read
// Layout: stand-in (a view of a range of FileManager, read through a cast over the address of one member)
struct EnemyReader {
	UINT   enemyId;       // 0x6F8
	UINT   state;         // 0x6FC, the read state (readEnemy); starts at 2 when g_EnemySoundFileMap has no sound effects for it, else 0
	void * file;          // 0x700, the file being read
	UINT * modelFlags;    // 0x704, the flags of each model (ReadEnemyModels)
};

// An enemy record seen from FileManager + id * 0x30: readEnemy and freeEnemy address
// the record as this + id * 0x30 with the offset of the table (0x278) in each access
// Layout: stand-in (a type nothing uses)
struct EnemyRecordStride { BYTE b[0x30]; };
// Layout: stand-in (a pad of 0x278 bytes over FileManager, so that a record is reached from the reader's address)
struct EnemyRecordFrame {
	BYTE                  pad_0x00[0x278];
	PeopleRecord record;     // 0x278
};

// The start of an enemy model file (the header ReadEnemyModels reads)
struct EnemyModelFile {
	DWORD pad_0x00[4];
	UINT  texturesOffset;      // 0x10, a section of texture entries
	UINT  modelsOffsetOffset;  // 0x14, the offset of the offset of the models section
};

// Events //////////////////////////////////////////////////////////////////////

struct EventEffect {
	BYTE pad_0x00[0x658];
	DWORD textureKey; // 0x658
	Progress * mesh;  // 0x65C
	DWORD unused_0x660;
	EventEffect ** ptrToNextOfPrev; // 0x664
	EventEffect * next; // 0x668
};
struct EventEffectList {
	EventEffect * head;
	EventEffect ** tail;
};
#include "../Event/EventMapping.hpp"
#include "Language.hpp"
struct FileSection * CopyEffectRecords(struct FileSection * file, struct EffectRecord * record);
void AssignEffectTextures(struct EffectRecord * records, struct FileSection * file);
void CreateEffectModels(struct EffectRecord * records, struct FileSection * file);
void BindEffectModels(struct EffectRecord * records, struct FileSection * file);
void BindEffectSprites(struct EffectRecord * records, struct FileSection * file);


// One actor of an event scene (0x12C bytes). Each group is a count followed by the arrays that parseEventDatScene_LTCG
// allocates for it: one entry per count in every array. The same bytes are the
// EventEntityRecord of EventPlayerTypes.hpp, which the event player reads; the names agree.
// A name ending in Unused is stored from the file and read by nothing.
struct Actor {
	UINT       type_MAYBE;          // 0x00, ActorType
	UINT       kind;          // 0x04
	BOOL       hasPlayerModel;       // 0x08
	DWORD      unusedA_MAYBE;
	DWORD      unusedB_MAYBE;
	UINT       pathCnt;             // 0x14
	UINT *     pathIndices;         // 0x18
	UINT *     pathStartFrames;     // 0x1C
	UINT *     pathEndFrames;       // 0x20
	UINT       spanCnt_MAYBE;            // count
	UINT *     spanIds_MAYBE;
	UINT *     spanStartFrames_MAYBE;
	UINT *     spanEndFrames_MAYBE;
	UINT       animationCnt;        // 0x34
	UINT *     animationIds;  // 0x38
	UINT *     animationStartFrames; // 0x3C
	UINT *     animationEndFrames;  // 0x40
	UINT *     animationLoops;
	UINT *     animationLengths;    // 0x48
	UINT *     animationRandomStarts; // 0x4C
	UINT *     animationUnused_MAYBE;
	float *    animationSpeeds;     // 0x54
	UINT       sceneCnt;         // 0x58
	UINT *     sceneIds_MAYBE;
	UINT *     sceneStartFrames;
	UINT *     sceneEndFrames;
	UINT *     sceneFlags;
	UINT *     sceneFrames;
	UINT *     sceneParents;
	D3DVECTOR * scenePositions;            // 3 entries each
	D3DVECTOR * sceneAngles;            // 3 entries each
	UINT *     sceneSpeeds;
	UINT       followCnt;           // 0x80
	UINT *     followStartFrames;   // 0x84
	UINT *     followEndFrames;     // 0x88
	UINT *     followActorIndices;  // 0x8C
	D3DVECTOR * followOffsets;      // 0x90
	UINT       turnCnt;            // count
	UINT *     turnValues;
	UINT *     turnKeys;
	UINT *     turnEased;
	UINT       angleCnt;            // count
	UINT *     angleValues;
	UINT *     angleKeys;
	UINT *     angleEased;
	UINT       fovCnt;            // count
	UINT *     fovValues;
	UINT *     fovKeys;
	UINT *     fovEased;
	UINT       cueCnt;            // count
	UINT *     cueStartFrames;
	UINT *     cueStopFrames;
	UINT *     cueSounds;
	UINT *     cueVolumes;
	UINT *     cueUnused_MAYBE;
	D3DVECTOR * cuePositions;            // 3 entries each
	UINT *     cueModels;
	UINT *     cueParts;
	UINT       lookCnt;            // count
	UINT *     lookFrames;
	UINT *     lookSlots;
	UINT *     lookValues;
	UINT       effectCnt;            // count
	UINT *     effectStartFrames;
	UINT *     effectStopFrames;
	UINT *     effectKinds;
	UINT *     effectModels;
	UINT *     effectParts;
	D3DVECTOR * effectPositions;           // 3 entries each
	D3DVECTOR * effectDirections;           // 3 entries each
	UINT *     effectUnused_MAYBE;
	UINT       voiceCnt;           // count
	UINT *     voiceStartFrames;
	UINT *     voiceStopFrames;
	UINT *     voiceAnimations;
};

// The scene of an event (0x1B0 bytes), built by parseEventDatScene_LTCG from the event's .dat file. The event player
// reads the same bytes as EventData (EventPlayerTypes.hpp); the names agree.
struct EventInfo {
	UINT       id;                  // 0x00
	UINT       duration;            // 0x04
	eLANGUAGE language;            // 0x08
	BOOL       useFrom;   // 0x0C
	DWORD      unusedA_MAYBE;
	DWORD      keepOtherUseFrom_MAYBE;
	UINT       actorCnt;            // 0x18
	Actor *    actors;              // 0x1C
	UINT       pathCnt;            // count
	UINT *     pathPointCounts;
	UINT *     pathEased;
	UINT *     pathTilts;
	void **    pathPoints;            // one 12-byte array per entry
	void **    pathValues;            // one 4-byte array per entry
	void **    curves;            // 0x4B0 bytes for the entries that have data
	UINT       idCnt_MAYBE;            // count
	UINT *     ids_MAYBE;
	UINT       resourceFileCnt;            // count
	UINT       extraResourceCnt_MAYBE;
	char **    resourceNames;            // names
	UINT *     resourceFetched_MAYBE;
	UINT *     resourceUnusedA_MAYBE;
	UINT *     resourceUnusedB_MAYBE;
	void **    resourceHeaders;            // 0x18 bytes each
	void **    resources;
	UINT       kindCnt;            // count
	void *     moverFlags;
	UINT *     hidesOtherParts;
	UINT *     drawMode_MAYBE;
	UINT *     textureKeyKind;
	UINT *     shaderMode_MAYBE;
	UINT *     playerSlot;
	UINT *     hasExtraPart;
	UINT *     kindUnusedA_MAYBE;
	UINT *     updateFlags;
	UINT *     characterIds;
	UINT *     kindUnusedB_MAYBE;
	char **    kindNames;            // names
	UINT *     partCount;
	Progress *** parts;
	CSkinProgress ** extraParts;
	UINT       clothCnt;
	Progress ** clothModels;
	CClothGrid_MAYBE ** clothGrids;
	UINT       lookModelCnts[3];
	Progress ** lookModels[3];
	UINT       sceneAnimationCnt;            // count
	char **    sceneAnimationNames;            // names
	void **    sceneAnimations;
	UINT       textureCnt;
	DWORD *    textures;
	DWORD      unused_0xDC;
	UINT **    modelData;
	void *     binData;
	UINT       lineCounts[5];
	UINT *     textIds[5];
	UINT *     lineStyles[5];
	UINT *     secondBoxFlags[5];
	UINT *     lineWaits[5];
	UINT **    pageFrames[5];
	UINT *     pageCounts[5];
	UINT       charDelay;
	DWORD      showBars;
	DWORD      subtitleUnusedA_MAYBE;
	DWORD      subtitleUnusedB_MAYBE;
	char **    texts;
	UINT       fadeCnt;           // count
	UINT *     fadeFrames;
	UINT *     fadeDurations;
	UINT *     fadeToBlack;
	UINT *     fadeWhite;
	UINT       soundCnt;           // count
	UINT *     soundFrames;
	UINT *     soundList;
	UINT       effectFileCnt;
	EventEffectList * effectFiles;

};

// FileManager + 0xC04: the event being read, FileManager + 0x748 its read state
// and the language of its text
// Layout: stand-in (a view of a range of FileManager, read through a cast over the address of one member)
struct EventReader {
	UINT       eventId;             // 0xC04
	BOOL       reading_MAYBE;       // 0xC08, set when an event is started, cleared when it is read
};
// Layout: stand-in (a view of a range of FileManager, read through a cast over the address of one member)
struct EventState {
	UINT       progress;            // 0x748, 4: the event is already loaded
	eLANGUAGE language;            // 0x74C
};


// The initializers of the enemies (the table at 0x001EC370) set modelFlags to a flags table (one per enemy: the
// flags of each of its models, see ReadEnemyModels)
typedef void (FileManager::*EnemyInitializer)();
extern EnemyInitializer enemyInitializers[24];
extern int g_EnemySoundFileMap[24];
extern char * enemyFilenames[24];
extern int g_enemyEffectFiles[24];

// The files of the sound effects of an enemy, selected by g_enemyEffectFiles
char * EffectFilePath(int id, int kind);
void LoadEffects(int id, void ** buf);
void RetainEffectBin(int id, void ** buf);
void ReleaseEffects(int id);

// Fonts of the Mark menus ///////////////////////////////////////////////////

// FileManager + 0x1598: the six font textures of the default Mark files
// (D:\Media\Mark\... named by g_fontFileNames) and the read of them
// Layout: stand-in (a view of a range of FileManager, read through a cast over the address of one member)
struct FontReader {
	DWORD  textures[6];     // 0x1598, texture handles
	UINT   state;           // 0x15B0, read state of readMarkFontOrDefault
	UINT   index;           // 0x15B4, the file being read
	void * file;            // 0x15B8
	BOOL   loaded;          // 0x15BC
	BOOL   freshLoad_MAYBE; // 0x15C0, 1 when a load starts, 0 when the fonts were already loaded
	BOOL   soundLoaded;     // 0x15C4, the sound effects of the bank 8
};
extern char * g_fontFileNames[1];
extern int g_drawIndexWithMesh_MAYBE[5];
extern int g_drawIndexWithoutMesh_MAYBE[5];

// Garage files ///////////////////////////////////////////////////////////////

// A garage (0x40 bytes, a list node): the textures, models and tables of
// D:\Media\Garage\Garage<language><id>.bin and .dat
struct GarageRecord {
	UINT                id;               // 0x00
	DWORD *             textures1;        // 0x04, .dat section 0
	UINT                textures1Count;   // 0x08
	DWORD *             textures2;        // 0x0C, .dat section 1
	UINT                textures2Count;   // 0x10
	void **             modelData;        // 0x14, .bin section 0: the +0x60 of each model
	UINT                modelDataCount;   // 0x18
	Progress **         models;           // 0x1C, .dat section 2
	UINT                modelCount;       // 0x20
	void **             animations;       // 0x24, .bin section 1, relocated by RelocateEntries
	UINT                animationCount;   // 0x28
	void **             extras_MAYBE;     // 0x2C, .bin section 2
	UINT                extraCount_MAYBE; // 0x30
	void *              file;             // 0x34, the .bin
	GarageRecord ** ptrToNextOfPrev;  // 0x38
	GarageRecord *  next;             // 0x3C
};

// FileManager + 0x1724: the list of garages and the read of one
// Layout: stand-in (a view of a range of FileManager, read through a cast over the address of one member)
struct GarageReader {
	GarageRecord *  list;             // 0x1724
	GarageRecord ** tail;             // 0x1728
	GarageRecord *  cur;              // 0x172C, the one being read
	UINT                id;               // 0x1730
	UINT                state;            // 0x1734
	DWORD               subState_MAYBE;   // 0x1738, only cleared by the constructor
	void *              file;             // 0x173C, the .bin, then the .dat
	FileSection *       section;          // 0x1740
	FileSectionEntry *  entry;            // 0x1744, the next section of the file
	BOOL                ready;            // 0x1748, 0 once the garage is loaded
};

#endif
