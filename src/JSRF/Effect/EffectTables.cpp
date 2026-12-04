/* JSRF Decompilation: JSRF/Effect/EffectTables.cpp
The effect files of FileManager, first part: the directories, init, check and get (0x36760-0x3687F), with
the effect paths, the tables of effect records by id and the effect records themselves. The image has the
effect paths right behind MapStageLoaders's stage paths and ahead of the directory names, where an object's
own data comes out; EffectModels and EffectView follow.
*/
#include <string.h>
#include "../Files/MapStageLoaders.hpp"
#include "EffectView.hpp"

// Address: 0x00036760
// Status: matching
// Quality: stand-in (memset or memcpy with a bare byte count where a sizeof belongs)
// Sets up effect directories and clears the shared ownership tables. The
// 25-entry table is cleared by a counted loop (memset gives the wrong
// register order for rep stosd).
void FileManager::SetupEffectDirectories() {
	EffectView * self = (EffectView *)this;
	self->fileBuf = 0;
	for (int i = 0; i < 25; i++) self->queued[i] = 0;
	CacheCreateDirectory("D:\\Media\\Effect\\");
	CacheCreateDirectory("D:\\Media\\Sounds\\");
	CacheCreateDirectory("D:\\Media\\Sounds\\SE\\");
	memset(g_effectSharedRecords, 0, 200); memset(g_effectFileStates, 0, 400);
}

// Address: 0x000367C0
// Status: matching
// Quality: stand-in (a table index is written as a byte offset divided by four)
BOOL FileManager::initEffect(UINT id) {
	((DWORD *)this)[0x16B8 / 4] = id;
	if (g_effectFileStates[id].loaded) { ((DWORD *)this)[0x16B0 / 4] = 0xE; return TRUE; }
	((DWORD *)this)[0x16C0 / 4 + id] = 1;
	((DWORD *)this)[0x16BC / 4] = 0; ((DWORD *)this)[0x16B0 / 4] = 0;
	g_effectReadState_MAYBE = 7; return TRUE;
}

// Address: 0x00036820
// Status: matching
BOOL FileManager::checkEffect(UINT id) { return g_effectFileStates[id].loaded; }

// Address: 0x00036830
// Status: matching
// Quality: stand-in (an EffectFileState read as an array of DWORDs through a cast)
void * FileManager::getEffect(UINT id, UINT y, UINT z) {
	switch (y) {
	case 0: return g_effectSharedRecords[g_effectRecordIds[id][z]].records;
	case 1: return (void *)((DWORD *)&g_effectFileStates[id])[z];
	}
	return NULL;
}

// Address: 0x001EE730
char * g_effectPaths[25] = {
	"D:\\Media\\Effect\\ptcl01",
	"D:\\Media\\Effect\\ptcl01",
	"D:\\Media\\Effect\\ptcl02",
	"D:\\Media\\Effect\\ptcl03",
	"D:\\Media\\Effect\\ptcl04",
	"D:\\Media\\Effect\\ptcl01",
	"D:\\Media\\Effect\\ptcl_ply",
	"D:\\Media\\Effect\\ptclE000",
	"D:\\Media\\Effect\\ptclE001",
	"D:\\Media\\Effect\\ptclE002",
	"D:\\Media\\Effect\\ptclE003",
	"D:\\Media\\Effect\\ptclE004",
	"D:\\Media\\Effect\\ptclE005",
	"D:\\Media\\Effect\\ptclE006",
	"D:\\Media\\Effect\\ptclE007",
	"D:\\Media\\Effect\\ptclE008",
	"D:\\Media\\Effect\\ptclE010",
	"D:\\Media\\Effect\\ptclE012",
	"D:\\Media\\Effect\\ptclE014",
	"D:\\Media\\Effect\\ptclE015",
	"D:\\Media\\Effect\\ptclE016",
	"D:\\Media\\Effect\\ptclE017",
	"D:\\Media\\Effect\\ptclE018",
	"D:\\Media\\Effect\\ptclE019",
	"D:\\Media\\Effect\\ptclE020"
};

// Address: 0x001EE794
// Layout: stand-in (a string pointer held as a DWORD in a one-entry array)
DWORD g_effectPathPtcl00_MAYBE[1] = {
	(DWORD)"D:\\Media\\Effect\\ptcl00"
};

// Address: 0x001EE798
int g_effectRecordIds6[38] = {
	0, 1, 2, 7, 8, 9, 0xa, 0xb,
	0xd, 0xe, 3, 0xf, 0x13, 5, 6, 0x14,
	0x15, 0x16, 0x17, 0xc, 0x1d, 0x1c, 0x1b, 0x1a,
	0x19, 0x18, 4, 0x22, 0x23, 0x24, 0x25, 0x26,
	0x10, 0x11, 0x12, 0x1e, 0x1f, -1
};

// Address: 0x001EE830
int g_effectRecordIds0[14] = {
	0x5e, 0x5f, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65,
	0x68, 0x6d, 0x7d, 0x6b, -1, 0
};

// Address: 0x001EE868
int g_effectRecordIds2[30] = {
	0x5e, 0x5f, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65,
	0x66, 0x67, 0x6e, 0x6f, 0x70, 0x6d, 0x71, 0x72,
	0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a,
	0x7b, 0x7e, 0x6c, 0x69, 0x7f, -1
};

// Address: 0x001EE8E0
int g_effectRecordIds3[18] = {
	0x5e, 0x5f, 0x60, 0x61, 0x62, 0x63, 0x7e, 0x7f,
	0x70, 0x6d, 0x71, 0x72, 0x73, 0x77, 0x78, 0x79,
	0x7c, -1
};

