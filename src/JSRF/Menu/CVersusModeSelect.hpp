/* The page of the versus menu on which the players pick the kind of game (action 0x1DE9, vtable 0x001DEA60,
VersusModeSelect), spelled out by offset as far as its code uses it. */
#ifndef CVERSUSMODESELECT_HPP
#define CVERSUSMODESELECT_HPP

#include "../Event/Action.hpp"


// A button of the page (0x14 bytes, 28 of them at 0x68): the rectangle it is drawn in and how it looks
struct VsModeButton {
	int x0;        // 0x00
	int y0;        // 0x04
	int x1;        // 0x08
	int y1;        // 0x0C
	int look;      // 0x10, 0 to 6
};

// What the quads (the COM objects of the device) are made from: 0x3A of them at 0x2CC
struct CVersusModeSelect : CActBase {
	UINT             mode;                 // 0x44, 0-4: what is picked now
	UINT             buttons;              // 0x48, the pad buttons (all four pads merged by MergePadButtons)
	UINT             kind;             // 0x4C
	union {                                // the picks of modes 1 to 4, cleared together when the kind changes
		struct {
			UINT choice;                   // 0x50
			UINT stage;                    // 0x54
			UINT playerCount;              // 0x58
			UINT cursor;                   // 0x5C
		};
		UINT picks[4];
	};
	UINT             stageMask;             // 0x60, the bits of the entries that can be picked
	int              padWaitKind_MAYBE;             // 0x64
	VsModeButton rects[28];            // 0x68
	DWORD            pads[4];              // 0x298, the pads that are connected (XGetDevices bits 1, 2, 4, 8)
	UINT             padCount;             // 0x2A8
	DWORD            repeatDelay;            // 0x2AC
	int              state;                // 0x2B0, 0-10, Exec0Default
	float            pulseRate;            // 0x2B4
	float            pulse;                // 0x2B8, 0 to 1
	BYTE             colour[4];            // 0x2BC
	Motion * motion;               // 0x2C0, FileGet(eFILETYPE_GARAGE, 1, 3, 0)
	Progress * progress;             // 0x2C4, FileGet(eFILETYPE_GARAGE, 1, 2, 0xD), drawn with the motion
	float            frame;                // 0x2C8
	CQuadBatch *   quads[0x3A];          // 0x2CC
	DWORD            created;              // 0x3B4, set while the quads exist
	DWORD            players[4];           // 0x3B8
	int              firstPlayer;            // 0x3C8
	int              secondPlayer;            // 0x3CC
	int              lastStage;            // 0x3D0
	int              fadeFromStage;            // 0x3D4
	UINT             fadeAlpha;            // 0x3D8
	int              fadingOut;            // 0x3DC

	CVersusModeSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x00139970, size 0x3E0
	virtual ~CVersusModeSelect();                                              // 0x001379E0, scalar deleting destructor 0x00139B30
	virtual void Exec0Default();                                          // 0x0013A340
	virtual void DrawListDefault(unsigned drawPass_MAYBE);                   // 0x0013A240

	void MergePadButtons();
	void MakeButtonQuads();
	void ReleaseButtonQuads();
	void LayoutButtons();
	void SetButtonLooks();
	void DrawMotionSprite(float z);
	void DrawLabels(float z);
	void DrawStageGrid(float z);
	void DrawPlayerNumbers(float z);
	void DrawBackdrop(float z);
	void DrawButtonOutlines(float z);
	void DrawButtonShades(float z);
	void DrawStagePicture(float z);
	void DrawRules(float z);
	void DrawPadNotice(float z);
	int  ReadPads();
	void StepModePulse();
	void SetGameGlobals();
	void ReadKindInput();
	void ReadChoiceInput();
	void ReadStageInput();
	void ReadJoinInput();
	int  ReadCursorInput();
	void PlayMenuSound(UINT soundId);   // plays sound soundId (kind 8); the body is CCharacterGrid's, folded with it
};

#endif
