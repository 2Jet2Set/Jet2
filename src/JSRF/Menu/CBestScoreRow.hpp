/* A row of the best-score list of a stage in the full garage menu (vtable 0x001D8F20, 0xD8 bytes,
BestScoreRow); the page CStageScores makes five of them, one per rank. */
#ifndef CBESTSCOREROW_HPP
#define CBESTSCOREROW_HPP

#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"

struct CBestScoreRow : CActBase {
	DWORD         unused_0x44;
	UINT          stage;        // 0x48, constructor argument: index of the stage
	UINT          row;          // 0x4C, rank shown (the constructor's rank - 1)
	int           kind;         // 0x50, eTESTRUN of the list: 1 is Jet Tech (scored in points)
	DWORD         stageId;      // 0x54, g_iStageIndexToId[stage]
	ePLAYERCHARID character;    // 0x58, who made the score
	DWORD         score;        // 0x5C, points or frames
	DWORD         scoreRank;    // 0x60, grade of a Jet Tech score
	DWORD         timeRank;     // 0x64, grade of a time
	DWORD         date;         // 0x68, month in the high word, day in the low
	DWORD         frames;       // 0x6C, copy of score
	UINT          minutes;      // 0x70, of the time (SplitTime)
	UINT          seconds;      // 0x74
	int           hundredths;   // 0x78
	Progress *    rowFrame;     // FileGet(eFILETYPE_GARAGE, 0, 2, row + 0xE)
	Progress *    portrait;     // 0x80, FileGet(eFILETYPE_GARAGE, 0, 2, someCharIdMapping[character] + 0x1D)
	float         matrix[16];   // 0x84, the place of the portrait
	D3DVECTOR     position;     // 0xC4
	UINT          state;        // 0xD0, 0 and 1 start, 3 runs
	DWORD         timer_MAYBE;

	CBestScoreRow(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int rank, int testRun, UINT stgIndex);   // 0x0011F1C0
	virtual ~CBestScoreRow();                                       // 0x0011EDA0, scalar deleting destructor 0x0011F3A0
	virtual void Exec0Default();                                   // 0x0011EDB0
	virtual void DrawListDefault(unsigned phase);                // 0x0011EDE0

	void SplitTime();

	// Not overridden: execute and draw as in the Default state. Inline (COMDAT),
	// folded by the linker into 0x000AECC0 and 0x000B3DE0.
	void Exec0CoveredPause()   { Exec0Default(); }
	void DrawListCoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
