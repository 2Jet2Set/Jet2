/* Save data and related runtime state */

#include <string.h>
#include <xtl.h>

#include "SaveData.hpp"
#include "../Event/Action.hpp"
#include "../Menu/RoboyMenuFull.hpp" // resetHighScores
#include "../Sound/CTrtADXStreamManagerXbox.hpp" // eSONG
#include "../../MUSASHI/MMath.hpp" // Random

// The 0x50-byte key before the scrambled save data. The checksum counts the set bits of the scrambled bytes in each
// of eight lanes. Rotate bytes (sign: direction, low three bits: amount) are indexed by destination offset. Lane and
// bit are permutations of 0..7 that move bytes within each group of eight, and bits within each byte.
struct SSaveKey {
	DWORD         m_dwChecksum[8];
	unsigned char m_ucRotate[32];
	unsigned char m_ucLane[8];
	unsigned char m_ucBit[8];
};
extern unsigned g_stageIdToStageIndex[60];
extern UINT g_defaultTagIds[4][5];   // FileManager.cpp

// The save data in the scratch pad
#define SCRATCH_SAVE_DATA ((sdData *)g_scratchPad)

// Address: 0x001EFC88
// Stage index by (low word % 10) + (high word % 10) * 10 of the stage ID. Unused entries are zero.
unsigned g_stageIdToStageIndex[60] = {
	1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	2, 3, 4, 5, 0, 0, 0, 0, 0, 0,
	6, 7, 8, 9, 10, 0, 0, 0, 0, 0,
	11, 12, 13, 14, 15, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

// Address: 0x001EFD78
// Soul IDs marked held, collected and spawned in a new save
unsigned g_defaultHeldSouls[20] = {
	0, 1, 2, 3, 28, 29, 30, 31, 56, 57,
	58, 59, 84, 85, 86, 87, 112, 113, 114, 115
};

// Address: 0x001EFDC8
// More soul IDs spawned in a new save, not collected or held
unsigned g_defaultSpawnedSouls[40] = {
	4, 6, 9, 12, 15, 18, 22, 25, 33, 36,
	38, 41, 44, 46, 50, 53, 60, 63, 67, 69,
	72, 76, 79, 82, 92, 94, 97, 100, 102, 105,
	108, 110, 118, 122, 125, 128, 131, 133, 136, 138
};

// Address: 0x001EFE68
// Four default tag selections, one soul ID per tag size (ResetSelectedTags)
unsigned g_defaultSelectedTags[4][5] = {
	{0, 28, 56, 84, 112},
	{1, 29, 57, 85, 113},
	{2, 30, 58, 86, 114},
	{3, 31, 59, 87, 115}
};

// Address: 0x001EFEB8
char * g_saveDebugNames[62] = {
	"Mission Flag",
	"Chapter Flag",
	"Global Flag",
	"Riddle Tape Flag",
	"Chapter Number",
	"Player",
	"Graffiti Soul Appear",
	"Graffiti Soul Get",
	"Graffiti Soul Possess",
	"Trial",
	"BGM Enable",
	"Noize Tank 0-511",
	"Noize Tank 512-1023",
	"Timer",
	"Beat",
	"Corn",
	"Gum",
	"Combo",
	"Bis",
	"Soda",
	"Yoyo",
	"YoyoB",
	"Galam",
	"Sugar",
	"Cube",
	"LShocker",
	"PJam",
	"NTank",
	"Immortal",
	"HellMets",
	"Rapid99",
	"Pots",
	"Gouji",
	"TypeA",
	"Clutch",
	"Jazz",
	"TypeB",
	"ZeroBeat",
	"Dummy",
	"Garage Park",
	"Sibuya Terminal",
	"Sibuya Central Town",
	"Sibuya Dougen Slope",
	"Sibuya Hikage Street",
	"Kogane Rokkaku Hills",
	"Kogane Underground 1",
	"Kogane kibou Hills",
	"Kogane Underground 2",
	"Kogane Fortified Residence Area",
	"Benten 99 Street",
	"Benten Dinosaur Town",
	"Benten Stadium",
	"Benten Root 0",
	"Benten Farao Park",
	"Jet Graffiti",
	"Jet Tech",
	"Jet Dash",
	"Jet Flag",
	"Mission",
	"Chapter",
	"Global",
	0
};

UINT CSaveData::GetReturnChapterNo() {
	return m_SaveData.m_dwReturnChapterNo;
}

UINT CSaveData::GetReturnMissionNo() {
	return m_SaveData.m_dwReturnMissionNo;
}

// Address: 0x00039B50
BOOL CSaveData::CheckFlagCondition(DWORD dwCond) {
	UINT dwIndex = (dwCond >> 3) & 0xffff;
	DWORD dwList = dwCond & 7;
	BOOL bCondition = (dwCond >> 19) & 1;

	DWORD *lpFlags;
	if (dwList <= 3 && dwIndex < 0x200) {
		switch (dwList) {
			case eFLAGLIST_MISSION:
				lpFlags = this->m_dwMissionFlags;
				break;
			case eFLAGLIST_CHAPTER:
				lpFlags = this->m_SaveData.m_dwChapterFlags;
				break;
			case eFLAGLIST_GLOBAL:
				lpFlags = this->m_SaveData.m_dwGlobalFlags;
				break;
			case eFLAGLIST_RIDDLETAPE:
				lpFlags = this->m_SaveData.m_dwRiddleTapeFlags;
				break;
		}

		return (lpFlags[dwIndex >> 5] >> (dwIndex & 0x1f) & 1) == (DWORD)bCondition;
	}

	return FALSE;
}

// Address: 0x00039BE0
void CSaveData::WriteStateFlag(DWORD dwFlagVal) {
	UINT dwIndex = (dwFlagVal >> 3) & 0xffff;
	DWORD dwList = dwFlagVal & 7;
	BOOL bCondition = (dwFlagVal >> 19) & 1;

	DWORD *lpFlags;
	if (dwList < 4 && dwIndex < 0x200) {
		switch (dwList) {
			case eFLAGLIST_MISSION:
				lpFlags = this->m_dwMissionFlags;
				break;
			case eFLAGLIST_CHAPTER:
				lpFlags = this->m_SaveData.m_dwChapterFlags;
				break;
			case eFLAGLIST_GLOBAL:
				lpFlags = this->m_SaveData.m_dwGlobalFlags;
				break;
			case eFLAGLIST_RIDDLETAPE:
				lpFlags = this->m_SaveData.m_dwRiddleTapeFlags;
				break;
		}

		UINT bit = 1 << (dwIndex & 0x1f);
		lpFlags[dwIndex >> 5] &= ~bit;
		if (bCondition) {
			lpFlags[dwIndex >> 5] |= bit;
		}
	}
}

// Address: 0x00039C70
void CSaveData::IncreaseChapter() {
	this->m_SaveData.m_dwReturnChapterNo++;
}

// Address: 0x00039C80
void CSaveData::SetReturnMissionNo(DWORD dwVal) {
	this->m_SaveData.m_dwReturnMissionNo = dwVal;
}

// Address: 0x00039C90
void CSaveData::SetSpawnPosIndex(DWORD dwVal) {
	this->m_SaveData.m_dwSpawnPosIndex = dwVal;
}

// Address: 0x00039CA0
DWORD CSaveData::GetSpawnPosIndex() {
	return this->m_SaveData.m_dwSpawnPosIndex;
}

// Address: 0x00039CB0
void CSaveData::UnlockCharacter(ePLAYERCHARID CharId) {
	if ((unsigned)CharId < 0x20) {
		m_SaveData.m_dwUnlockedChars |= 1 << CharId;
		g_lpActMan->SetGlobal((eGLOBAL)(CharId + eGLOBAL_STAMINA_BASE), 0xffffffff);
	}
}

// Address: 0x00039CF0
void CSaveData::LockCharacter(ePLAYERCHARID CharId) {
	if ((unsigned)CharId < 0x20) {
		m_SaveData.m_dwUnlockedChars &= ~(1 << CharId);
	}
}

// Address: 0x00039D10
BOOL CSaveData::IsCharacterUnlocked(ePLAYERCHARID CharId) {
	if ((unsigned)CharId < 0x20 && (m_SaveData.m_dwUnlockedChars & (1 << CharId))) {
		return TRUE;
	}

	return FALSE;
}

// Address: 0x00039D40
BOOL CSaveData::CheckFlagConditions(DWORD * lpdwConds, DWORD dwCount) {
	for (int i = 0; i < dwCount; i++) {
		if (CheckFlagCondition(lpdwConds[i]) == 0) {
			return FALSE;
		}
	}

	return TRUE;
}

// Address: 0x00039D80
void CSaveData::WriteStateFlags(DWORD * lpdwWrites, DWORD dwCount) {
	for (int i = 0; i < dwCount; i++) {
		WriteStateFlag(lpdwWrites[i]);
	}
}

// Address: 0x00039DB0
BOOL CSaveData::CheckFlagConditionUnpacked(eFLAGLIST FlagList, DWORD dwIndex) {
	return CheckFlagCondition((dwIndex & 0xffff | 0x10000) << 3 | FlagList & 7);
}

// Address: 0x00039DE0
void CSaveData::WriteStateFlagUnpacked(eFLAGLIST FlagList, DWORD dwIndex, DWORD dwVal) {
	WriteStateFlag(((dwVal & 1) << 0x10 | dwIndex & 0xffff) << 3 | FlagList & 7);
}

// Address: 0x00039E10
void CSaveData::SetSoulSpawned(DWORD dwSoulId) {
	if (dwSoulId < 0x100) {
		this->m_SaveData.m_dwSpawnedSouls[dwSoulId >> 5] |= 1 << (dwSoulId & 0x1F);
	}
}

// Address: 0x00039E40
BOOL CSaveData::GetSoulSpawned(DWORD dwSoulId) {
	if (dwSoulId < 0x100 &&
		(m_SaveData.m_dwSpawnedSouls[dwSoulId >> 5] &
		(1 << (dwSoulId & 0x1F)))) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00039E80
void CSaveData::SetSoulCollected(DWORD dwSoulId) {
	if (dwSoulId < 0x100) {
		this->m_SaveData.m_dwCollectedSouls[dwSoulId >> 5] |= 1 << (dwSoulId & 0x1F);
		this->m_SaveData.m_dwHeldSouls[dwSoulId >> 5] |= 1 << (dwSoulId & 0x1F);
	}
}

// Address: 0x00039EB0
BOOL CSaveData::GetSoulHeld(DWORD dwSoulId) {
	if (dwSoulId < 0x100 &&
		(m_SaveData.m_dwHeldSouls[dwSoulId >> 5] &
		(1 << (dwSoulId & 0x1F)))) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00039EF0
BOOL CSaveData::IsSoulSpawnedUncollected(DWORD dwSoulId) {
	if (dwSoulId < 0x100) {
		DWORD soulBit = 1 << (dwSoulId & 0x1f);
		BOOL isUncollected = ~(m_SaveData.m_dwCollectedSouls[dwSoulId >> 5] & soulBit);
		BOOL isSpawned = m_SaveData.m_dwSpawnedSouls[dwSoulId >> 5] & soulBit;

		if (isUncollected & isSpawned) {
			return TRUE;
		}
	}

	return FALSE;
}

// Address: 0x00039F40
void CSaveData::ClearHeldSouls() {
	for (int i = 0; i < 8; i++) {
		m_SaveData.m_dwHeldSouls[i] = 0;
	}
}

// Address: 0x00039F60
void CSaveData::RestoreHeldSouls() {
	for (int i = 0; i < 8; i++) {
		m_SaveData.m_dwHeldSouls[i] = m_SaveData.m_dwCollectedSouls[i];
	}
}

// Address: 0x00039FD0
DWORD CSaveData::GetHeldSoulCount() {
	DWORD count = 0;
	for (int i = 0; i < 8; i++) {
		DWORD bits = m_SaveData.m_dwHeldSouls[i];
		int bit = 0;

		for (int j = 0; j < 4; j++) {
			if (bits & (1 << (bit + 0))) count++;
			if (bits & (1 << (bit + 1))) count++;
			if (bits & (1 << (bit + 2))) count++;
			if (bits & (1 << (bit + 3))) count++;
			if (bits & (1 << (bit + 4))) count++;
			if (bits & (1 << (bit + 5))) count++;
			if (bits & (1 << (bit + 6))) count++;
			if (bits & (1 << (bit + 7))) count++;

			bit += 8;
		}
	}

	return count;
}

// Address: 0x0003A0A0
DWORD CSaveData::GetTotalSoulsInStage(DWORD dwStageId) {
	DWORD stageIndex =
		g_stageIdToStageIndex[
			(dwStageId & 0xFFFF) % 10 +
			((dwStageId >> 16) % 10) * 10
		];

	DWORD count = 0;
	for (DWORD soulId = 0; soulId < 256; soulId++)
	{
		if (g_soulIdToStageIndex[soulId] == stageIndex)
		{
			count++;
		}
	}

	return count;
}

// Address: 0x0003A130
DWORD CSaveData::GetHeldSoulsInStage(DWORD dwStageId) {
	DWORD dwStageIndex = g_stageIdToStageIndex[
		(dwStageId & 0xffff) % 10 + ((dwStageId >> 0x10) % 10) * 10
	];

	DWORD count = 0;
	for (UINT i = 0; i < 8; i++) {
		DWORD bits = m_SaveData.m_dwHeldSouls[i];
		for (UINT bit = 0; bit < 32; bit += 8) {
			if ((bits & (1 << (bit + 0))) && g_soulIdToStageIndex[i * 32 + bit + 0] == dwStageIndex) count++;
			if ((bits & (1 << (bit + 1))) && g_soulIdToStageIndex[i * 32 + bit + 1] == dwStageIndex) count++;
			if ((bits & (1 << (bit + 2))) && g_soulIdToStageIndex[i * 32 + bit + 2] == dwStageIndex) count++;
			if ((bits & (1 << (bit + 3))) && g_soulIdToStageIndex[i * 32 + bit + 3] == dwStageIndex) count++;
			if ((bits & (1 << (bit + 4))) && g_soulIdToStageIndex[i * 32 + bit + 4] == dwStageIndex) count++;
			if ((bits & (1 << (bit + 5))) && g_soulIdToStageIndex[i * 32 + bit + 5] == dwStageIndex) count++;
			if ((bits & (1 << (bit + 6))) && g_soulIdToStageIndex[i * 32 + bit + 6] == dwStageIndex) count++;
			if ((bits & (1 << (bit + 7))) && g_soulIdToStageIndex[i * 32 + bit + 7] == dwStageIndex) count++;
		}
	}

	return count;

}

// Address: 0x0003A2B0
BOOL CSaveData::GetSoulCollectedByType(eTAGTYPE Type, DWORD dwIndex) {
	DWORD id = Type * 0x1C + dwIndex;
	if (id < 0x100 &&
		(m_SaveData.m_dwCollectedSouls[id >> 5] &
		(1 << (id & 0x1F)))) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0003A2F0
void CSaveData::SetTrialBit(DWORD dwStageId, DWORD dwIndex) {
	DWORD dwStageIndex = g_stageIdToStageIndex[
		(dwStageId & 0xffff) % 10 + ((dwStageId >> 0x10) % 10) * 10
	];
	DWORD *lpBitmask = &this->m_SaveData.m_dwTrials[dwStageIndex];
	*lpBitmask = *lpBitmask | 1 << dwIndex;
}

// Address: 0x0003A340
int CSaveData::GetTagState(DWORD dwStageId, DWORD dwTagIndex, BOOL bRivalTag) {
	if (dwTagIndex != 0xffffffff && dwTagIndex < 0x50) {
		DWORD dwStageIndex = g_stageIdToStageIndex[
			(dwStageId & 0xffff) % 10 + ((dwStageId >> 0x10) % 10) * 10
		];
		return this->m_SaveData.m_dwTagState[dwStageIndex][dwTagIndex][bRivalTag];
	}
	return -1;
}

// Address: 0x0003A3A0
void CSaveData::SetTagState(DWORD dwStageId, DWORD dwTagIndex, BOOL bRivalTag, DWORD dwVal) {
	if (dwTagIndex != 0xffffffff && dwTagIndex < 0x50) {
		DWORD dwStageIndex = g_stageIdToStageIndex[
			(dwStageId & 0xffff) % 10 + ((dwStageId >> 0x10) % 10) * 10
		];
		this->m_SaveData.m_dwTagState[dwStageIndex][dwTagIndex][bRivalTag] = dwVal;
	}
}

// Address: 0x0003A400
void CSaveData::SetTagCovered(DWORD dwStageId, DWORD dwTagIndex, BOOL bRivalTag, DWORD dwGangOrPlayer) {
	if (dwTagIndex != 0xffffffff) {
		DWORD dwGangBits = dwGangOrPlayer & 7;

		// Repeat dwGangBits in all ten 3-bit fields
		DWORD dwTagState = 0;
		for (int i = 0; i < 10; i++) dwTagState = (dwTagState << 3) | dwGangBits;

		DWORD dwStageIndex = g_stageIdToStageIndex[
			(dwStageId & 0xffff) % 10 + ((dwStageId >> 0x10) % 10) * 10
		];
		this->m_SaveData.m_dwTagState[dwStageIndex][dwTagIndex][bRivalTag] = dwTagState;
	}
}

// Address: 0x0003A4A0
// The volumes and the shuffle are also in jsrf.ini, where the launcher sets them (HostSoundSetting, host/window.cpp).
// Menus write both, and jsrf.ini wins over the save.
extern "C" int HostSoundSetting(int which);
extern "C" void HostSoundSettingSet(int which, int value);

void CSaveData::SetVolumeSettings(float fVolMusic, float fVolSfx) {
	this->m_SaveData.m_Settings.m_dwVolumeMusic = *(DWORD *)&fVolMusic;
	this->m_SaveData.m_Settings.m_dwVolumeSfx = *(DWORD *)&fVolSfx;
	HostSoundSettingSet(0, (int)(fVolMusic * 100.0f + 0.5f));
	HostSoundSettingSet(1, (int)(fVolSfx * 100.0f + 0.5f));
}

// Address: 0x0003A4C0
void CSaveData::GetVolumeSettings(float * lpfOutMusic, float * lpfOutSfx) {
	*lpfOutMusic = *(float *)&m_SaveData.m_Settings.m_dwVolumeMusic;
	*lpfOutSfx = *(float *)&m_SaveData.m_Settings.m_dwVolumeSfx;
	if (HostSoundSetting(0) >= 0) *lpfOutMusic = HostSoundSetting(0) / 100.0f;
	if (HostSoundSetting(1) >= 0) *lpfOutSfx = HostSoundSetting(1) / 100.0f;
}

// Address: 0x0003A4E0
void CSaveData::SetRumbleEnabled(BOOL bVal) {
	this->m_SaveData.m_Settings.m_bRumbleEnabled = bVal;
}

// Address: 0x0003A4F0
BOOL CSaveData::GetRumbleEnabled() {
	return m_SaveData.m_Settings.m_bRumbleEnabled;
}

// Stored in an unused settings word to keep the save layout
void CSaveData::SetMusicShuffle(DWORD mode) {
	if (mode > 2) mode = 0;
	this->m_SaveData.m_Settings.unused_0x0C[0] = mode;
	HostSoundSettingSet(2, (int)mode);
}

DWORD CSaveData::GetMusicShuffle() {
	DWORD mode = this->m_SaveData.m_Settings.unused_0x0C[0];
	if (HostSoundSetting(2) >= 0) mode = (DWORD)HostSoundSetting(2);
	return mode <= 2 ? mode : 0;
}

extern "C" unsigned HostCustomMusicKey(int n);   // host/music.cpp
extern "C" int HostCustomMusicFind(unsigned key);

// Shuffle and custom songs are saved as negative numbers, for which the original game plays nothing
// Address: 0x0003A500
void CSaveData::SetGarageMusic(DWORD dwSongId) {
	this->m_SaveData.m_dwGarageMusic = dwSongId == GARAGE_RADIO ? 0x80000000 : dwSongId < 0x100 ? dwSongId : HostCustomMusicKey(dwSongId - 0x100);
}

// Address: 0x0003A510
DWORD CSaveData::GetGarageMusic() {
	DWORD dwSaved = m_SaveData.m_dwGarageMusic;
	return dwSaved == 0x80000000 ? GARAGE_RADIO : dwSaved < 0x100 ? dwSaved : HostCustomMusicFind(dwSaved);
}

// Address: 0x0003A520
void CSaveData::SetBgmEnabled(DWORD dwIndex) {
	if (dwIndex < 0x100) {
		this->m_SaveData.m_dwBgmEnabled[dwIndex >> 5] |= 1 << (dwIndex & 0x1f);
	}
}

// Address: 0x0003A550
void CSaveData::SetNoiseTankDone(DWORD dwIndex) {
	if (dwIndex < 0x400) {
		this->m_SaveData.m_dwNoiseTanks[dwIndex >> 5] |= 1 << (dwIndex & 0x1f);
	}
}

// Address: 0x0003A580
BOOL CSaveData::GetNoiseTankDone(DWORD dwIndex) {
	if (dwIndex < 0x400 &&
		(m_SaveData.m_dwNoiseTanks[dwIndex >> 5] &
		(1 << (dwIndex & 0x1F)))) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0003A5C0
DWORD CSaveData::CountNoiseTanksDone() {
	DWORD count = 0;
	for (int i = 0; i < 32; i++) {
		DWORD bits = m_SaveData.m_dwNoiseTanks[i];
		int bit = 0;

		for (int j = 0; j < 4; j++) {
			if (bits & (1 << (bit + 0))) count++;
			if (bits & (1 << (bit + 1))) count++;
			if (bits & (1 << (bit + 2))) count++;
			if (bits & (1 << (bit + 3))) count++;
			if (bits & (1 << (bit + 4))) count++;
			if (bits & (1 << (bit + 5))) count++;
			if (bits & (1 << (bit + 6))) count++;
			if (bits & (1 << (bit + 7))) count++;

			bit += 8;
		}
	}

	return count;
}

// Address: 0x0003A690
BOOL CSaveData::GetHighScore(DWORD dwStageId, eTESTRUN Type, DWORD dwRank, STestRunScoreUnpacked * lpOut) {
	DWORD dwStageIndex = g_stageIdToStageIndex[
		(dwStageId & 0xffff) % 10 + ((dwStageId >> 0x10) % 10) * 10
	];

	sdData::sdTestRunScore *lpScore = &m_SaveData.m_HighScores[dwStageIndex][Type][dwRank];

	memset(lpOut, 0, sizeof *lpOut);

	switch (Type) {
		case eTESTRUN_GRAFFITI:
		case eTESTRUN_DASH:
		case eTESTRUN_FLAG:
			lpOut->m_dwScore = lpScore->m_dwScore;
			break;
		case eTESTRUN_TECH:
			lpOut->m_dwScore = lpScore->m_dwScore;
	}

	lpOut->m_Character   = (ePLAYERCHARID)lpScore->m_ucCharacter;
	lpOut->m_dwScoreRank = lpScore->m_ucScoreRank;
	lpOut->m_dwTimeRank  = lpScore->m_ucTimeRank;
	return m_bMostRecentHighScore[dwStageIndex][Type][dwRank];
}

// Address: 0x0003A750
void CSaveData::IncreaseTimer(eTIMER Timer) {
	switch (Timer) {
		case eTIMER_MISSION:
			this->m_dwMissionTimer++;
			return;
		case eTIMER_CHAPTER:
			this->m_SaveData.m_dwChapterTimer++;
			return;
		case eTIMER_GLOBAL:
			this->m_SaveData.m_dwGlobalTimer++;
			return;
	}
}

// Address: 0x0003A780
DWORD CSaveData::GetTimer(eTIMER Timer) {
	switch (Timer) {
		case eTIMER_MISSION:
			return this->m_dwMissionTimer;
		case eTIMER_CHAPTER:
			return this->m_SaveData.m_dwChapterTimer;
		case eTIMER_GLOBAL:
			return this->m_SaveData.m_dwGlobalTimer;
		default:
			return 0;
	}
}

// Address: 0x0003A7B0
void CSaveData::SetTimer(eTIMER Timer, DWORD dwFrames) {
	switch (Timer) {
		case eTIMER_MISSION:
			this->m_dwMissionTimer = dwFrames;
			return;
		case eTIMER_CHAPTER:
			this->m_SaveData.m_dwChapterTimer = dwFrames;
			return;
		case eTIMER_GLOBAL:
			this->m_SaveData.m_dwGlobalTimer = dwFrames;
			return;
		default:
			return;
	}
}

// Address: 0x0003A7F0
void CSaveData::SetSelectedTag(DWORD dwGangOrPlayer, eTAGTYPE Type, DWORD dwTagId, BOOL bMultiplayer) {
	this->m_dwSelectedTags[bMultiplayer][dwGangOrPlayer][Type] = dwTagId;
}

// Address: 0x0003A820
DWORD CSaveData::GetSelectedTag(DWORD dwGangOrPlayer, eTAGTYPE Type, BOOL bMultiplayer) {
	return m_dwSelectedTags[bMultiplayer][dwGangOrPlayer][Type];
}

// Address: 0x0003A840
void CSaveData::SetCustomTagSelected(DWORD dwGangOrPlayer, eTAGTYPE Type, BOOL active, BOOL bMultiplayer) {
	this->m_bCustomTagSelected[bMultiplayer][dwGangOrPlayer][Type] = active;
}

// Address: 0x0003A870
BOOL CSaveData::GetCustomTagSelected(DWORD dwGangOrPlayer, eTAGTYPE Type, BOOL bMultiplayer) {
	return m_bCustomTagSelected[bMultiplayer][dwGangOrPlayer][Type];
}

// Address: 0x0003A890
void CSaveData::SetEventSeen(DWORD dwEventId) {
	if (dwEventId < 0x200) {
		this->m_SaveData.m_dwEventsSeen[dwEventId >> 5] |= (1 << (dwEventId & 0x1F));
	}
}

// Address: 0x0003A8C0
BOOL CSaveData::GetEventSeen(DWORD dwEventId) {
	if (dwEventId < 0x200 &&
		(m_SaveData.m_dwEventsSeen[dwEventId >> 5] &
		(1 << (dwEventId & 0x1F)))) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0003A900
void CSaveData::IncreasePlaytime() {
	this->m_SaveData.m_dwPlaytimeFrames++;
}

// Address: 0x0003A910
DWORD CSaveData::GetSaveDataSize() {
	// The key, the save data and 8 extra scrambled bytes
	return sizeof(SSaveKey) + sizeof this->m_SaveData + 0x8;
}

// Address: 0x0003A920
// Returns TRUE if the checksum is wrong
BOOL CSaveData::Decode(void * lpvSaveData) {
	SSaveKey key = *(SSaveKey *)lpvSaveData;
	BYTE * lpbData = (BYTE *)lpvSaveData + sizeof(SSaveKey);
	DWORD adwChecksum[8];
	memset(adwChecksum, 0, sizeof adwChecksum);

	// Decrypt into scratch space
	UINT i = 0;
	do {
		UINT dwLane = i & 7;
		UINT dwDest = key.m_ucLane[dwLane] + (i >> 3) * 8;
		UINT dwByte = lpbData[i];

		if (dwByte & 0x01) adwChecksum[dwLane]++;
		if (dwByte & 0x02) adwChecksum[dwLane]++;
		if (dwByte & 0x04) adwChecksum[dwLane]++;
		if (dwByte & 0x08) adwChecksum[dwLane]++;
		if (dwByte & 0x10) adwChecksum[dwLane]++;
		if (dwByte & 0x20) adwChecksum[dwLane]++;
		if (dwByte & 0x40) adwChecksum[dwLane]++;
		if (dwByte & 0x80) adwChecksum[dwLane]++;

		char cRot = key.m_ucRotate[dwDest & 0x1f];
		int nAmount = cRot;
		if (cRot < 0) nAmount = -nAmount;
		nAmount &= 7;
		UINT dwRotated;
		if (cRot < 0) {
			dwRotated = (dwByte >> (8 - nAmount)) | ((dwByte << nAmount) & 0xff);
		} else {
			dwRotated = ((dwByte << (8 - nAmount)) & 0xff) | (dwByte >> nAmount);
		}

		UINT dwOut = 0;
		for (UINT k = 0; k < 8; k++) {
			dwOut = (dwOut << 1) | (dwRotated >> key.m_ucBit[7 - k] & 1);
		}
		if (dwDest < sizeof(sdData) + 8) {
			g_scratchPad[dwDest] = (BYTE)dwOut;
		}
		i++;
	} while (i < sizeof(sdData) + 8);

	// Verify against key
	for (i = 0; i < 8; i++) {
		if (adwChecksum[i] != key.m_dwChecksum[i]) {
			return TRUE;
		}
	}

	// Values used as table indexes. Saves also come from consoles, emulators and other ports, so only values no real
	// save has are changed.
	sdData & data = *SCRATCH_SAVE_DATA;
	if (data.m_dwReturnChapterNo > 10) return TRUE;
	for (i = 0; i < 5; i++)
		if (!data.m_dwCustomTagSelected[i] && data.m_dwSelectedTags[i] >= 150) data.m_dwSelectedTags[i] = g_defaultTagIds[0][i];
	for (auto & stage : data.m_HighScores)
		for (auto & run : stage)
			for (auto & score : run)
				if (score.m_ucCharacter >= 24) score.m_ucCharacter = 0;
	if (data.m_dwGarageMusic >= 0x50 && data.m_dwGarageMusic < 0x100) data.m_dwGarageMusic = 0x1E;

	m_SaveData = data;

	// Unpack selected tags
	for (i = 0; i < 5; i++) {
		m_dwSelectedTags[0][0][i] = m_SaveData.m_dwSelectedTags[i];
		m_bCustomTagSelected[0][0][i] = m_SaveData.m_dwCustomTagSelected[i];
	}

	return FALSE;

}

// Address: 0x0003AB60
void CSaveData::Encode(void * lpvOutSaveData) {
	UINT i;
	BYTE * lpbData = (BYTE *)lpvOutSaveData + sizeof(SSaveKey);
	// Pack up selected tags
	for (i = 0; i < 5; i++) {
		m_SaveData.m_dwSelectedTags[i] = m_dwSelectedTags[0][0][i];
		m_SaveData.m_dwCustomTagSelected[i] = m_bCustomTagSelected[0][0][i];
	}

	SSaveKey key;

	memset(key.m_dwChecksum, 0, sizeof key.m_dwChecksum);

	for (i = 0; i < 0x20; i++) {
		key.m_ucRotate[i] = (BYTE)Random();
	}

	for (i = 0; i < 8; i++) {
		key.m_ucLane[i] = (BYTE)i;
		key.m_ucBit [i] = (BYTE)i;
	}

	// Shuffle the lanes
	for (i = 0; i < 8; i++) {
		UINT dwSwap = Random() >> 8 & 7;
		BYTE ucTemp = key.m_ucLane[i];
		key.m_ucLane[i] = key.m_ucLane[dwSwap];
		key.m_ucLane[dwSwap] = ucTemp;
	}

	// Shuffle the bits
	for (i = 0; i < 8; i++) {
		UINT dwSwap = Random() >> 8 & 7;
		BYTE ucTemp = key.m_ucBit[i];
		key.m_ucBit[i] = key.m_ucBit[dwSwap];
		key.m_ucBit[dwSwap] = ucTemp;
	}

	// Scramble the save data
	i = 0;
	do {
		UINT dwLane = i & 7;
		UINT dwSource = key.m_ucLane[dwLane] + (i >> 3) * 8;
		UINT dwByte;
		if (dwSource < sizeof(sdData) + 8) {
			dwByte = *((BYTE *)&m_SaveData + dwSource);
		} else {
			dwByte = 0;
		}

		UINT dwPermuted = 0;
		for (UINT k = 0; k < 8; k++) {
			dwPermuted |= (dwByte >> k & 1) << key.m_ucBit[k];
		}

		char cRot = key.m_ucRotate[dwSource & 0x1f];
		int nAmount = cRot;
		if (cRot < 0) nAmount = -nAmount;
		nAmount &= 7;
		UINT dwRotated;
		if (cRot < 0) {
			dwRotated = ((dwPermuted << (8 - nAmount)) & 0xff) | (dwPermuted >> nAmount);
		} else {
			dwRotated = (dwPermuted >> (8 - nAmount)) | ((dwPermuted << nAmount) & 0xff);
		}

		if (dwRotated & 0x01) key.m_dwChecksum[dwLane]++;
		if (dwRotated & 0x02) key.m_dwChecksum[dwLane]++;
		if (dwRotated & 0x04) key.m_dwChecksum[dwLane]++;
		if (dwRotated & 0x08) key.m_dwChecksum[dwLane]++;
		if (dwRotated & 0x10) key.m_dwChecksum[dwLane]++;
		if (dwRotated & 0x20) key.m_dwChecksum[dwLane]++;
		if (dwRotated & 0x40) key.m_dwChecksum[dwLane]++;
		if (dwRotated & 0x80) key.m_dwChecksum[dwLane]++;

		lpbData[i] = (BYTE)dwRotated;
		i++;
	} while (i < sizeof(sdData) + 8);

	*(SSaveKey *)lpvOutSaveData = key;

}

// Address: 0x0003AE00
void CSaveData::GetSaveDescription(SSaveDescription * lpOutDesc) {
	if (!lpOutDesc) return;

	lpOutDesc->m_dwChapter = m_SaveData.m_dwReturnChapterNo;
	lpOutDesc->m_dwPlaytimeSeconds = m_SaveData.m_dwPlaytimeFrames / 60;
}

// Address: 0x0003AE20
// FlagList must be an eFLAGLIST: other values write through an uninitialized pointer
void CSaveData::ClearStateFlags(DWORD FlagList) {
	DWORD * lpFlags;
	switch (FlagList) {
		case eFLAGLIST_MISSION:
			lpFlags = m_dwMissionFlags;
			break;
		case eFLAGLIST_CHAPTER:
			lpFlags = m_SaveData.m_dwChapterFlags;
			break;
		case eFLAGLIST_GLOBAL:
			lpFlags = m_SaveData.m_dwGlobalFlags;
			break;
		case eFLAGLIST_RIDDLETAPE:
			lpFlags = m_SaveData.m_dwRiddleTapeFlags;
			break;
	}
	for (int i = 0; i < 16; i++) lpFlags[i] = 0;

}

// Address: 0x0003AEA0
void CSaveData::ResetTimer(eTIMER Timer) {
	switch (Timer) {
		case eTIMER_MISSION:
			m_dwMissionTimer = 0;
			return;
		case eTIMER_CHAPTER:
			m_SaveData.m_dwChapterTimer = 0;
			return;
		case eTIMER_GLOBAL:
			m_SaveData.m_dwGlobalTimer = 0;
			return;
		default:
			return;
	}
}

// Address: 0x0003AED0
void CSaveData::Reset() {
	memset(&m_SaveData, 0, sizeof m_SaveData);
	m_SaveData.m_dwReturnChapterNo = 0;
	m_SaveData.m_dwPlaytimeFrames = 0;
	m_SaveData.m_dwUnlockedChars = (1 << ePLAYERCHARID_CORN) | (1 << ePLAYERCHARID_GUM) | (1 << ePLAYERCHARID_YOYO);

	for (int i = 0; i < 16; i++) {
		m_dwMissionFlags[i] = 0;
		m_SaveData.m_dwChapterFlags[i] = 0;
		m_SaveData.m_dwGlobalFlags[i] = 0;
		m_SaveData.m_dwRiddleTapeFlags[i] = 0;
	}

	for (int i = 0; i < 8; i++) {
		m_SaveData.m_dwSpawnedSouls[i] = 0;
		m_SaveData.m_dwCollectedSouls[i] = 0;
		m_SaveData.m_dwHeldSouls[i] = 0;
	}

	for (UINT i = 0; i < 20; i++) {
		DWORD dwSoulId = g_defaultHeldSouls[i];
		DWORD dwWord = dwSoulId >> 5;
		DWORD dwBit = 1 << (dwSoulId & 0x1f);
		m_SaveData.m_dwSpawnedSouls[dwWord] |= dwBit;
		m_SaveData.m_dwCollectedSouls[dwWord] |= dwBit;
		m_SaveData.m_dwHeldSouls[dwWord] |= dwBit;
	}

	for (UINT i = 0; i < 40; i++) {
		DWORD dwSoulId = g_defaultSpawnedSouls[i];
		DWORD dwWord = dwSoulId >> 5;
		DWORD dwBit = 1 << (dwSoulId & 0x1f);
		m_SaveData.m_dwSpawnedSouls[dwWord] |= dwBit;
	}

	for (int i = 0; i < 16; i++) {
		m_SaveData.m_dwTrials[i] = 0;
	}

	for (int i = 0; i < 16; i++) {
		for (int j = 0; j < 80; j++) {
			m_SaveData.m_dwTagState[i][j][0] = 0xffffffff;
			m_SaveData.m_dwTagState[i][j][1] = 0xffffffff;
		}
	}

	// Default settings
	float fVolume = 0.85f;
	m_SaveData.m_Settings.m_dwVolumeMusic = *(DWORD *)&fVolume;
	fVolume = 1.0f;
	m_SaveData.m_Settings.m_dwVolumeSfx = *(DWORD *)&fVolume;
	m_SaveData.m_Settings.m_bRumbleEnabled = TRUE;
	m_SaveData.m_dwGarageMusic = eSONG_G_PARK;

	for (int i = 0; i < 32; i++) {
		m_SaveData.m_dwNoiseTanks[i] = 0;
	}

	// Default test run scores
	for (UINT i = 0; i < 16; i++) {
		for (UINT j = 0; j < 4; j++) {
			UINT k = 0;
			for (DWORD dwScore = 198000; dwScore < 216000; dwScore += 3600) {
				switch (j) {
					case eTESTRUN_TECH:
						m_SaveData.m_HighScores[i][j][k].m_dwScore = 5 - k;
						break;
					default:
						m_SaveData.m_HighScores[i][j][k].m_dwScore = dwScore;
						break;
				}
				m_SaveData.m_HighScores[i][j][k].m_ucCharacter = (unsigned char)k;
				m_SaveData.m_HighScores[i][j][k].m_ucScoreRank = 0;
				m_SaveData.m_HighScores[i][j][k].m_ucTimeRank = 0;
				m_SaveData.m_HighScores[i][j][k].padding = 0;
				k++;
			}
		}
	}
	resetHighScores();

	m_SaveData.m_dwChapterTimer = 0;
	m_SaveData.m_dwGlobalTimer = 0;
}

// Address: 0x0003B3C0
void CSaveData::ResetSelectedTags() {
	for (UINT i = 0; i < 2; i++) {
		for (UINT j = 0; j < 4; j++) {
			for (UINT k = 0; k < 5; k++) {
				m_dwSelectedTags[i][j][k] = g_defaultSelectedTags[j][k];
				m_bCustomTagSelected[i][j][k] = FALSE;
			}
		}
	}
}

// Address: 0x0003B420
void CSaveData::SaveDataResetTutorial() {
	// Copy into scratch
	*SCRATCH_SAVE_DATA = m_SaveData;

	Reset();

	// Keep Potts' unlock state, which decides if he's in the Garage
	m_SaveData.m_dwUnlockedChars = SCRATCH_SAVE_DATA->m_dwUnlockedChars & (1 << ePLAYERCHARID_POTTS);

	sdData * lpSaved = SCRATCH_SAVE_DATA;
	for (UINT i = 0; i < 16; i++) {
		m_SaveData.m_dwRiddleTapeFlags[i] = lpSaved->m_dwRiddleTapeFlags[i];
	}

	for (int i = 0; i < 8; i++) {
		m_SaveData.m_dwSpawnedSouls[i] = SCRATCH_SAVE_DATA->m_dwSpawnedSouls[i];
		m_SaveData.m_dwCollectedSouls[i] = SCRATCH_SAVE_DATA->m_dwCollectedSouls[i];
		m_SaveData.m_dwHeldSouls[i] = SCRATCH_SAVE_DATA->m_dwHeldSouls[i];
	}
	m_SaveData.m_dwPlaytimeFrames = SCRATCH_SAVE_DATA->m_dwPlaytimeFrames;

	m_SaveData.m_Settings = SCRATCH_SAVE_DATA->m_Settings;
}

// Address: 0x0003B5A0
void CSaveData::SaveDataResetTestRun() {
	// Back up to scratch
	*SCRATCH_SAVE_DATA = m_SaveData;

	// Reinitialize
	Reset();

	sdData * lpSaved = SCRATCH_SAVE_DATA;
	for (UINT i = 0; i < 16; i++) {
		for (UINT j = 0; j < 4; j++) {
			for (UINT k = 0; k < 5; k++) {
				m_SaveData.m_HighScores[i][j][k] = lpSaved->m_HighScores[i][j][k];
			}
		}
	}
	m_SaveData.m_dwPlaytimeFrames = SCRATCH_SAVE_DATA->m_dwPlaytimeFrames;

	m_SaveData.m_Settings = SCRATCH_SAVE_DATA->m_Settings;
}

// Address: 0x0003B640
void CSaveData::SaveDataResetVsMission() {
	// Back up to scratch
	*SCRATCH_SAVE_DATA = m_SaveData;

	Reset();

	m_SaveData.m_Settings = SCRATCH_SAVE_DATA->m_Settings;
}

// Address: 0x0003B680
void CSaveData::SaveDataBackup() {
	m_SaveBack = m_SaveData;
}

// Address: 0x0003B6A0
void CSaveData::SaveDataRestoreTutorial() {
	// Back up to scratch
	*SCRATCH_SAVE_DATA = m_SaveData;

	m_SaveData = m_SaveBack;

	sdData * lpSaved = SCRATCH_SAVE_DATA;
	for (UINT i = 0; i < 16; i++) {
		m_SaveData.m_dwRiddleTapeFlags[i] = lpSaved->m_dwRiddleTapeFlags[i];
	}

	m_SaveData.m_dwPlaytimeFrames = SCRATCH_SAVE_DATA->m_dwPlaytimeFrames;
}

// Address: 0x0003B6F0
void CSaveData::SaveDataRestoreTestRun() {
	// Back up to scratch
	*SCRATCH_SAVE_DATA = m_SaveData;

	m_SaveData = m_SaveBack;

	sdData * lpSaved = SCRATCH_SAVE_DATA;
	for (UINT i = 0; i < 16; i++) {
		for (UINT j = 0; j < 4; j++) {
			for (UINT k = 0; k < 5; k++) {
				m_SaveData.m_HighScores[i][j][k] = lpSaved->m_HighScores[i][j][k];
			}
		}
	}

	m_SaveData.m_dwPlaytimeFrames = SCRATCH_SAVE_DATA->m_dwPlaytimeFrames;
}

// Address: 0x0003B790
void CSaveData::SaveDataRestoreVsMission() {
	// Back up to scratch
	*SCRATCH_SAVE_DATA = m_SaveData;

	m_SaveData = m_SaveBack;
}

inline CSaveData::~CSaveData() {
}

inline CSaveData::CSaveData() {
	Reset();
}

// Address: 0x0018AD60
// Address: 0x0018C9A0
// Address: 0x001EFFB0
CSaveData g_SaveData;

// Address: 0x0003B7E0
void CSaveData::AddHighScore(DWORD dwStageId, eTESTRUN Type, STestRunScoreUnpacked * lpScore) {
	struct { DWORD dwMinor; DWORD dwMajor; } Id;
	Id.dwMinor = dwStageId;
	Id.dwMajor = dwStageId >> 0x10;
	DWORD dwStageIndex = g_stageIdToStageIndex[(Id.dwMinor & 0xffff) % 10 + (Id.dwMajor % 10) * 10];

	// Only the score added by this call is flagged as most recent
	memset(m_bMostRecentHighScore, 0, sizeof m_bMostRecentHighScore);

	sdData::sdTestRunScore * lpScores = m_SaveData.m_HighScores[dwStageIndex][Type];

	switch (Type) {
		case eTESTRUN_GRAFFITI:
		case eTESTRUN_DASH:
		case eTESTRUN_FLAG:
			// Times: lower is better
			for (UINT dwRank = 0; dwRank < 5; dwRank++) {
				if (lpScores[dwRank].m_dwScore > lpScore->m_dwScore) {
					// Shift worse scores down
					for (UINT i = 4; i > dwRank; i--) {
						lpScores[i] = lpScores[i - 1];
					}

					memset(&lpScores[dwRank], 0, sizeof lpScores[dwRank]);
					lpScores[dwRank].m_dwScore     = lpScore->m_dwScore;
					lpScores[dwRank].m_ucCharacter = (unsigned char)lpScore->m_Character;
					lpScores[dwRank].m_ucScoreRank = (unsigned char)lpScore->m_dwScoreRank;
					lpScores[dwRank].m_ucTimeRank  = (unsigned char)lpScore->m_dwTimeRank;
					m_bMostRecentHighScore[dwStageIndex][Type][dwRank] = TRUE;
					return;
				}
			}
			break;

		case eTESTRUN_TECH:
			// Points: higher is better
			for (UINT dwRank = 0; dwRank < 5; dwRank++) {
				if (lpScores[dwRank].m_dwScore < lpScore->m_dwScore) {
					// Shift worse scores down
					for (UINT i = 4; i > dwRank; i--) {
						lpScores[i] = lpScores[i - 1];
					}

					memset(&lpScores[dwRank], 0, sizeof lpScores[dwRank]);
					lpScores[dwRank].m_dwScore     = lpScore->m_dwScore;
					lpScores[dwRank].m_ucCharacter = (unsigned char)lpScore->m_Character;
					lpScores[dwRank].m_ucScoreRank = (unsigned char)lpScore->m_dwScoreRank;
					lpScores[dwRank].m_ucTimeRank  = (unsigned char)lpScore->m_dwTimeRank;
					m_bMostRecentHighScore[dwStageIndex][Type][dwRank] = TRUE;
					return;
				}
			}
			break;
	}
}
