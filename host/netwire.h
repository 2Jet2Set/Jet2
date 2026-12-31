#pragma once
// Someone is using this to attack our online server with fake clients. We never agreed to it.
//
// Packets between the game (host/online.cpp) and the world's server, and how they're sealed. Both compile this file.
//
// A packet is a header (kind, protocol number, session) and a body. HELLO, WELCOME, INFOASK and INFO are open. The
// rest are sealed with the session's key (XChaCha20-Poly1305) and numbered. The key comes from an X25519 exchange
// between the game's key for the session and two of the server's: its permanent one and one for the session.
#include <map>
#include <stdint.h>
#include <string.h>
#include <string>
#include "monocypher.h"

namespace wire {

const uint32_t MAGIC = 0x3153324A;   // "J2S1"
const int PROTOCOL = 13;
const int DEFAULT_PORT = 52277;
const size_t HEADER = 12, SEALED = 8 + 16, MAX_PACKET = 1200, MAX_BODY = MAX_PACKET - HEADER - SEALED;
const size_t HELLO_SIZE = 160;       // padded, so no reply is longer than the request
const int MOST_PLAYERS = 64;
const int SHOWN = 24;                // other players sent to a player at most: the nearest in their stage

enum Type : uint8_t {
	HELLO = 1, WELCOME, INFOASK, INFO,                     // open
	JOIN, ACCEPT, REFUSE, BYE,                             // sealed from here
	STATE, STATES, STATUS, UPDATE, PAINT, CHATS, ROSTER, CHOICEASK, CHOICES, PIECEASK, PIECES, NOTICE, EVENT,
	ITEMS,
	LINK, SAVE,                                            // 0.9.16, dropped by older servers
	CLOCK, DID,                                            // both below
	SKIN, SKINASK, SKINS,                                  // skins (below); older servers drop these
	CUP,                                                   // the tournament (CupState)
	TYPES
};
inline bool Sealed(int type) { return type >= JOIN && type < TYPES; }

// LINK: playing as the same player on another device. The launcher's Link page gets a code from the server
// (LINK_MAKE), valid for LINK_SECONDS, to type on the other device (LINK_TAKE). That device's old key is kept as
// online.key.old.
//
// SAVE: the server keeps each player's JSRFDATA.SAV with a revision that goes up on every write. A game asks what's
// there (SAVE_ASK), fetches it in pieces (SAVE_GET), or sends its own with the revision it was based on (SAVE_PUT).
// If that's out of date, the server says what it has, and the game keeps the save played longer (host/sync.cpp).
//
// Neither needs the player to join the world (host/vault.h).
enum { LINK_MAKE = 1, LINK_TAKE };
enum { SAVE_ASK = 1, SAVE_GET, SAVE_PUT };   // replies: what the server has, a piece, a piece taken
const int LINK_SECONDS = 600;
const size_t LINK_CODE = 8, SAVE_MOST = 0x20000;
// Just the digits of a typed code
inline std::string LinkCode(const std::string & typed) {
	std::string code;
	for (char c : typed)
		if (c >= '0' && c <= '9') code += c;
	return code;
}

struct Writer {
	uint8_t data[MAX_PACKET];
	size_t size = 0;
	bool full = false;
	void bytes(const void * p, size_t n) {
		if (size + n > MAX_BODY) { full = true; return; }
		memcpy(data + size, p, n);
		size += n;
	}
	void u8(uint8_t v) { bytes(&v, 1); }
	void u16(uint16_t v) { bytes(&v, 2); }
	void u32(uint32_t v) { bytes(&v, 4); }
	void u64(uint64_t v) { bytes(&v, 8); }
	void str(const std::string & s) { u8((uint8_t)(s.size() < 255 ? s.size() : 255)); bytes(s.data(), s.size() < 255 ? s.size() : 255); }
	size_t room() const { return full ? 0 : MAX_BODY - size; }
};

// Bounds-checked: past the end, every read gives zero and ok is false
struct Reader {
	const uint8_t * p = nullptr;
	size_t left = 0;
	bool ok = true;
	void bytes(void * out, size_t n) {
		if (n > left) { ok = false; left = 0; memset(out, 0, n); return; }
		memcpy(out, p, n);
		p += n;
		left -= n;
	}
	uint8_t u8() { uint8_t v; bytes(&v, 1); return v; }
	uint16_t u16() { uint16_t v; bytes(&v, 2); return v; }
	uint32_t u32() { uint32_t v; bytes(&v, 4); return v; }
	uint64_t u64() { uint64_t v; bytes(&v, 8); return v; }
	std::string str() {
		char buffer[256];
		size_t n = u8();
		bytes(buffer, n);
		return ok ? std::string(buffer, n) : std::string();
	}
};

// CLOCK: a game sends its clock (milliseconds), and the server replies with that and its own (microseconds since it
// started). The reply with the shortest round trip gives the best estimate, halfway through it (ClockHeard in
// host/online.cpp).
//
// DID: what a player does that the others must know at once (Item, below). Sent immediately, numbered, and repeated
// every DID_AGAIN seconds until the server confirms it. The server passes it on right away (ITEMS), and again with
// its updates in case it was lost.
const double DID_AGAIN = 0.05;
const int ITEMS_AT_ONCE = 0x80;   // in ITEMS' count: sent immediately, not with the updates

// Names and chat: printable ASCII, no space at either end. '$' starts a code in the game's text.
#undef NAME_MAX   // <limits.h> has one on POSIX
const size_t NAME_MAX = 16, CHAT_MAX = 160;
// dollars: allow '$', for the server's own lines. Whoever draws them converts it for the game's text.
inline bool PlainText(const std::string & text, size_t most, bool dollars = false) {
	if (text.empty() || text.size() > most || text.front() == ' ' || text.back() == ' ') return false;
	for (char c : text)
		if (c < 32 || c > 126 || (c == '$' && !dollars)) return false;
	return true;
}

// A race's laps (/race 5, /race chuo 5): LAPS_USUAL by default, LAPS_MOST at most, always 1 on a track that doesn't
// loop.
//
// GhostState, below, must match NetGhostState in src/JSRF/Player/NetGhost.cpp.
const int LAPS_USUAL = 2, LAPS_MOST = 5;
const int RACE_MOST = 16;   // players in an event, at most

// What a player did that the others in the place must know. Each game has its own pickups and bombs, so it reports
// what happened to them and the others do the same to theirs.
//     1: took a pickup (a: the mission's list, b: which)
//     2: a bomb or mine went off at a player (victim: their slot, 0 for nobody)
//     3: laid a mine
//     4: Tagger's Tag: sprayed victim's back with at[0] frames of paint, of the at[1] it takes in all
//     5: buys something (a: what kind of thing, b: which)
//     6: rammed victim with a boost dash, which knocks them down in their own game
//     7: an admin's command, from the server only (a: ADMIN_, victim: who it's for, 0 for everyone in the place)
enum { ITEM_TAKEN = 1, ITEM_BLAST, ITEM_MINE, ITEM_TAGGED, ITEM_BUY, ITEM_RAM, ITEM_ADMIN };
// What an admin can do to the players of a place.
//     DROP + kind (a can, five cans, health, a versus item box): throws b pickups from the place
//     DROP_ROUND in b: from each player instead
//     BOMB goes off at its target, MINE is laid at the place, SLAP knocks down like a boost dash
//     POWER: ten seconds of b (invincible or invisible). FILL: all the cans and health they can have.
//     MOVE: to the place, in their stage (b 0) or another (b: 1 + its mission)
enum { ADMIN_DROP = 0, ADMIN_BOMB = 8, ADMIN_MINE, ADMIN_SLAP, ADMIN_POWER, ADMIN_FILL, ADMIN_MOVE };
enum { DROP_CAN = 0, DROP_CANS = 1, DROP_HEALTH = 2, DROP_BOX = 5, DROP_MOST = 20, DROP_ROUND = 0x80 };
enum { POWER_INVINCIBLE, POWER_INVISIBLE };
struct Item { uint8_t kind, a, b, victim; float at[3]; };
inline void PutItem(Writer & w, const Item & e) { w.u8(e.kind); w.u8(e.a); w.u8(e.b); w.u8(e.victim); w.bytes(e.at, sizeof e.at); }
inline bool GetItem(Reader & r, Item & e) {
	e.kind = r.u8(); e.a = r.u8(); e.b = r.u8(); e.victim = r.u8();
	r.bytes(e.at, sizeof e.at);
	for (float v : e.at)
		if (!(v > -1e6f && v < 1e6f)) return false;
	return r.ok && e.kind >= ITEM_TAKEN && e.kind <= ITEM_ADMIN && e.victim <= MOST_PLAYERS;
}

struct GhostState {
	int   place;       // chapter * 1000 + mission; -1: not in play
	int   character;
	float position[3];
	int   angles[3];
	float root[3];              // the pose: the first bone's position and each bone's rotation (0x10000 a turn)
	int   bones;
	short rotation[48][3];
	float move[3];              // the body's movement per 60 Hz frame
	int   contact;              // 0: no body; else 1 + its kind (1 down, 2 invincible, 3 boosting)
	float velocity[3];          // units a second
	int   leap;                 // times the player was placed (door, fall, start), not skated
	int   lap, section;         // in a race: laps done, and the next gate on the track's path
	float gate;                 // distance to that gate
	// Milliseconds of the server's clock (CLOCK). States arrive late or twice, so a game places each by its stamp and
	// moves the player on from there. Files have none (stamped false).
	uint32_t stamp;
	uint8_t loops, sounds, sound[4];   // what the player sounds like (PutSounds)
};
const size_t STATE_MOST = 4 + 4 + 1 + 12 + 6 + 12 + 1 + 48 * 6 + 12 + 1 + 12 + 1 + 1 + 2 + 4;

inline void PutState(Writer & w, const GhostState & s, bool stamped = true) {
	if (stamped) w.u32(s.stamp);
	w.u32((uint32_t)s.place);
	w.u8((uint8_t)s.character);
	w.bytes(s.position, sizeof s.position);
	for (int a : s.angles) w.u16((uint16_t)a);
	w.bytes(s.root, sizeof s.root);
	w.u8((uint8_t)s.bones);
	w.bytes(s.rotation, (size_t)s.bones * 6);
	w.bytes(s.move, sizeof s.move);
	w.u8((uint8_t)s.contact);
	w.bytes(s.velocity, sizeof s.velocity);
	w.u8((uint8_t)s.leap);
	w.u8((uint8_t)s.lap);
	w.u16((uint16_t)s.section);
	w.bytes(&s.gate, sizeof s.gate);
}

// Rejects values the game can't take
inline bool GetState(Reader & r, GhostState & s, bool stamped = true) {
	memset(&s, 0, sizeof s);
	if (stamped) s.stamp = r.u32();
	s.place = (int)r.u32();
	s.character = r.u8();
	r.bytes(s.position, sizeof s.position);
	for (int & a : s.angles) a = (int16_t)r.u16();
	r.bytes(s.root, sizeof s.root);
	s.bones = r.u8();
	if (s.bones > 48) return false;
	r.bytes(s.rotation, (size_t)s.bones * 6);
	r.bytes(s.move, sizeof s.move);
	s.contact = r.u8();
	r.bytes(s.velocity, sizeof s.velocity);
	s.leap = r.u8();
	s.lap = r.u8();
	s.section = r.u16();
	r.bytes(&s.gate, sizeof s.gate);
	if (!r.ok || s.contact > 4) return false;
	for (float v : s.position)
		if (!(v > -1e6f && v < 1e6f)) return false;
	for (float v : s.root)
		if (!(v > -1e3f && v < 1e3f)) return false;
	for (float v : s.move)
		if (!(v > -100.0f && v < 100.0f)) return false;
	for (float & v : s.velocity)
		if (!(v > -5000.0f && v < 5000.0f)) v = 0;
	if (!(s.gate >= 0 && s.gate < 1e6f)) s.gate = 0;
	if (s.character > 23 || s.place < -1 || s.place > 99999) s.place = -1;
	return true;
}

// A player's sounds: their loops (two bits for the movement's, one for each other), a count of other sounds, and the
// last four cues (top bit: the voice's bank, else the skates'). Sent after a packet's states, in the same order.
// Missing before 0.9.27.
const size_t SOUNDS_SIZE = 6;
inline void PutSounds(Writer & w, const GhostState & s) {
	w.u8(s.loops);
	w.u8(s.sounds);
	w.bytes(s.sound, sizeof s.sound);
}
inline void GetSounds(Reader & r, GhostState & s) {
	if (r.left < SOUNDS_SIZE) return;
	s.loops = r.u8();
	s.sounds = r.u8();
	r.bytes(s.sound, sizeof s.sound);
}

// A tag is a stage (16) and a number in it (80), as in the save, with up to ten marks. Each mark belongs to a
// painter, a player's permanent number (0: nobody). A painter has one graffiti per size: one of the disc's 150 by
// number, or their own picture (a compressed texture) by hash.
const int PAINT_TAGS = 16 * 80, PAINT_MARKS = 10, SIZES = 5, DISC_TAGS = 150;
// Picture kinds for PIECEASK/PIECES: the five graffiti sizes, skin textures (512x512 DXT1 or DXT3), then a custom
// model's .dat and .bin, whose sizes the skin gives
const int SKIN_PLAIN = SIZES, SKIN_ALPHA = SIZES + 1, MODEL_DAT = SIZES + 2, MODEL_BIN = SIZES + 3, KINDS = SIZES + 4;
const unsigned SKIN_SIDE = 512;
const size_t PICTURE[KINDS] = { 0x4000, 0x4000, 0x18000, 0x20000, 0x40000, 0x20000, 0x40000, 4u << 20, 2u << 20 };   // models: maximum
const size_t PIECE = 1024;
inline bool ModelKind(int kind) { return kind == MODEL_DAT || kind == MODEL_BIN; }
inline bool PictureBytesOk(int kind, size_t bytes) {
	return kind >= 0 && kind < KINDS && (ModelKind(kind) ? bytes >= 0x20 && bytes <= PICTURE[kind] : bytes == PICTURE[kind]);
}

// A painter's graffiti (src/JSRF/Graffiti/NetGraffiti.cpp has the same struct)
struct Choice {
	uint8_t  tag[SIZES];     // the disc's number for each size
	uint8_t  custom;         // a bit per size that uses the player's own picture, and CHOSEN
	uint8_t  unused[2];
	uint64_t hash[SIZES];    // that picture
};

// In custom: the player has graffiti for this gang, picked or drawn at random the first time
// (Graffiti/NetGraffiti.cpp). Without it the choice is an old one and is drawn again.
const uint8_t CHOSEN = 0x80;

inline void PutChoice(Writer & w, const Choice & c) {
	w.u8(c.custom);
	w.bytes(c.tag, SIZES);
	for (uint64_t hash : c.hash) w.u64(hash);
}

// Numbers the disc doesn't have become the first of their size
inline void GetChoice(Reader & r, Choice & c) {
	static const uint8_t first[SIZES] = { 0, 0x1C, 0x38, 0x54, 0x70 };
	memset(&c, 0, sizeof c);
	c.custom = r.u8() & (CHOSEN | ((1 << SIZES) - 1));
	r.bytes(c.tag, SIZES);
	for (uint64_t & hash : c.hash) hash = r.u64();
	for (int s = 0; s < SIZES; s++)
		if (c.tag[s] >= DISC_TAGS) c.tag[s] = first[s];
}

inline uint64_t PictureHash(const uint8_t * bytes, size_t size) {
	uint8_t full[8];
	crypto_blake2b(full, sizeof full, bytes, size);
	uint64_t hash;
	memcpy(&hash, full, 8);
	return hash ? hash : 1;
}

// A player picks one of three gangs the first time they come online, for good. A mark stays the gang's it was sprayed
// for until it's sprayed over. Players can spray any graffiti they own, and start with their gang's own of each size
// (SignatureTag).
const int GANGS = 3;   // 1 to 3; 0: none
// A secret has PERSONAS players in the world, each with its own gang, cash, reputation and graffiti. JOIN says which
// one is playing, ACCEPT lists them all.
const int PERSONAS = 3;
struct Gang { const char * name, * the; uint32_t colour; };   // the: in a sentence
const Gang GANG[GANGS + 1] = {
	{ "No gang", "no gang", 0xFFFFFF }, { "Poison Jam", "Poison Jam", 0xE868FF },
	{ "Immortals", "the Immortals", 0xFFB020 }, { "Noise Tanks", "the Noise Tanks", 0x50F070 },
};

// The gang of one of the disc's graffiti. The story's own, from 140 on, are nobody's.
inline int GangOfTag(int tag) {
	static const char * const gangs[SIZES] = {
		"0133231323311221212323321112",
		"0232223231232311121313331211",
		"0222312232211333213231311113",
		"0222231132131332312122133311",
		"0131222332121132231112123333",
	};
	return tag >= 0 && tag < SIZES * 28 ? gangs[tag / 28][tag % 28] - '0' : 0;
}

// Each gang's own graffiti by size, as in the story (Media/Mark/PRESS, chapters 1, 4 and 8), by number on the board
// (Media/Mark/TEX). For the Immortals' second size the disc has an unrelated face, so this uses the gold horn before
// it.
inline int SignatureTag(int gang, int size) {
	static const uint8_t signature[GANGS + 1][SIZES] = {
		{ 0x00, 0x1C, 0x38, 0x54, 0x70 }, { 0x18, 0x34, 0x4D, 0x5A, 0x7C }, { 0x0D, 0x20, 0x41, 0x58, 0x75 }, { 0x13, 0x2F, 0x4A, 0x59, 0x77 },
	};
	return signature[gang][size];
}

// How many marks each tag has, by stage, as characters from '0'. Taken from the missions of chapter 9. A stage's
// first three tags aren't graffiti to cover (getTotalTagCount in Stage/CSysTagManager.cpp) and don't count.
const int STAGES = 16, STAGE_TAGS = PAINT_TAGS / STAGES;
inline int MarksOf(int tag) {
	static const char * const marks[STAGES] = {
		"",
		"",
		"000111111111313330000111111111111111336336:001110001110000:0000600030:063",
		"0001111166311:6:36311336:36630111000:00100111101311111100101111060000006",
		"0000600306366000000031113:1111003130060000006303000331111113606011111366",
		"00001013000131111613131111133033666:136136310611:113:::6033:3",
		"00011111111:6:311111311611311666:61000000000060111111311116060006000000101106:1",
		"000111111110010061101033363111131",
		"00011:11111:1:1316060160:36303311:31113011013013000:130600006300010030031166006",
		"0001111116333311113661111100::611",
		"00036003011133303100000000000603:361:311331:3111661636000613111113111",
		"000311111300111011111113111133636:63111663611006:113:16:33103611113361311",
		"00013::1311131161::1611:130131136",
		"",
		"00013:0301101111311116:111011106",   // tag 26 is under water (Stage/Flood.cpp)
		"0000061111:333:36666601306666611036666636660:336:",
	};
	const char * stage = marks[tag / STAGE_TAGS];
	size_t n = (size_t)(tag % STAGE_TAGS);
	return n < strlen(stage) ? stage[n] - '0' : 0;
}

// A mark's painter and gang as one number
const uint32_t OWNER_GANGS = GANGS + 1;
inline uint32_t OwnerOf(int painter, int gang) { return painter ? (uint32_t)painter * OWNER_GANGS + (uint32_t)gang : 0; }

// The marks each gang has in a stage, or in the world (-1). marks[0] are painted, but no gang's.
struct Territory { int marks[GANGS + 1], total; };
template <class Paint> inline Territory TerritoryOf(const Paint * paint, int stage) {
	Territory t = {};
	for (int tag = stage < 0 ? 0 : stage * STAGE_TAGS; tag < (stage < 0 ? PAINT_TAGS : (stage + 1) * STAGE_TAGS); tag++) {
		int marks = MarksOf(tag);
		t.total += marks;
		for (int m = 0; m < marks; m++)
			if (paint[tag].owner[m]) t.marks[paint[tag].gang[m]]++;
	}
	return t;
}

// The number over a player's name: 10 for each event won against another player (ROSTER has the wins), 1 for each
// hundredth of the world's marks their gang has, and 10 for each stage it has completely
template <class Paint> inline int Reputation(const Paint * paint, int gang, int wins) {
	int reputation = wins * 10;
	if (gang < 1 || gang > GANGS) return reputation;
	Territory world = TerritoryOf(paint, -1);
	if (world.total) reputation += (int)(100.0 * world.marks[gang] / world.total + 0.5);
	for (int stage = 0; stage < STAGES; stage++) {
		Territory t = TerritoryOf(paint, stage);
		if (t.total && t.marks[gang] == t.total) reputation += 10;
	}
	return reputation;
}

// Cash and what it bought, kept by the server for each painter. Players start with CASH_START, their gang's character
// and its graffiti, and buy the rest (ITEM_BUY). Completing a tag for the gang pays CASH_MARK for each of its marks.
// Events pay by lap and place (RacePrize).
//
// Bets (/bet 200, while an event gathers): the first player sets the stake and others in the event can match it. The
// best placed of them takes it all, whoever won the event.
const int YOYO = 6, CHARACTERS = 24, BOARD_TAGS = SIZES * 28;
const uint32_t CASH_START = 0, CASH_MARK = 1, CASH_MOST = 100000000;
enum { BUY_CHARACTER, BUY_TAG, BUY_STAT_CLASS, EQUIP_STAT_CLASS };
// Class indices are saved as unlock bits and sent over the wire. Append new classes in order.
constexpr uint8_t STAT_SOURCE[] = { 0, 2, 14, 3, 18, 22, 8, 13, 5, 20, 4, 17 };
constexpr int STAT_CLASS_COUNT = sizeof STAT_SOURCE / sizeof *STAT_SOURCE;
constexpr uint16_t STAT_PRICE[STAT_CLASS_COUNT] = { 750, 1000, 1250, 250, 1500, 2000, 500, 250, 250, 500, 500, 1000 };
constexpr uint8_t NATIVE_STAT_CLASS[CHARACTERS] = { 0, 0, 1, 3, 10, 8, 10, 10, 6, 6, 8, 2, 3, 7, 2, 6, 1, 11, 4, 7, 9, 9, 5, 0 };
constexpr int STAT_SHOP_EXTENSION = 1;   // JOIN capability and UPDATE identifier
struct Account { uint32_t cash, characters; uint8_t tags[(BOARD_TAGS + 7) / 8]; };

// Beat, Corn, Gum, Combo, Rhyth, Soda, Yoyo, NT-3000, Garam, Boogie, Cube, Love Shockers, Poison Jam, Noise Tank,
// Immortals, Doom Riders, Rapid 99, Pots, Gouji, Roboy, Clutch, Jazz, A.KU.MU, Zero Beat.
//
// Prices go by looks and rarity, since the stats barely differ. Love Shockers and Combo are cheap because they match
// the Immortals and Poison Jam. A gang's own character is only for its players and can't be bought. Returns that
// gang, or 0.
inline int GangOfCharacter(int character) { return character == 12 ? 1 : character == 14 ? 2 : character == 13 ? 3 : 0; }
const uint32_t GANG_PAID[4] = { 0, 500, 150, 500 };   // by gang: the refund for its character, which was once sold
inline int CharacterPrice(int character) {
	if (GangOfCharacter(character)) return 0;
	static const uint16_t price[CHARACTERS] = { 100, 100, 2000, 50, 200, 200, 100, 1000, 200, 1000, 500, 50, 500, 500,
	                                            150, 500, 500, 2000, 1000, 500, 200, 200, 1500, 1500 };
	return character >= 0 && character < CHARACTERS ? price[character] : 0;
}
// The character a gang's players start with (Yoyo without a gang)
inline int GangCharacter(int gang) {
	static const int own[GANGS + 1] = { YOYO, 12, 14, 13 };
	return gang >= 1 && gang <= GANGS ? own[gang] : YOYO;
}
inline bool OwnsCharacter(const Account & a, int character, int gang) {
	return character == GangCharacter(gang) || (character >= 0 && character < CHARACTERS && !GangOfCharacter(character) && (a.characters >> character & 1));
}

// Only the gang's own are free. Others are priced by size and place on the board (TagPrice).
inline bool FreeTag(int tag, int gang) {
	return tag < 0 || tag >= BOARD_TAGS || (gang >= 1 && gang <= GANGS && SignatureTag(gang, tag / 28) == tag);
}
inline int TagPrice(int tag) { return tag < 0 || tag >= BOARD_TAGS ? 0 : (25 * (1 + tag / 28) + 5 * (tag % 28)) / 2; }
inline bool OwnsTag(const Account & a, int tag, int gang) { return FreeTag(tag, gang) || (a.tags[tag >> 3] >> (tag & 7) & 1); }

// SKIN: a game's current skin (character, then kind + hash per texture, hash 0 = none), sent every few seconds.
// SKINASK: a list of slots. SKINS: slot + skin for each. Textures are fetched like graffiti pictures. A custom model
// replaces them: model[0] is its .dat, model[1] is always 0 because the disc's .bin animates it.
const int SKIN_MOST = 4, SKIN_NONE = 255;
struct Skin {
	uint8_t character = SKIN_NONE;
	uint8_t kind[SKIN_MOST] = {};
	uint64_t hash[SKIN_MOST] = {};
	uint64_t model[2] = {};
	uint32_t modelBytes[2] = {};
};
inline bool operator==(const Skin & a, const Skin & b) {
	return a.character == b.character && !memcmp(a.kind, b.kind, sizeof a.kind) && !memcmp(a.hash, b.hash, sizeof a.hash) &&
	       !memcmp(a.model, b.model, sizeof a.model) && !memcmp(a.modelBytes, b.modelBytes, sizeof a.modelBytes);
}
inline void PutSkin(Writer & w, const Skin & s) {
	w.u8(s.character);
	for (int i = 0; i < SKIN_MOST; i++) w.u8(s.kind[i]), w.u64(s.hash[i]);
	for (int i = 0; i < 2; i++) w.u64(s.model[i]), w.u32(s.modelBytes[i]);
}
// Whether players' own models are sent
const bool MODELS_ONLINE = true;

inline void GetSkin(Reader & r, Skin & s) {
	s = Skin();
	s.character = r.u8();
	if (s.character >= CHARACTERS) s.character = SKIN_NONE;
	for (int i = 0; i < SKIN_MOST; i++) {
		s.kind[i] = r.u8(), s.hash[i] = r.u64();
		if ((s.kind[i] != SKIN_PLAIN && s.kind[i] != SKIN_ALPHA) || !s.hash[i] || s.character == SKIN_NONE) s.kind[i] = 0, s.hash[i] = 0;
	}
	for (int i = 0; i < 2; i++) s.model[i] = r.u64(), s.modelBytes[i] = r.u32();
	for (int i = 0; i < 2; i++)
		if (!MODELS_ONLINE || !s.model[i] || !PictureBytesOk(MODEL_DAT + i, s.modelBytes[i]) || s.character == SKIN_NONE) s.model[i] = 0, s.modelBytes[i] = 0;
	s.model[1] = 0, s.modelBytes[1] = 0;   // no .bin is sent
	if (s.model[0])
		for (int i = 0; i < SKIN_MOST; i++) s.kind[i] = 0, s.hash[i] = 0;
}

// Versus games in the world, several at once. Someone starts one (/race), players have thirty seconds to join, go to
// its arena together, and return to where they were afterwards. The server sends its state ten times a second
// (EVENT), and each game its player's progress (STATUS).
enum EventPhase : uint8_t {
	EVENT_NONE, EVENT_GATHER,   // thirty seconds to join
	EVENT_TRAVEL,               // the racers load the arena
	EVENT_COUNT,                // everyone's there, held at the start
	EVENT_PLAY, EVENT_RESULTS
};
// A race: its mission in chapter 9 (src/JSRF/Mission/NetDoors.cpp), its word for /race, its name, laps and starting
// places. These are all the tracks the disc has a path for: City Rush's six, the story's race down Dogenzaka Hill,
// and two of the Jet Dashes.
struct Arena { int mission; const char * key, * name; int laps, grid; };   // laps: the disc's own, 1 if it doesn't loop
const Arena RACES[] = {
	{ 82, "expo", "the Rokkaku Expo track", 3, 4 },
	{ 83, "sewage", "the Sewage Facility track", 3, 4 },
	{ 87, "stadium", "Rokkaku Expo Stadium", 3, 4 },
	{ 88, "chuo", "Chuo Street", 3, 4 },
	{ 89, "bottom", "the Bottom point of Sewage Facility", 3, 4 },
	{ 91, "highway", "Highway Zero", 3, 4 },
	{ 92, "dogenzaka", "Dogenzaka Hill", 3, 4 },
	{ 98, "kibogaoka", "Kibogaoka Hill (Jet Dash)", 3, 1 },
	{ 99, "dino", "Sky Dinosaurian Square (Jet Dash)", 1, 1 },
	{ 65, "tower", "Akumu's tower", 1, 4 },   // a tournament's final: up the tower in the stage itself, no track
};
const int RACE_COUNT = sizeof RACES / sizeof *RACES - 1, RACE_TOWER = RACE_COUNT;
const float TOWER_FOOT = -42, TOWER_TOP = 470;   // a racer's section there is how far up they are
// place: 0 if they didn't finish. alone: only bots raced them.
const float RACE_IDLE = 1000;
inline uint32_t RacePrize(int place, bool alone, int laps) {
	uint32_t lap = place == 0 ? 5 : place == 1 ? 25 : place == 2 ? 20 : place == 3 ? 15 : 10;
	if (alone && lap > 15) lap = 15;   // or second place would pay more than first
	return lap * (uint32_t)laps;
}
// A race's handicaps: seconds a lap held on the line after the others go, and what a top three prize is times then, in
// quarters. From the finish times of 230 races: the fastest three gain by it, most others don't.
struct Handicap { int seconds, quarters; };
const Handicap HANDICAPS[] = { { 0, 4 }, { 5, 5 }, { 10, 7 }, { 15, 9 } };
const int HANDICAP_COUNT = sizeof HANDICAPS / sizeof *HANDICAPS;
enum { WISH_IN = 1, WISH_OUT, WISH_HANDICAP, WISH_WATCH = 64 };   // STATUS, from WISH_HANDICAP on: in, with HANDICAPS[wish - WISH_HANDICAP]. WATCH: shows them that event
const int TAG_LAPS = 2;   // Tagger's Tag pays like a race of this many laps
inline int RaceOfMission(int mission) {   // from a mission in chapter 9, or -1
	for (int i = 0; i < RACE_COUNT; i++)
		if (RACES[i].mission == mission) return i;
	return -1;
}
// The world's stages: the mission players arrive in, the chat's word for it (/go), and its name: the Garage, the
// story's, then the three versus parks. tag is the chapter 9 mission for Tagger's Tag there (made by
// Mission/NetDoors.cpp). The Garage has none (WORLD_STAGE_FIRST).
struct WorldStage { int mission; const char * word, * name; int tag; };
const WorldStage WORLD_STAGE[] = {
	{ 0, "garage", "the Garage", 0 },
	{ 10, "shibuya", "Shibuya Terminal", 17 }, { 15, "chuo", "Chuo Street", 18 }, { 20, "dogenzaka", "Dogenzaka Hill", 23 },
	{ 25, "hikage", "Hikage Street", 28 }, { 30, "rokkaku", "Rokkaku-dai Heights", 33 }, { 35, "sewage", "the Sewage Facility", 38 },
	{ 40, "kibogaoka", "Kibogaoka Hill", 43 }, { 45, "bottom", "the bottom point of the Sewage Facility", 48 },
	{ 50, "fortified", "the fortified residential zone", 53 }, { 55, "99th", "99th Street", 58 },
	{ 60, "dino", "Sky Dinosaurian Square", 63 }, { 65, "expo", "the Rokkaku Expo Stadium site", 68 }, { 70, "highway", "Highway Zero", 73 },
	{ 75, "skyscraper", "the skyscraper district", 78 },
	{ 81, "showa", "Showa Park", 79 }, { 84, "raden", "Raden Park", 93 }, { 86, "tsuzura", "Tsuzura Park", 96 },   // versus parks
};
const int WORLD_STAGES = sizeof WORLD_STAGE / sizeof *WORLD_STAGE, WORLD_STAGE_FIRST = 1;
// The stage this mission is the Tagger's Tag of, or -1
inline int TagStageOf(int mission) {
	for (int i = WORLD_STAGE_FIRST; i < WORLD_STAGES; i++)
		if (WORLD_STAGE[i].tag == mission) return WORLD_STAGE[i].mission;
	return -1;
}
// In UPDATE, for a player who isn't in one of the world's missions (chapter 9's)
const int NOWHERE = 255;
// A mission's piece of the pause screen's city map, or -1. The story's stages are 0 to 13, the Garage 22. An arena
// uses its stage's piece, and the parks the Garage's, where their doors are.
inline int CityPiece(int mission) {
	if (TagStageOf(mission) >= 0) mission = TagStageOf(mission);
	if (mission == 0 || mission == 81 || mission == 84 || mission == 86) return 22;
	if (mission >= 10 && mission < 80) return (mission - 10) / 5;
	switch (mission) {
	case 4: return 13;             // the Site of Tokyo Line, off the skyscraper district
	case 82: case 87: return 11;   // the Rokkaku Expo Stadium site
	case 83: case 89: return 7;    // the bottom point of the Sewage Facility
	case 88: return 1;             // Chuo Street
	case 91: return 12;            // Highway Zero
	case 92: return 2;             // Dogenzaka Hill
	case 98: return 6;             // Kibogaoka Hill
	case 99: return 10;            // Sky Dinosaurian Square
	}
	return -1;
}
// Tagger's Tag (/tag) is played in the stage its starter is in. Everyone has a tag on their back for the others to
// spray, and is out when it's full. The last one in wins, or when time is up, the one with the most left. For a
// Racer, lap is then how many they put out, section what their back has left in thousandths, and RACER_OUT that
// they're out.
enum { EVENT_RACE, EVENT_TAG, EVENT_CUP };
// A tournament (/tournament). Players sign up as for a race (EVENT_CUP, which only gathers), then race in heats of up to
// CUP_HEAT at the same time. The best of each heat go on, and the last heat is the final. The server sends all of it to
// everyone (CUP): the state, its seconds left in ms, the players' names and slots (0: not here), then every heat so far:
// round, race, event (0: not begun), whether it is over, and its players with their places (0: none).
enum CupState : uint8_t { CUP_NONE, CUP_WAIT, CUP_RACING, CUP_OVER };
const int CUP_MOST = 32, CUP_HEAT = 4;
const uint32_t CUP_PRIZE[] = { 10000, 5000, 2500 }, CUP_RACED = 250;   // the final's first three; everyone else who raced
inline int CupThrough(int racers) { return racers > 2 ? 2 : 1; }   // how many of a heat go on
const int TAG_MINUTES = 10;
enum { RACER_THERE = 1, RACER_DONE = 2, RACER_OUT = 4, RACER_BET = 8 };   // BET: in the event's bet
struct Racer { uint8_t slot, flags, lap; uint16_t section; uint32_t time; uint16_t backFrames; };   // in order of standing, time in ms

// One end of a session. Each direction numbers its own packets, and the nonce's first byte is the direction, so no
// nonce is used twice with the key. Repeated and very late packets are dropped.
struct Link {
	uint8_t key[32] = {};
	uint32_t session = 0;
	bool server = false;                        // this end is the server
	uint64_t sent = 0, highest = 0, seen = 0;   // last sent, highest received, and which of the 64 up to it were
};

inline void Header(uint8_t * packet, Type type, uint32_t session) {
	memcpy(packet, &MAGIC, 4);
	packet[4] = (uint8_t)type;
	packet[5] = (uint8_t)PROTOCOL;
	packet[6] = packet[7] = 0;
	memcpy(packet + 8, &session, 4);
}

// A packet's kind, or 0 if it's not this protocol's
inline int Kind(const uint8_t * packet, size_t size) {
	if (size < HEADER || size > MAX_PACKET || memcmp(packet, &MAGIC, 4) || packet[5] != PROTOCOL) return 0;
	return packet[4] > 0 && packet[4] < TYPES ? packet[4] : 0;
}

inline uint32_t SessionOf(const uint8_t * packet) {
	uint32_t session;
	memcpy(&session, packet + 8, 4);
	return session;
}

// Writes the whole sealed packet and returns its size
inline size_t Seal(Link & l, uint8_t * packet, Type type, const uint8_t * body, size_t size) {
	Header(packet, type, l.session);
	uint64_t counter = ++l.sent;
	memcpy(packet + HEADER, &counter, 8);
	uint8_t nonce[24] = { (uint8_t)(l.server ? 1 : 2) };
	memcpy(nonce + 8, &counter, 8);
	crypto_aead_lock(packet + HEADER + 8, packet + HEADER + 8 + size, l.key, nonce, packet, HEADER + 8, body, size);
	return HEADER + SEALED + size;
}

// Opens a packet in place: the body is then at packet + HEADER, bodySize bytes long
inline bool Open(Link & l, uint8_t * packet, size_t size, size_t & bodySize) {
	if (size < HEADER + SEALED) return false;
	uint64_t counter;
	memcpy(&counter, packet + HEADER, 8);
	if (counter == 0) return false;
	if (counter <= l.highest) {
		uint64_t back = l.highest - counter;
		if (back >= 64 || (l.seen >> back & 1)) return false;
	}
	uint8_t nonce[24] = { (uint8_t)(l.server ? 2 : 1) };   // the other end's direction
	memcpy(nonce + 8, &counter, 8);
	bodySize = size - HEADER - SEALED;
	uint8_t plain[MAX_PACKET];
	if (crypto_aead_unlock(plain, packet + size - 16, l.key, nonce, packet, HEADER + 8, packet + HEADER + 8, bodySize)) return false;
	memcpy(packet + HEADER, plain, bodySize);
	if (counter > l.highest) {
		uint64_t forward = counter - l.highest;
		l.seen = forward >= 64 ? 1 : (l.seen << forward) | 1;
		l.highest = counter;
	} else {
		l.seen |= 1ull << (l.highest - counter);
	}
	return true;
}

// The same at both ends: from the game's key and both of the server's
inline void SessionKey(const uint8_t lasting[32], const uint8_t fresh[32], const uint8_t game[32],
                       const uint8_t secretA[32], const uint8_t secretB[32], uint8_t key[32]) {
	uint8_t mix[32 * 5] = {};
	memcpy(mix, secretA, 32);
	memcpy(mix + 32, secretB, 32);
	memcpy(mix + 64, game, 32);
	memcpy(mix + 96, lasting, 32);
	memcpy(mix + 128, fresh, 32);
	crypto_blake2b(key, 32, mix, sizeof mix);
	crypto_wipe(mix, sizeof mix);
}

// Proves in WELCOME that the server has the session's key
inline void WelcomeProof(const uint8_t key[32], uint32_t session, uint8_t out[16]) {
	uint8_t text[12] = { 'w', 'e', 'l', 'c', 'o', 'm', 'e', 0 };
	memcpy(text + 8, &session, 4);
	crypto_blake2b_keyed(out, 16, key, 32, text, sizeof text);
}

// The secret sent to a server other than the official one, useless anywhere else
inline void SecretFor(const uint8_t secret[32], const uint8_t server[32], uint8_t out[32]) {
	uint8_t mix[11 + 32];
	memcpy(mix, "jet2 server", 11);
	memcpy(mix + 11, server, 32);
	crypto_blake2b_keyed(out, 32, secret, 32, mix, sizeof mix);
}

// A player's permanent ID: a hash of their secret
inline void PainterKey(const uint8_t secret[32], uint8_t out[16]) {
	crypto_blake2b_keyed(out, 16, (const uint8_t *)"jet2 painter", 12, secret, 32);
}

inline std::string Hex(const uint8_t * bytes, size_t n) {
	static const char digits[] = "0123456789abcdef";
	std::string s;
	for (size_t i = 0; i < n; i++) s += digits[bytes[i] >> 4], s += digits[bytes[i] & 15];
	return s;
}

inline bool FromHex(const std::string & text, uint8_t * bytes, size_t n) {
	if (text.size() != n * 2) return false;
	for (size_t i = 0; i < n; i++) {
		int v = 0;
		for (int k = 0; k < 2; k++) {
			char c = text[i * 2 + k];
			int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
			if (d < 0) return false;
			v = v * 16 + d;
		}
		bytes[i] = (uint8_t)v;
	}
	return true;
}

}  // namespace wire
