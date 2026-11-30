/* A member of the portal manager (Timer): the line it moved along and where the portal it crossed
leads. The members of the teleporter and death warp managers have the same layout up to the links. */
#ifndef PORTALMEMBER_HPP
#define PORTALMEMBER_HPP

#include "../../MUSASHI/CollisionPlane.hpp"

// A member tested against the portals (0x48 bytes)
struct PortalMember {
	SegmentRecord          line;        // 0x00
	PortalMember * *  prevNext;    // 0x30
	PortalMember *    next;        // 0x34
	BOOL                  crossed;     // 0x38
	D3DVECTOR             destination; // 0x3C, of the portal crossed
};

#endif
