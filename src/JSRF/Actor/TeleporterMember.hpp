/* A member of the teleporter manager (CSysTeleporterManager; CPlayer::CPlayer keeps one): the line it moved along and the
run behind the teleporter it crossed, whose end the player state autoskates to. */
#ifndef TELEPORTERMEMBER_HPP
#define TELEPORTERMEMBER_HPP

#include "../../MUSASHI/CollisionPlane.hpp"

// A member tested against the teleporters (0x60 bytes; CPlayer::CPlayer keeps one)
struct TeleporterMember {
	SegmentRecord           line;       // 0x00
	TeleporterMember * * prevNext; // 0x30
	TeleporterMember * next;       // 0x34
	BOOL                   crossed;    // 0x38
	D3DVECTOR              start;      // 0x3C
	D3DVECTOR              end;        // 0x48
	D3DVECTOR              cameraPosition; // 0x54, the player camera after the teleport
};

#endif
