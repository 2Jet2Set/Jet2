/* JSRF Decompilation: JSRF/Actor/CSysTeleporterManager.hpp
Teleporters and the members tested against them (global g_TeleporterManager).
*/

#ifndef CSYSTELEPORTERMANAGER_HPP
#define CSYSTELEPORTERMANAGER_HPP

#include <xtl.h>

// What CMission::runNonblockingCmd hands over (0x60 bytes): the four corners
// of the gate, then the run behind it
struct TeleporterSource {
	D3DVECTOR corners[4];   // 0x00
	D3DVECTOR start;        // 0x30
	D3DVECTOR end;          // 0x3C
	DWORD     pad_0x48[2];
	D3DVECTOR cameraPosition; // 0x50, the player camera after the teleport
	DWORD     unused_0x5C;
};

struct CSysTeleporterManager {
	void *  regions;      // 0x04
	void ** regionsTail;  // 0x08
	void *  members;      // 0x0C
	void ** membersTail;  // 0x10

	CSysTeleporterManager() : regions(NULL), regionsTail(&regions), members(NULL), membersTail(&members) { }
	virtual ~CSysTeleporterManager();

	// Called by CPlayer::CPlayer (PlayerHelpers)
	void * AddMember();
	// Called by CPlayer::~CPlayer
	void UnlinkMember(void * memberToUnlink);
	// Defined in JSRF/EventPlayerTypes
	void calledDuringExec0Default();
	// Called by CMission::FreeBinData (CMission)
	void freeTeleporter(void * teleporterToFree);
	// Makes a teleporter from the mission bin record (0x60 bytes); called by CMission::runNonblockingCmd
	void * AddTeleporter(void * teleporterSource);
	// The body is CSysPortalManager::SetMemberLine's, folded with it
	void SetMemberLine(struct TeleporterMember * member, D3DVECTOR * previous, D3DVECTOR * position);

};

#endif
