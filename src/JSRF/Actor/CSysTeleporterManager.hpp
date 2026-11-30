/* JSRF Decompilation: JSRF/Actor/CSysTeleporterManager.hpp
Teleporters and the members tested against them (global g_TeleporterManager).
*/

#ifndef CSYSTELEPORTERMANAGER_HPP
#define CSYSTELEPORTERMANAGER_HPP

#include <xtl.h>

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

};

#endif
