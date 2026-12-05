/* JSRF Decompilation: JSRF/Mission/MissionPlayerState.hpp
Declarations for the object that holds the class MissionPlayerState (see
MissionPlayerState.cpp): the player-tracking state of the stage with the list of
sounds that are played at positions. A single instance (the pointer at
0x00257CE4) exists. Its constructor (0x000C0E00) is the first function of the
object and lies before the range of this file.
*/

#ifndef MISSIONPLAYERSTATE_HPP
#define MISSIONPLAYERSTATE_HPP

#include "../Player/CPlayer.hpp" // CPlayer
#include "../Effect/CLensFlare.hpp" // Progress
#include "../Player/PlayerHelpers.hpp" // vDist, IsSoundPlaying, SetSoundPosition3D
#include "../Stage/GraphSearch.hpp" // GraphSearch
#include "../Player/PlayerSnapshot.hpp" // LightStack
#include "../../MUSASHI/MMatrix.hpp"
#include "../Player/Motion.hpp"

// A sound waiting to be played at a position (0x18 bytes). Entries are made by
// GetEntry for the id that FindFreeSoundCopy gives a sound; the nearest request
// of a frame is kept and played by PlayRequests.
struct SoundRequest {
	int       sound;    // 0x00
	union {
		UINT  handle;   // 0x04, (first argument << 16) | sound id, 0 for a sound already playing
		WORD  halves[2]; // 0x04
	};
	D3DVECTOR position; // 0x08
	float     distance; // 0x14, from the player
};

// A node of the list of the mission objects of a kind (MissionObjectManager)
struct CFlock;
struct MissionObjectNode {
	CFlock *     object;  // 0x00
	MissionObjectNode * next;    // 0x04
};

struct MissionPlayerState {
	int            playerBox;       // 0x00, box of the graph that holds the player, -1 for none
	MissionObjectNode * lists[0x1d]; // 0x04, the mission objects of each kind
	FRNG *         random;         // 0x78
	D3DVECTOR      playerPosition;       // 0x7C, the player's position
	D3DVECTOR      prevPosition;       // 0x88, the previous position
	D3DVECTOR      olderPosition;       // the position before the previous
	D3DVECTOR      olderPositionCopy;       // copy of olderPosition
	UINT           playerMovement;       // movement state of the player
	UINT           prevMovement;       // the one before
	float          playerSpeed;       // forward speed of the player
	D3DVECTOR      moveVector;
	float          moveLength;
	int            angle;          // 0xC8, heading of the direction at g_lightStack.ptrIntoArray1
	void *         tagModel;       // 0xCC, a Progress (FileGet type 0xB kind 1 entry 6)
	Motion *        tagMotion;       // FileGet type 0xB kind 4 entry 4
	float          tagFrame;       // frame for addModOrClamp
	SoundRequest entries[0x40];  // 0xD8
	UINT           entryCount;      // 0x6D8, count of entries

	MissionPlayerState();                                                       // 0x000C0E00
	~MissionPlayerState();                                                      // 0x000C0EB0
	void SetHeading();
	void Exec1_MAYBE();                                                         // empty, folded into 0x00011C90
	void PlayRequests();
	UINT GetEntry(int sound);
	void UpdateFromPlayer();
	UINT RequestSound(UINT group, UINT soundID, D3DVECTOR * position);
	void MoveRequest(int sound, D3DVECTOR * position);
};

extern MissionPlayerState * g_missionPlayer;
extern GraphSearch * g_graphSearch;

// Gives the id of a sound class and index (cdecl)
UINT FindFreeSoundCopy(UINT id, UINT index);

#endif
