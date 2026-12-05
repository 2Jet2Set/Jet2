/* JSRF Decompilation: JSRF/Player/PlayerSnapshot.hpp
Declarations for the object at 0x000C3B60 (see PlayerSnapshot.cpp): the class
CPlayerSnapshot (vtable 0x001CDDA0, 0xCC bytes), which holds where the players
are and the directions they face. A single instance (the pointer at
0x00257CEC) exists.
*/

#ifndef PLAYERSNAPSHOT_HPP
#define PLAYERSNAPSHOT_HPP

#include "CPlayer.hpp" // CPlayer
#include "../../MUSASHI/MMatrix.hpp"

#include "../Effect/LightStack.hpp"

struct Progress;

// Three angles of a player (CPlayer::angleX, angleY, angleZ)
struct PlayerAngles {
	int x;
	int y;
	int z;
};

// The destructor is the only virtual function: the vtable has one slot
// The header of the people file (FileGet(eFILETYPE_PEOPLE, 0, 0, 0))
struct PeopleFileHeader {
	Progress ** objects;             // 0x00
	BYTE        pad_0x04[0x18 - 0x04];
	short **    variantAnimations;   // 0x18
	DWORD       unused_0x1C;
	short **    sharedAnimations;    // 0x20
};

struct CPlayerSnapshot {
	virtual ~CPlayerSnapshot();                         // 0x000C3D70
	UINT             count;         // 0x04, players found
	D3DVECTOR        positions[4];  // 0x08
	float            speeds[4];     // 0x38, the speeds of the players
	PlayerAngles angles[4];     // 0x48
	float            directions[4][4]; // 0x78, (0, 0, 1) turned by the angles
	int              angle;         // 0xB8, heading of the direction at g_lightStack.ptrIntoArray1
	FRNG             random;        // 0xBC, seeded with 0x7B
	Progress * *     sharedObjects;      // 0xC0, FileGet type 0xC, entry 0 words 0, 6 and 8
	short * *        variantAnimations;      // 0xC4
	short * *        sharedAnimations;      // 0xC8

	CPlayerSnapshot();                                    // 0x000C3B60
	void CopyPlayers();                               // the positions, angles and speeds of the players
	void SetAngleFromDirection();                               // the heading of the direction at g_lightStack.ptrIntoArray1
};

#endif
