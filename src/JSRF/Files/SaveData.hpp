/* Save data and related runtime state */

#ifndef SAVEDATA_HPP
#define SAVEDATA_HPP

#include <xtl.h>


// Playable character IDs
enum ePLAYERCHARID {
    ePLAYERCHARID_BEAT,
    ePLAYERCHARID_CORN,
    ePLAYERCHARID_GUM,
    ePLAYERCHARID_COMBO,
    ePLAYERCHARID_RHYTH,
    ePLAYERCHARID_SODA,
    ePLAYERCHARID_YOYO,
    ePLAYERCHARID_NT3000,
    ePLAYERCHARID_GARAM,
    ePLAYERCHARID_BOOGIE,
    ePLAYERCHARID_CUBE,
    ePLAYERCHARID_LOVESHOCKERS,
    ePLAYERCHARID_POISONJAM,
    ePLAYERCHARID_NOISETANK,
    ePLAYERCHARID_IMMORTALS,
    ePLAYERCHARID_DOOMRIDERS,
    ePLAYERCHARID_RAPID99,
    ePLAYERCHARID_POTTS,
    ePLAYERCHARID_GOUJI,
    ePLAYERCHARID_ROBOY,
    ePLAYERCHARID_CLUTCH,
    ePLAYERCHARID_JAZZ,
    ePLAYERCHARID_AKUMU,
    ePLAYERCHARID_ZEROBEAT
};

struct sdData {
	DWORD m_dwReturnChapterNo;
	DWORD m_dwReturnMissionNo;
	DWORD m_dwSpawnPosIndex;
	DWORD m_dwPlaytimeFrames;
	DWORD m_dwUnlockedChars;

	// Flags read and written by missions
	DWORD m_dwChapterFlags[16]; // reset every chapter
	DWORD m_dwGlobalFlags [16]; // never reset
	DWORD m_dwSpecialFlags[16]; // never reset; tutorials and street challenges

	DWORD m_dwSpawnedSouls  [8]; // souls that have appeared on the streets
	DWORD m_dwCollectedSouls[8]; // souls the player has picked up
	DWORD m_dwHeldSouls     [8]; // souls that can be used (not stolen)

	DWORD m_dwUnusedPerStageBitmask[16];

	// Which tags are sprayed and by whom, by stage, tag ID and player/rival tag. An entry has 3 bits per "G" mark: 7
	// if unpainted, or 0-3 for player 1-4 (rivals are players 2-4 in story mode). Rival tags don't count towards
	// completion and can be painted over.
	DWORD m_dwTagState[16][80][2];

	struct sdSettings {
		float    m_fVolumeMusic;
		float    m_fVolumeSfx;
		BOOL     m_bRumbleEnabled;
		unsigned m_dwUnused[29];
	} m_Settings;

	DWORD m_dwGarageMusic;
	DWORD m_dwUnusedBitfield[8];

	// Sewer switches at offset 0 then noise tanks at offset 3
	DWORD m_dwMiscObjectives[32];

	struct sdTestRunScore {
		DWORD         m_dwScore;
		unsigned char m_ucCharacter;
		unsigned char m_ucScoreRank; // used by Jet Tech
		unsigned char m_ucTimeRank;  // used by the other test runs
		unsigned char padding;
	} m_HighScores[16][4][5];

	DWORD m_dwClutchTimer;
	DWORD m_dwUnusedTimer;

	DWORD m_dwSelectedTags     [5]; // as in CSaveData, for P1 in single player
	DWORD m_dwCustomTagSelected[5]; // as in CSaveData, for P1 in single player

	DWORD m_dwEventsSeen[16];
};

// Lists of state flags
enum eFLAGLIST {
	eFLAGLIST_MISSION,
	eFLAGLIST_CHAPTER,
	eFLAGLIST_GLOBAL,
	eFLAGLIST_SPECIAL
};

