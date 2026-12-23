/* Parameter blocks of a player's .bin, and the game's records built from them (see WideFiles.hpp).

A player's .bin (D:\Media\Player\<name>.bin) and its size class's animations (<size>.bin) have four sections. The
first has the player's parameters (PlayerStats, then the collision sphere template at 0xB40), the fourth a table
with the part flags of frames at 0x900. Only those two have offsets, where the game has pointers (ColliderSphere,
FrameFlagLists). The rest is read in place. */

#ifndef WIDEPEOPLE_HPP
#define WIDEPEOPLE_HPP

#include <xtl.h>
#include <stddef.h>

// The player's collision sphere template, at 0xB40 of the first section: partCnt plain parts and the bounding sphere.
// The offset is from the start of the section.
struct PlayerSphereDisc {
	UINT   parts;       // 0x00, offset of partCnt ColliderSpherePart, 0: none
	UINT   partCnt;     // 0x04
	float  bounds[4];   // 0x08, x, y, z, radius
};
static_assert(sizeof(PlayerSphereDisc) == 0x18, "PlayerSphereDisc");
static_assert(offsetof(PlayerSphereDisc, partCnt) == 0x04, "PlayerSphereDisc::partCnt");
static_assert(offsetof(PlayerSphereDisc, bounds) == 0x08, "PlayerSphereDisc::bounds");
static const UINT PLAYER_SPHERE_AT = 0xB40;

// Part flags of frames, at 0x900 of the fourth section: 31 lists, then the number in use. A list has an animation and
// count frames of 4 bytes. The offset is from the start of the section and only valid for lists in use.
struct PlayerFlagListDisc {
	int    animation;   // 0x00
	UINT   flags;       // 0x04, offset of count frames of 4 bytes
	UINT   count;       // 0x08
	int    unused0C;    // 0x0C
};
struct PlayerFlagListsDisc {
	PlayerFlagListDisc lists[31];   // 0x00
	UINT                count;      // 0x1F0
};
static_assert(sizeof(PlayerFlagListDisc) == 0x10, "PlayerFlagListDisc");
static_assert(offsetof(PlayerFlagListDisc, flags) == 0x04, "PlayerFlagListDisc::flags");
static_assert(offsetof(PlayerFlagListDisc, count) == 0x08, "PlayerFlagListDisc::count");
static_assert(sizeof(PlayerFlagListsDisc) == 0x1F4, "PlayerFlagListsDisc");
static_assert(offsetof(PlayerFlagListsDisc, count) == 0x1F0, "PlayerFlagListsDisc::count");
static const UINT PLAYER_FLAGS_AT = 0x900;

struct ColliderSphere;
struct FrameFlagLists;

// Builds the sphere template from the first section, which starts at block. Its parts stay in the file. Freed with
// the block.
ColliderSphere * WideBuildPlayerSphere(const void * block);
// Builds the flag lists from the fourth section, which starts at table. The flags stay in the file. Freed with the
// block.
FrameFlagLists * WideBuildFrameFlags(const void * table);

#endif
