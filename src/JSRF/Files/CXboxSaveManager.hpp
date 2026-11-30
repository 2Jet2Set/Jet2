/* JSRF Decompilation: JSRF/Files/CXboxSaveManager.hpp
Saved games on the hard disk and memory units (g_XboxSaveManager).
*/

#ifndef CXBOXSAVEMANAGER_HPP
#define CXBOXSAVEMANAGER_HPP

#include <xtl.h>

// 0x50 bytes: CXboxSaveManager::ReadSaveHeaders steps by 0x50 and
// CheckHeadersSigned keeps nine on the stack (0x2D0 bytes)
struct SXboxSaveInfoHeader {
	BOOL   lastHeader;
	BOOL   alsoLastHeader;
	BOOL   spaceAvailable;
	int    signState;
	USHORT alwaysZero;
	BYTE   unknown[0x3E];
};

struct CXboxSaveManager {
	// Can't find anything that uses these members
	unsigned unused0x0;
	unsigned unused0x4; // 0xFFFFFFFF
	unsigned unused0x8;

	~CXboxSaveManager() { }

	BOOL CreateSave(char cDriveLetter, void* lpvFileBuffer, DWORD unused); // ret 0xC: a third, unused argument
	int GetBlocksNeeded(DWORD dwHeaderNo);
	int SignFile(char cDriveLetter, char* unused);
	int SignSave();
	BOOL SaveGame(char cDriveLetter, void* lpvSaveData, DWORD unused); // ret 0xC: a third, unused argument
	BOOL ReadSaveHeader(DWORD dwHeaderNo, SXboxSaveInfoHeader* buffer);
	BOOL ReadSaveHeaders(SXboxSaveInfoHeader* buffer);
	BOOL CheckHeadersSigned(SXboxSaveInfoHeader* buffer);
	BOOL SaveDataExists(SXboxSaveInfoHeader* buffer);

	void Nop3Arg(int header, int alwaysZero_MAYBE, char* name); // its calls are eliminated
};
extern CXboxSaveManager g_XboxSaveManager;

// Called by CActSequence::Init()
BOOL CheckSaveIntegrity();

#endif
