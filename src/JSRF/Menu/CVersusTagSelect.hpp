/* The versus menu's page on which the four players pick the tags they spray (action 0x1DE7, vtable 0x001DE828,
VersusTagSelectStart, CVersusTagCamera and VersusTagDraw), spelled out by offset as far as they use it. */
#ifndef CVERSUSTAGSELECT_HPP
#define CVERSUSTAGSELECT_HPP

#include "../Event/Action.hpp"

// The tags of a player (0x30 bytes, four of them at 0x62C): for each size the number of the custom tag
// (negative: none, -1 for a soul tag; the kind marker pickKind for a custom one) and the number of the
// tag that is selected
struct PlayerTags {
	int custom[6];     // 0x00
	int selected[6];   // 0x18
};
// How long a player holds each direction (four per player)
struct VsRepeat {
	UINT up;           // 0x00, the pad button 0x1000
	UINT down;         // 0x04, 0x2000
	UINT left;         // 0x08, 0x4000
	UINT right;        // 0x0C, 0x8000
};

// What a player has picked (0x38 bytes, four of them at 0x54C of CVersusTagSelect)
struct VsPlayer {
	int   state;       // 0x00, 0 at first; 1 choosing the kind of tag, 2 and 4 moving through the lists, 5 and 6 done
	int   kindColumn;    // 0x04, the column of the kind row, 0 to 9
	DWORD startKind_MAYBE;    // 0x08, 8 at first
	int   soul;        // 0x0C, the tag picked, -1 none
	int   colour;      // 0x10, the global 0x1BC + player: -1 when the player is not in the game
	UINT  type;        // 0x14, the kind of tag (eTAGTYPE), 0 to 4 graffiti sizes, 5 and on custom
	UINT  pickedSize;    // 0x18
	int   picked[5];   // 0x1C, the tag picked for each kind, -1 none
	DWORD unused_0x30;    // 0x30
	// (0x34 below)
	int   pickKind;    // 0x34, 8 at first: what tags[].custom receives for a custom tag
};

struct CVersusTagSelect : CActBase {
	DWORD        mountedPort;                // 0x44, port of the memory unit that is mounted
	DWORD        mountedSlot;                // 0x48, its slot
	char         mountedDrive;                // 0x4C, the drive letter of the mounted unit, 0 when none
	BYTE         pad_0x4D[0x58 - 0x4D];
	DWORD        devices;                 // 0x58, the pads connected (XGetDevices)
	int          missingPad;              // 0x5C, the first player whose pad is missing
	BYTE         pad_0x60[0x64 - 0x60];
	UINT         state;                   // 0x64, 0-0xB, Exec0Default
	BYTE         pad_0x68[0x6C - 0x68];
	DWORD        usedTags_MAYBE[8];             // 0x6C
	int          hasLoadedTags_MAYBE;                // 0x8C, the result of reading the hard disk tags, 0 when none is loaded
	BYTE         pad_0x90[0x11C - 0x90];
	BYTE         loaded[0x118];           // 0x11C, set when the tag in the slot was read
	BYTE         kind[0x118];             // 0x234, the size of the tag in the slot
	BYTE         pad_0x34C[0x54C - 0x34C];
	VsPlayer players[4];              // 0x54C
	PlayerTags tags[4];               // 0x62C
	VsRepeat repeat[4];               // 0x6EC
	float        pulseRate;               // 0x72C, 1.0
	float        pulse;               // 0x730, the pulse of the highlight, 0 to 1 (rate pulseRate, 1/30 of it a frame)
	BYTE         pulseAlpha_MAYBE;               // 0x734, 100
	BYTE         pulseRed;               // 0x735, the colour of the pulse of the highlight
	BYTE         pulseGreen;
	BYTE         pulseBlue;
	BYTE         highlightAlpha;               // 0x738, the alpha of the other highlight, 100-255 and back
	BYTE         highlightFading;               // 0x739, set while it goes down
	BYTE         pad_0x73A[0x73C - 0x73A];

	CVersusTagSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x001346F0
	virtual ~CVersusTagSelect();                                              // 0x00134880, scalar deleting destructor 0x00134D50
	virtual void Exec0Default();                                          // 0x00134F00
	virtual void DrawListDefault(unsigned phase);                       // 0x00134B30

	int  HasAllPads();
	void ResetPicks();
	void StartSelection();
	void AssignFreeTags();
	int  IsBackPressed_MAYBE();
	void DrawTagNumber(int player);
	int  TagSetOffset_MAYBE();
	void ReadKindRowInput(int player);
	void ReadFirstMenuInput(int player);
	int  IsTagFree(int soul, int number, int player);
	void DrawPlayerRow(int player);
	int  FindFreeTag(int soul, UINT kind, int from, int backwards, int player);
	void ReadTagListInput(int player);
	void StepPlayer(int player);
	void WriteSaveName(BOOL large, int slot);

	int  ReadTagFile(char drive, int index, int slot);
	int  ReadTagHeader(char drive, int index, int slot);
	BOOL ReadTag(int index, int slot);
	int  ReadHardDiskTags(int unit);
	int  CopyTagToSurface(int surface, int index, int slot);
	int  SavePicks();
	void UnmountMemoryUnit();
	int  MountMemoryUnit(DWORD port, DWORD slot, DWORD * result);
	void MakeQuads();
	void ReleaseQuads();
	void MakeTagSurfaces();
	void ReleaseTagSurfaces();
	void DrawSizeBars(int player);
	void PlayMenuSound(UINT soundId);   // the body is CCharacterGrid's, folded with it
	void DrawPlayerBar(int player);
	void DrawBackground();
	void DrawTitleFrame();
	void DrawTags(int player);
	void StepPulse();
};

#endif