// Tag sizes
enum eTAGTYPE {
	eTAGTYPE_SS,
	eTAGTYPE_S,
	eTAGTYPE_M,
	eTAGTYPE_L,
	eTAGTYPE_XL,
	eTAGTYPE_GRAFFITISTOP
};

// Test run categories
enum eTESTRUN {
	eTESTRUN_GRAFFITI,
	eTESTRUN_TECH,
	eTESTRUN_DASH,
	eTESTRUN_FLAG
};

// Unpacked version of sdTestRunScore
struct STestRunScoreUnpacked {
	DWORD         m_dwScore;
	ePLAYERCHARID m_Character;
	DWORD         m_dwScoreRank; // used by Jet Tech
	DWORD         m_dwTimeRank;  // used by the other test runs
	DWORD         m_dwYear;      // unused timestamp from here on
	DWORD         m_dwMonth;
	DWORD         m_dwDay;
	DWORD         m_dwHour;
	DWORD         m_dwMinute;
	DWORD         m_dwSecond;
};

enum eTIMER {
	eTIMER_DEATHBALLPRACTICE,
	eTIMER_CLUTCH,
	eTIMER_UNUSED
};

// Shown in the save/load menu
struct SSaveDescription {
	DWORD m_dwChapter;
	DWORD m_dwPlaytimeSeconds;
};

// Shared scratch memory. Saves are decoded here, and a copy of the active save is kept here while a tutorial, test
// run or unused mode borrows it.
union ScratchPad {
	sdData saveData;
	float  vector[6896];
	BYTE   whole[0x20000];
};
extern __declspec(align(32)) ScratchPad g_scratchPad;

static const int GARAGE_RADIO = 0x6F;   // the garage's music on Shuffle

// Save data and related state at runtime
struct CSaveData {
	sdData m_SaveData;
	sdData m_SaveBack; // the save data during test runs and tutorials

	DWORD  m_dwMissionFlags[16];       // reset on every mission change
	DWORD  m_dwDeathBallPracticeTimer; // for the Jazz sequence in Future Site

	// Indexed like sdData.m_HighScores. TRUE if the score is the most recent and made the leaderboard.
	BOOL m_bMostRecentHighScore[16][4][5];

	// By single/multiplayer, then gang (GGs, Golden Rhinos/Zero Beat, Poison Jam, Immortals) or player, then size
	DWORD m_dwSelectedTags    [2][4][5]; // IDs of tags in use
	BOOL  m_bCustomTagSelected[2][4][5]; // TRUE if the tag ID is in the custom graffiti list