// Address: 0x001EE928
int g_effectRecordIds4[4] = {
	0x85, 0x86, 0x87, -1
};

// Address: 0x001EE938
int g_effectRecordIds7[4] = {
	0x27, 0x28, 0x29, -1
};

// Address: 0x001EE948
int g_effectRecordIds8[6] = {
	0x27, 0x28, 0x29, 0x2a, 0x81, -1
};

// Address: 0x001EE960
int g_effectRecordIds9[7] = {
	0x33, 0x30, 0x31, 0x32, 0x80, 0x82, -1
};

// Address: 0x001EE97C
int g_effectRecordIds10[4] = {
	0x2d, 0x2f, 0x2e, -1
};

// Address: 0x001EE98C
int g_effectRecordIds11[4] = {
	0x20, 0x21, 0x39, -1
};

// Address: 0x001EE99C
int g_effectRecordIds12[6] = {
	0x34, 0x35, 0x36, 0x37, 0x80, -1
};

// Address: 0x001EE9B4
int g_effectRecordIds13[6] = {
	0x27, 0x28, 0x29, 0x2b, 0x2c, -1
};

// Address: 0x001EE9CC
int g_effectRecordIds14[10] = {
	0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41,
	0x42, -1
};

// Address: 0x001EE9F4
int g_effectRecordIds15[3] = {
	0x43, 0x44, -1
};

// Address: 0x001EEA00
int g_effectRecordIds16[3] = {
	0x45, 0x81, -1
};

// Address: 0x001EEA0C
int g_effectRecordIds17[6] = {
	0x27, 0x28, 0x29, 0x20, 0x21, -1
};

// Address: 0x001EEA24
int g_effectRecordIds18[9] = {
	0x33, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x80, 0x82,
	-1
};

// Address: 0x001EEA48
int g_effectRecordIds19[6] = {
	0x34, 0x35, 0x36, 0x38, 0x80, -1
};

// Address: 0x001EEA60
int g_effectRecordIds20[7] = {
	0x4b, 0x4c, 0x4d, 0x27, 0x28, 0x29, -1
};

// Address: 0x001EEA7C
int g_effectRecordIds21[7] = {
	0x27, 0x28, 0x29, 0x4e, 0x4f, 0x50, -1
};

// Address: 0x001EEA98
int g_effectRecordIds22[11] = {
	0x34, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
	0x58, 0x80, -1
};

// Address: 0x001EEAC4
int g_effectRecordIds23[8] = {
	0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x84, 0x88, -1
};

// Address: 0x001EEAE4
int g_effectRecordIds24[3] = {
	0x83, -1, 0
};

extern int g_effectRecordIds6[38];
extern int g_effectRecordIds0[14];
extern int g_effectRecordIds2[30];
extern int g_effectRecordIds3[18];
extern int g_effectRecordIds4[4];
extern int g_effectRecordIds7[4];
extern int g_effectRecordIds8[6];
extern int g_effectRecordIds9[7];
extern int g_effectRecordIds10[4];
extern int g_effectRecordIds11[4];
extern int g_effectRecordIds12[6];
extern int g_effectRecordIds13[6];
extern int g_effectRecordIds14[10];
extern int g_effectRecordIds15[3];
extern int g_effectRecordIds16[3];
extern int g_effectRecordIds17[6];
extern int g_effectRecordIds18[9];
extern int g_effectRecordIds19[6];
extern int g_effectRecordIds20[7];
extern int g_effectRecordIds21[7];
extern int g_effectRecordIds22[11];
extern int g_effectRecordIds23[8];
extern int g_effectRecordIds24[3];
// Address: 0x001EEAF0
int * g_effectRecordIds[25] = {
	(int *)g_effectRecordIds0,
	(int *)g_effectRecordIds0,
	(int *)g_effectRecordIds2,
	(int *)g_effectRecordIds3,
	(int *)g_effectRecordIds4,
	(int *)g_effectRecordIds0,
	(int *)g_effectRecordIds6,
	(int *)g_effectRecordIds7,
	(int *)g_effectRecordIds8,
	(int *)g_effectRecordIds9,
	(int *)g_effectRecordIds10,
	(int *)g_effectRecordIds11,
	(int *)g_effectRecordIds12,
	(int *)g_effectRecordIds13,
	(int *)g_effectRecordIds14,
	(int *)g_effectRecordIds15,
	(int *)g_effectRecordIds16,
	(int *)g_effectRecordIds17,
	(int *)g_effectRecordIds18,
	(int *)g_effectRecordIds19,
	(int *)g_effectRecordIds20,
	(int *)g_effectRecordIds21,
	(int *)g_effectRecordIds22,
	(int *)g_effectRecordIds23,
	(int *)g_effectRecordIds24
};

// Address: 0x001EEB54
DWORD g_effectRecordIdsSpare_MAYBE[5] = {
	0xb, 0x13, 0xc, 0xd, 0
};

// Address: 0x00230DC8
int g_effectReadState_MAYBE = 0;

// Address: 0x00230DD0
EffectFileState g_effectFileStates[25] = { 0 };

// Address: 0x00230F60
EffectRecordList g_effectSharedRecords[25] = { 0 };

// Address: 0x00231028
// Layout: stand-in (0x380 bytes of this object's .bss that no code reads, behind the shared records; what they
// are is not known)
BYTE g_effectScratch_MAYBE[0x380] = { 0 };
