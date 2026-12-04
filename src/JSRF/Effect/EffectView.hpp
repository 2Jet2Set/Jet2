/* Effect-file records shared by the three adjacent FileManager objects. */
#ifndef EFFECTVIEW_HPP
#define EFFECTVIEW_HPP
#include "../Files/FileManager.hpp"

// The file copies the first 0x66C bytes verbatim; the last word links copies.
struct EffectRecord {
	BYTE pad_0x00[0x5F4];
	int secondBuffer_MAYBE;
	int textured_MAYBE;
	BYTE pad_0x5FC[0x64C - 0x5FC];
	UINT textureIndex;
	UINT modelIndex;
	DWORD unused_0x654;
	DWORD texture;
	Progress * model;
	void * sprites;
	DWORD unused_0x664;
	EffectRecord * next;
};
struct EffectFileState {
	DWORD textures[2];
	void * file;
	BOOL loaded;
};
struct EffectRecordList {
	EffectRecord * records;
	UINT references;
};
struct EffectKind {
	int recordIndex;
	int secondRecordIndex;
	EffectRecord * settings;
	EffectRecord * endSettings;
	DWORD params[2];
	float radius;     // of the sphere a system of the kind is culled by
	DWORD flags;
	BYTE kind;
	BYTE pad_0x21[3];
	float scale;
};
extern EffectFileState g_effectFileStates[25];
extern EffectRecordList g_effectSharedRecords[25];
extern int * g_effectRecordIds[25];
extern char * g_effectPaths[25];
extern char g_effectPathBuffer[260];
extern int g_effectReadState_MAYBE;
extern EffectKind g_effectKinds[133];

struct FileSection * CopyEffectRecords(struct FileSection * file, struct EffectRecord * record);
void AssignEffectTextures(struct EffectRecord * records, struct FileSection * file);
void CreateEffectModels(struct EffectRecord * records, struct FileSection * file);
void BindEffectModels(EffectRecord * records, FileSection * file);
void BindEffectSprites(EffectRecord * records, FileSection * file);
char * EffectFilePath(int id, int kind);
void LoadEffects(int id, void ** buf);
void RetainEffectBin(int id, void ** buf);

void __cdecl ReleaseEffects(int id);

// A stage object file (0x60 bytes, a list node of FileManager + 0x15C8): the
// tables built from the sections of D:\Media\StgObj\StgObj<n><m>.bin and .dat
struct StageObjFile {
	UINT          kind;           // 0x00, FileManager + 0x15D4
	UINT          id;             // 0x04
	DWORD *       textures1;      // 0x08, .dat section 0: texture handles
	UINT          textures1Count; // 0x0C
	DWORD *       textures2;      // 0x10, .dat section 1: texture handles
	UINT          textures2Count; // 0x14
	void **       bin1;           // 0x18, .bin section 0
	UINT          bin1Count;      // 0x1C
	Progress **   models;         // 0x20, .dat section 2 (their +0x60 is bin1[i])
	UINT          modelCount;     // 0x24
	void **       bin2;           // 0x28, .bin section 1, relocated by RelocateEntries
	UINT          bin2Count;      // 0x2C
	void **       bin3;           // 0x30, .bin section 2, relocated by RelocateTree
	UINT          bin3Count;      // 0x34
	void **       bin4;           // 0x38, .bin section 3
	UINT          bin4Count;      // 0x3C
	void **       bin5;           // 0x40, .bin section 4, partly relocated by AddIfNonZero
	UINT          bin5Count;      // 0x44
	void **       bin6;           // 0x48, .bin section 5
	UINT          bin6Count;      // 0x4C
	void *        bin;            // 0x50, the .bin file
	CBufferEntryList * device;  // 0x54, made by the model interface for the models
	StageObjFile ** ptrToNextOfPrev; // 0x58
	StageObjFile *  next;     // 0x5C
};

// A talk event (0xDC bytes, a list node of FileManager + 0x1584): the text of
// a talk (D:\Media\Event\TalkEvent) in the language that was current when it
// was read, with the camera animations of TalkCam.bin. The arrays of five are
// indexed by language (eLANGUAGE); sectionCount is the number of parts of
// the talk in each, and the tables hang off it.
struct TalkEventNode {
	int            id;                 // 0x00
	UINT           language;           // 0x04
	DWORD          flags;              // 0x08
	UINT           sectionCount[5];    // 0x0C
	UINT *         lineValuesA_MAYBE[5];
	UINT *         lineValuesB_MAYBE[5];
	UINT *         lineValuesC_MAYBE[5];
	UINT *         lineCounts[5];      // 0x5C, per part: the number of lines
	UINT *         lineValuesD_MAYBE[5];
	UINT **        delays[5];          // 0x84, per part and line: the numbers read after the counts
	DWORD          charBytes_MAYBE;           // 2 or 4 (Japanese)
	DWORD          headerWord0_MAYBE;
	DWORD          headerWord1_MAYBE;
	char **        lines;              // 0xA4, the text of each part in the current language
	void *         anims[4];           // 0xA8, the camera animations (TalkCam.bin)
	void *         animInputs[4];      // 0xB8
	DWORD          mappingValue_MAYBE;
	DWORD          unread_MAYBE;
	TalkEventNode * next;              // 0xD0
	TalkEventNode * prev;              // 0xD4
	void *         camFile;            // 0xD8, TalkCam.bin
};

// The mapping from talk event ids to files
struct SomeTalkEventMapping {
	int    id;       // -1 ends the table
	char * filename;
	DWORD  field2_0x8;
};
extern SomeTalkEventMapping talkEventMapping[301];
extern char * g_grfFileNames[175];
extern char * g_titleFileNames[6];
extern char * logoFilenames[6];
UINT getTalkEventMappingIndex(UINT id);

// The entries of the playdemo file (the same layout as EndingEntry of
// FileTypeReaders.hpp, which cannot be included here)
// Layout: stand-in (a second copy of EndingEntry's layout under other names, made because the header cannot be included)
struct PlaydemoPart {
	BYTE   pad_0x00[0x2C];
	void * dataPointer;  // set to &data
	BYTE   pad_0x30[4];
	BYTE   data;
};
struct PlaydemoTexture {
	BYTE   pad_0x00[0xC];
	void * cameraMotion;  // an offset, then a pointer, relocated by RelocateCameraMotion
	BYTE   pad_0x10[0x30 - 0x10];
};
struct PlaydemoEntry {
	BYTE   pad_0x00[4];
	PlaydemoPart *    parts[4];     // 0x04
	PlaydemoTexture * textures;     // 0x14
	UINT                  textureCount; // 0x18
};

#endif
