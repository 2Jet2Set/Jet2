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

// The stage list node (0x14 bytes).
struct StagePtrs {
	UINT stageId;
	StageBin * stageBin;
	void * stageBinFileBuf;
	StagePtrs ** prevNext;
	StagePtrs * next;

};

#endif
