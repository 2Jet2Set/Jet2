/* JSRF Decompilation: JSRF/Actor/CSysPortalManager.hpp
Portals and the members tested against them (global g_PortalManager, statically
initialized; the object of CSysPortalManager.cpp).
*/

#ifndef CSYSPORTALMANAGER_HPP
#define CSYSPORTALMANAGER_HPP

#include <xtl.h>

struct CSysPortalManager {
	struct Portal *         portals;      // 0x04
	struct Portal * *       portalsTail;  // 0x08
	struct PortalMember *   members;      // 0x0C
	struct PortalMember * * membersTail;  // 0x10

	CSysPortalManager() : portals(NULL), portalsTail(&portals), members(NULL), membersTail(&members) { }

	virtual ~CSysPortalManager();

	struct Portal * AddPortal(struct RaceSectionSource * section, D3DVECTOR * destination);
	void freePortal(struct Portal * portal);
	struct PortalMember * AddMember();
	void calledDuringExec0Default();
	// Folded into the same method of CSysTeleporterManager (0x0001DEF0)
	void UnlinkMember(void * memberToUnlink);
	// Also called on g_TeleporterManager and g_DeathWarpManager (CPlayer::
	// Exec0Default, PlayerHelpers); does not use this
	void SetMemberLine(struct PortalMember * member, D3DVECTOR * previous, D3DVECTOR * position);
};

void ShowSaveLoadErr();

#endif
