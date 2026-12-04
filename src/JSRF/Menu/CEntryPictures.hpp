/* JSRF Decompilation: JSRF/Menu/CEntryPictures.hpp
Declarations for the object at 0x00109900 (see CEntryPictures.cpp): the action CEntryPictures (vtable 0x001D2060, 16 slots), the pictures that
the window of the mission manager shows for the current entry (twelve models of the game
files, type 10), faded in, pulsed and faded out by a state machine.
*/

#ifndef CENTRYPICTURES_HPP
#define CENTRYPICTURES_HPP

#include "../Hud/PopupSprite.hpp"   // CMissionWindow, and the models (Progress)

extern float g_textRowPositions_MAYBE[45][2];
// Layout: stand-in (a macro that views the table from its second float)
#define g_textRowYs_MAYBE ((float (*)[2])((float *)g_textRowPositions_MAYBE + 1)) // the second column of the same table

struct CEntryPictures : CActBase {
	Progress *  models[12];  // 0x44, FileGet(10, 0, 1, n): the models 0x41, 0x3E, 0x3F, 0x40, 0x42, 0x43, 0x44, 0x3D, 0x3B (0x64), 0x46 (0x68), 0x47 (0x6C), 0x45 (0x70)
	int         current;     // 0x74, CMissionWindow::GetPlayerWord(12): the entry that is shown (-1 for none)
	int         previous;    // 0x78, the entry of the last step
	int         shown;       // 0x7C, the model that is drawn
	int         fading;      // 0x80, the model that fades (-1 for none)
	int         player;      // 0x84, CMissionWindow::PlayerCursor (the cursor of the player, 0-3)
	DWORD       unused_0x88;
	UINT        state;       // 0x8C, 2 and 3 fade in, 4 and 5 pulse, 6 and 7 fade out, 8 plays the models in turn
	UINT        counter;     // 0x90
	float       alpha;       // 0x94
	float       alpha2;      // 0x98
	float       pulse;       // 0x9C
	int         pulses;      // 0xA0
	float       scale;       // 0xA4, 1, or 1.4 with two cameras or more
	D3DVECTOR   offset;      // 0xA8, (-32, 24, 1220)
	eACTID      ownerId;     // 0xB4

	CEntryPictures(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID ownerId);
	virtual ~CEntryPictures();                                       // 0x00109B60, scalar deleting destructor 0x0010A0C0
	virtual void Exec0Default();                                   // 0x0010A0E0
	virtual void DrawListDefault(unsigned phase);                // 0x00109B70

	// Inline slots (the Exec0 passes of the other states call Exec0Default; the draw slots are the base body)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	void StartPictureFade(int direction);
	BOOL IsFadeIdle();
	void FollowWindowEntry();
};

#endif
