/* FileManager 0x352D0-0x3687F: map and stage file readers. */
#ifndef MAPSTAGELOADERS_HPP
#define MAPSTAGELOADERS_HPP

#include "IconAndSprNormLoaders.hpp"

// Map file list entry; .bin data stays resident, .dat data is copied/relocated.
struct MapRecord {
	UINT id;
	DWORD * textures;
	UINT textureCount;
	void ** data;
	UINT dataCount;
	Progress ** models;
	UINT modelCount;
	void ** sprites;
	UINT spriteCount;
	void ** binTable;
	UINT binTableCount;
	void * file;
	MapRecord ** prevNext;
	MapRecord * next;
};
// Layout: stand-in (a second view of FileManager, padded up to the map reader's members, which are FileManager's own)
struct MapView : CActBase {
	BYTE pad_0x44[0x1680 - 0x44];
	MapRecord * list;
	MapRecord ** tail;
	MapRecord * pending;
	UINT id;
	UINT state;
	DWORD groupStep_MAYBE;
	void * file;
	FileSection * section;
	FileSectionEntry * nextSection;
	FileSection * currentSection;
	DWORD unused_0x16A8;
	BOOL readPending;
};

// The stage list node (0x14 bytes).
struct StagePtrs {
	UINT stageId;
	StageBin * stageBin;
	void * stageBinFileBuf;
	StagePtrs ** prevNext;
	StagePtrs * next;

};
// Layout: stand-in (a second view of FileManager, padded up to the stage reader's members, which are FileManager's own)
struct StageView : CActBase {
	BYTE pad_0x44[0x1C4 - 0x44];
	StagePtrs * stages;
	StagePtrs ** pointerToLinkedList;
	StagePtrs * stagePtrs;
	UINT stgBinLoadState;
	UINT stageId;
	void * stageFileBuf;
	UINT nextModelSet;
	UINT modelSetEnd;
};

#endif
