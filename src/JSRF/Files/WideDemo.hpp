/* Play demo files (A:\Media\Title\playdemoNN.dat, A:\Media\Ending\playdemo01.dat): their layout (...Disc) and the
loader that builds the game's structures from them (see WideFiles.hpp).

The file is a header (count, chapter and mission, four character ids), then count entries of 0x1C bytes from 0x18.
An entry has the offsets of four player records (0x34 bytes, each followed by its input stream) and of an array of
camera entries (0x30 bytes). The input streams and camera keys stay in the file's block. The game writes to the
built player records, never to the file.

Debug key files (D:\KeyNN.dat) and the mission file's recordings also use PlayerRecordDisc. In a file the stream is
at sizeof(PlayerRecordDisc), not after the in-memory SomePerPlayerObjMember, which has another size. For records
made in memory (the key editor's), use PlayerRecordStream. */

#ifndef WIDEDEMO_HPP
#define WIDEDEMO_HPP

#include <xtl.h>
#include <stddef.h>

struct SomePerPlayerObjMember;
struct CameraAnim;

// A player record in a file (0x34 bytes). In every file inputRecord is 0x34 and path is 0.
struct PlayerRecordDisc {
	UINT   state;             // 0x00, 1 replays the stream
	UINT   startFlags;        // 0x04
	float  startSpeed;        // 0x08
	float  startPos[3];       // 0x0C
	UINT   startAngleX;       // 0x18
	UINT   startAngleMaybe;   // 0x1C
	UINT   startAngleZ;       // 0x20
	UINT   movementState;     // 0x24
	UINT   recordOffset;      // 0x28
	UINT   inputRecord;       // 0x2C, offset from the start of the record
	UINT   path;              // 0x30
};
static_assert(sizeof(PlayerRecordDisc) == 0x34, "PlayerRecordDisc");
static_assert(offsetof(PlayerRecordDisc, startPos) == 0x0C, "PlayerRecordDisc::startPos");
static_assert(offsetof(PlayerRecordDisc, recordOffset) == 0x28, "PlayerRecordDisc::recordOffset");
static_assert(offsetof(PlayerRecordDisc, inputRecord) == 0x2C, "PlayerRecordDisc::inputRecord");
static_assert(offsetof(PlayerRecordDisc, path) == 0x30, "PlayerRecordDisc::path");

// A camera entry of the file (0x30 bytes)
struct DemoCamDisc {
	UINT   frames;            // 0x00, frames to stay on this entry
	UINT   flags;             // 0x04
	UINT   mode;              // 0x08
	UINT   keys;              // 0x0C, offset of a camera motion in the file, 0 for none
	float  eye[3];            // 0x10
	float  target[3];         // 0x1C
	UINT   projection;        // 0x28
	UINT   angle;             // 0x2C
};
static_assert(sizeof(DemoCamDisc) == 0x30, "DemoCamDisc");
static_assert(offsetof(DemoCamDisc, keys) == 0x0C, "DemoCamDisc::keys");
static_assert(offsetof(DemoCamDisc, eye) == 0x10, "DemoCamDisc::eye");
static_assert(offsetof(DemoCamDisc, target) == 0x1C, "DemoCamDisc::target");
static_assert(offsetof(DemoCamDisc, angle) == 0x2C, "DemoCamDisc::angle");

// An entry (0x1C bytes). Offsets are from the start of the file.
struct DemoEntryDisc {
	UINT   frames;            // 0x00, how long the entry plays
	UINT   players[4];        // 0x04, offsets of player records, 0 for none
	UINT   cameras;           // 0x14, offset of cameraCount DemoCamDisc, or 0
	UINT   cameraCount;       // 0x18
};
static_assert(sizeof(DemoEntryDisc) == 0x1C, "DemoEntryDisc");
static_assert(offsetof(DemoEntryDisc, players) == 0x04, "DemoEntryDisc::players");
static_assert(offsetof(DemoEntryDisc, cameras) == 0x14, "DemoEntryDisc::cameras");

struct DemoFileDisc {
	UINT   count;             // 0x00
	UINT   chapterAndMission; // 0x04, mission digits 3-4 in the low byte, the chapter in the next
	int    charIds[4];        // 0x08, character id + 1 of players 1-4
	DemoEntryDisc entries[1]; // 0x18
};
static_assert(sizeof(DemoFileDisc) == 0x18 + 0x1C, "DemoFileDisc");
static_assert(offsetof(DemoFileDisc, entries) == 0x18, "DemoFileDisc::entries");

// One entry of the camera path (CDemoCamera::Exec0Default)
struct DemoCamEntry {
	UINT             frames;   // frames to stay on this entry
	UINT             flags;
	UINT             mode;     // below 4: attached to that player
	CameraAnim *     keys;     // animation of the camera, or NULL
	D3DVECTOR        eye;
	D3DVECTOR        target;
	DWORD            projection_MAYBE;
	DWORD            angle_MAYBE;
};
// One entry of the demo file
struct DemoEntry {
	UINT                     frames;      // how long the entry plays
	SomePerPlayerObjMember * players[4];  // globals 0x14D-0x150, NULL for none
	DemoCamEntry *           cameras;     // NULL for none
	UINT                     cameraCount;
};

// Builds a demo file's entries, with their player records and camera entries, in one block that's freed with the
// file's
DemoEntry * WideLoadDemo(const DemoFileDisc * file);

// Builds a player record from a file's, with its input stream at `stream` and no path
void WidePlayerRecord(SomePerPlayerObjMember * out, const PlayerRecordDisc * disc, DWORD * stream);
// Turns a player record back into the file's layout
void WidePlayerRecordDisc(PlayerRecordDisc * out, const SomePerPlayerObjMember * record);
// The input stream after a record made in memory (the key editor's blocks)
DWORD * PlayerRecordStream(SomePerPlayerObjMember * record);

#endif