	UINT  GetReturnChapterNo();
	UINT  GetReturnMissionNo();
	BOOL  CheckFlagCondition  (DWORD dwCond);
	void  WriteStateFlag      (DWORD dwFlagVal);
	void  IncreaseChapter     ();
	void  SetReturnMissionNo  (DWORD dwVal);
	void  SetSpawnPosIndex    (DWORD dwVal);
	DWORD GetSpawnPosIndex    ();
	void  UnlockCharacter     (ePLAYERCHARID CharId);
	void    LockCharacter     (ePLAYERCHARID CharId);
	BOOL  IsCharacterUnlocked (ePLAYERCHARID CharId);
	BOOL  CheckFlagConditions (DWORD * lpdwConds , DWORD dwCount);
	void  WriteStateFlags     (DWORD * lpdwWrites, DWORD dwCount);
	BOOL  CheckFlagConditionUnpacked(eFLAGLIST FlagList, DWORD dwIndex);
	void  WriteStateFlagUnpacked    (eFLAGLIST FlagList, DWORD dwIndex, DWORD dwVal);
	void  SetSoulSpawned      (DWORD dwSoulId);
	BOOL  GetSoulSpawned      (DWORD dwSoulId);
	void  SetSoulCollected    (DWORD dwSoulId);
	BOOL  GetSoulHeld         (DWORD dwSoulId);
	BOOL  IsSoulSpawnedUncollected(DWORD dwSoulId);
	void  ClearHeldSouls      ();
	void  RestoreHeldSouls    ();
	DWORD GetSoulCount        ();
	DWORD GetTotalSoulsInStage(DWORD dwStageId);
	DWORD GetHeldSoulsInStage (DWORD dwStageId);
	BOOL  GetSoulCollectedByType(eTAGTYPE Type, DWORD dwIndex);
	void  SetUnusedPerStageBitmask(DWORD dwStageId, DWORD dwIndex);
	int   GetTagState         (DWORD dwStageId, DWORD dwIndex, BOOL bRivalTag);
	void  SetTagState         (DWORD dwStageId, DWORD dwIndex, BOOL bRivalTag, DWORD dwVal);
	void  SetTagCovered       (DWORD dwStageId, DWORD dwIndex, BOOL bRivalTag, DWORD dwGangOrPlayer);
	void         SetVolumeSettings   (float   fVolMusic  , float   fVolSfx);
	void  GetVolumeSettings   (float * lpfOutMusic, float * lpfOutSfx);
	void  SetRumbleEnabled    (BOOL bVal);
	BOOL  GetRumbleEnabled    ();
	void  SetMusicShuffle     (DWORD mode);
	DWORD GetMusicShuffle     ();
	void  SetGarageMusic      (DWORD dwSongId);   // GARAGE_RADIO for Shuffle, 0x100 on for custom songs
	DWORD GetGarageMusic      ();
	void  SetUnusedBitfield   (DWORD dwIndex);
	void  SetMiscObjective    (DWORD dwIndex);
	BOOL  GetMiscObjective    (DWORD dwIndex);
	DWORD CountMiscObjectives ();
	BOOL  GetHighScore        (DWORD dwStageId, eTESTRUN Type, DWORD dwRank, STestRunScoreUnpacked * lpOut);
	void  IncreaseTimer       (eTIMER Timer);
	DWORD GetTimer            (eTIMER Timer);
	void  SetTimer            (eTIMER Timer, DWORD frames);
	void  SetSelectedTag      (DWORD dwGangOrPlayer, eTAGTYPE Type, DWORD dwTagId, BOOL bMultiplayer);
	DWORD GetSelectedTag      (DWORD dwGangOrPlayer, eTAGTYPE Type,                BOOL bMultiplayer);
	void  SetCustomTagSelected(DWORD dwGangOrPlayer, eTAGTYPE Type, BOOL  bActive, BOOL bMultiplayer);
	BOOL  GetCustomTagSelected(DWORD dwGangOrPlayer, eTAGTYPE Type,                BOOL bMultiplayer);
	void  SetEventSeen        (DWORD dwEventId);
	BOOL  GetEventSeen        (DWORD dwEventId);
	void  IncreasePlaytime    ();
	DWORD GetSaveDataSize     ();
	BOOL  Decode              (void *    lpvSaveData);
	void  Encode              (void * lpvOutSaveData);
	void  GetSaveDescription  (SSaveDescription * lpOutDesc);
	void  ClearStateFlags     (DWORD Flags);
	void  ResetTimer          (eTIMER Timer);
	void  Reset();
	void  ResetSelectedTags   ();

	void  SaveDataResetTutorial  ();
	void  SaveDataResetTestRun   ();
	void  SaveDataResetUnused    ();
	void  SaveDataBackup         ();
	void  SaveDataRestoreTutorial();
	void  SaveDataRestoreTestRun ();
	void  SaveDataRestoreUnused  ();

	CSaveData();
	virtual ~CSaveData();
	void    AddHighScore(DWORD dwStageId, eTESTRUN Type, STestRunScoreUnpacked * lpScore);
};
extern CSaveData g_SaveData;

// A save slot in the save file buffer
struct SaveSlot {
	BOOL  used;      // 0x00
	DWORD chapter;   // 0x04
	DWORD playtime;  // 0x08, seconds
	DWORD unused_0x0C;
};

// Stage where each graffiti soul is found, -1 for none
extern int g_soullIdToStageIndex[286];

#endif
