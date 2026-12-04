/* JSRF Decompilation: JSRF/Menu/CClearScreen.hpp
Types of the object at 0x00072BA0-0x0007409E : CClearScreen, the test-run clear screen. It computes the rank
of a finished test run (Jet Graffiti, Jet Tech, Jet Dash, Jet Flag), enters it
in the save data, creates the result objects and steps through a state machine
(Exec0Default, state, NextState chooses the next one).

The two methods at 0x00072990 and 0x000729B0 are CClearScreen members that sit
in front of the object boundary (see
ClearScreenInput.cpp, which defines them).

The classes named unk_<address> take the address of their vtable (of their first
method for CMissionWindow). The Clear* structs
are partial views of objects reached through GetAction; only the fields read
here are named, by offset.
*/

#ifndef CCLEARSCREEN_HPP
#define CCLEARSCREEN_HPP

#include "CharacterGridMenu.hpp"
#include "../Effect/EffectModel.hpp" // CEffectModel

// The window of the mission manager, the object whose id is at CClearScreen + 0xB8 (the creator
// of the clear screen); defined in CMissionWindow.hpp
#include "../Mission/CMissionWindow.hpp"

// Object with the id CMissionWindow::cameraId; its parent holds the results
struct ClearTarget : CActBase {
};

// Parent of ClearTarget: the results of the run
// Layout: stand-in (a view of the results object, padded up to the words read here)
struct ClearResults : CActBase {
	BYTE  pad_0x44[0xF98 - 0x44];
	DWORD bonus7;
	DWORD unused_0xF9C;
	DWORD bonus8;
	DWORD unused_0xFA4;
	DWORD bonus6;
	DWORD unused_0xFAC;
	DWORD unused_0xFB0;
	int   bonus9Flag;
	DWORD unused_0xFB8;
	int   playerId_MAYBE;
	DWORD unused_0xFC0;
	DWORD effectBase_MAYBE;
	DWORD unused_0xFC8;
	DWORD unused_0xFCC;
	DWORD score;
};

// The mission (id 9); only the stage id is read here
// Layout: stand-in (a view of the mission, padded up to its stage id)
struct ClearMission : CActBase {
	BYTE  pad_0x44[0x104C - 0x44];
	DWORD stageId;      // 0x104C
};

// A player state object (ids 0xC-0x2B); the id at +0x8D4 names the player object
// Layout: stand-in (a view of the player state, padded up to the id read here)
struct ClearPlayerState : CActBase {
	BYTE   pad_0x44[0x8D4 - 0x44];
	eACTID playerObjectId;
};
// Layout: stand-in (a view of the player, padded up to the word read here)
struct ClearPlayer : CActBase {
	BYTE  pad_0x44[0xFBC - 0x44];
	int   playerId_MAYBE;
};

#include "../Mission/CMissionOverlay.hpp"

// Objects created by the clear screen (no names yet). Only the constructors
// and the few methods it calls are declared; the sizes are those of the
// operator new calls.
#include "CClearSprites.hpp"   // clear-screen sprites
#include "../Hud/CResultCounters.hpp"   // result counter used by clear screens
#include "ScreenBars.hpp"   // CScreenBars, the bars
#include "../Hud/CTotalCounter.hpp"   // results message
struct CMissionClock;

// The clear screen (vtable 0x001CCB68, 0xBC bytes)
struct CClearScreen : CActBase {
	DWORD statusFlags;      // flag bits (0x20000000: results reported, 0x40000000: closing)
	DWORD options;      // option bits, from the constructor argument
	DWORD originalOptions;      // copy of the constructor argument
	DWORD unused_0x50;
	DWORD childReady;      // set by an object it creates; 1 when ready
	DWORD unused_0x58;
	DWORD score;      // score
	DWORD bonus7;
	DWORD scoreTimes10;      // score * 10
	DWORD bonus9;
	DWORD bonus8;
	DWORD bonus6;
	DWORD scoreRank;      // score rank (Jet Tech)
	DWORD timeRank;      // time rank (the other test runs)
	DWORD effectBase_MAYBE;
	DWORD stageIndex;
	DWORD stageId;      // stage id
	DWORD scoreIndex;      // stage index
	DWORD clearType;      // clear type (4-5 mission, 9-12 test runs)
	UINT  state;      // state
	DWORD frameCount;      // frame counter
	DWORD unused_0x98;
	DWORD clockId;      // action id of the score display
	DWORD controllerId;      // player
	int   padId;
	eACTID childIds[2];  // action ids of two children
	DWORD revealFlags;      // flag bits
	DWORD totalScore;
	eACTID ownerId;     // action id of the creator

	CClearScreen(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, eACTID windowId, UINT flags);
	virtual ~CClearScreen();
	virtual void Exec0Default();
	virtual void Exec0Event();                      // inline, folded into 0x000AECC0
	virtual void DrawListEvent(unsigned);           // inline, folded into 0x000B3DE0
	virtual void Exec0CoveredPause();               // inline, folded into 0x000AECC0
	virtual void DrawListCoveredPause(unsigned);    // inline, folded into 0x000B3DE0

	BOOL IsSelectPressed();
	void UpdateChildren();
	void ReportToMissionManager();
	UINT NextState(UINT current);
	BOOL IsOnlyPlayerCounted(int clearType, int playerId);
	DWORD FindStageIndex();
	void AddPlayerHighScore();
};

#endif
