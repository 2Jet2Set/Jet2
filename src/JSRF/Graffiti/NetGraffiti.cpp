/* The shared graffiti of the online world (host/online.cpp).

The game keeps three bits per mark for who sprayed it: 7 is nobody, else a local player's number. Online the local
player and their gang are MINE and everyone else is OTHER, which can be sprayed over. s_applied keeps the real
owner: a painter (the server's permanent number for a player) and a gang in one number (host/netwire.h). Other
players' paint is drawn from textures made here, four painters to a texture like the game's own.

NetGraffitiTick compares each tag's marks with the world's once per 60 Hz frame, before the actions. Marks the
player sprayed are reported, marks the world gives to someone else are applied to the tag and the save data.

A graffiti is a disc one, read from the local disc by number, or a drawing, which host/online.cpp downloads. The
local player's drawings are read from the textures the game wrote to Z: (JSRF_TEXS0 and JSRF_TEXS1). */
#include <string.h>
#include <math.h>
#include "../Stage/CSysTagManager.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/WideFiles.hpp"   // TextureRecordDisc
#include "../Core/TickRate.hpp"
#include "../Files/SaveData.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
#include "../../MUSASHI/MGameGL.hpp"

enum { SIZES = 5, MARKS = 10, TAGS = 16 * 80, PAINTERS = 16, SETS = PAINTERS / 4, MINE = 0, OTHER = 1, NOBODY = 7, GANG_BITS = 3 };

// A painter's graffiti choice, laid out like host/netwire.h's Choice
struct NetGraffitiChoice {
	unsigned char      tag[SIZES];
	unsigned char      custom;
	unsigned char      unused[2];
	unsigned __int64 hash[SIZES];
};
extern "C" int  HostInStory(void);                                              // host/start.cpp
extern "C" int  HostNetGraffitiId(void);                                        // host/online.cpp, like the rest below
extern "C" void HostNetGraffitiOwners(int tag, int owner[10]);
extern "C" void HostNetGraffitiSpray(int tag, int mark);
extern "C" int  HostNetGraffitiKept(NetGraffitiChoice * choice);
extern "C" int  HostNetGang(void);
extern "C" int  HostGangOfTag(int tag);
extern "C" int  HostGangSignature(int gang, int size);
extern "C" int  HostGangPick(int gang, int size);
extern "C" void HostNetGraffitiMine(int gang, const NetGraffitiChoice * choice, const void * const * pictures);
extern "C" int  HostNetGraffitiOf(int owner, NetGraffitiChoice * choice);
extern "C" int  HostNetGraffitiPicture(int size, unsigned __int64 hash, void * out);
extern "C" double HostNetTestSpray(void);                                       // tests
extern "C" int  HostNetTestTag(int size);
extern "C" int  HostNetTestCustom(void);
extern "C" int  HostModGraffiti(int size, void * out);                          // host/textures.cpp, from mods/graffiti
extern void HostLog(const char * format, ...);
extern "C" void HostScreen(const char * format, ...);                             // host/script.cpp: test flows wait on it

extern unsigned g_stageIdToStageIndex[60];      // Files/SaveData.cpp
extern UINT     g_tagRects[5][4];               // Files/FileManager.cpp: each size's place in a player's part
extern char *   g_MarkPressTextFilenames[150];  // the disc's graffiti files

// Per size: bytes in a picture, and the first disc graffiti
static const UINT g_pictureBytes[SIZES] = { 0x4000, 0x4000, 0x18000, 0x20000, 0x40000 };
static const unsigned char g_firstTag[SIZES] = { 0, 0x1C, 0x38, 0x54, 0x70 };

// Four players' graffiti in one 1024 x 1024 texture, as CTextureSlots::ParseTexture reads it. The record must be the
// 32-byte TextureRecordDisc, not TextureDesc, whose pointer is 8 bytes.
struct PaintTexture {
	TextureRecordDisc record;
	DWORD             blocks[0x40000];
};
enum { SMALL, LARGE };
static PaintTexture * s_textures[SETS][2];
static BOOL           s_parsed[SETS][2];

// Painter n uses part n % 4 of texture set n / 4
struct Painter {
	int               owner;      // 0 is free
	NetGraffitiChoice choice;     // what its textures were made from
	BOOL              whole;      // all of its own drawings had arrived when it was made
	UINT              used;       // frame one of its marks was last drawn, or it was made
	UINT              made;
};
static Painter s_painters[PAINTERS];
static int           s_applied[TAGS][MARKS];   // owner of each mark as applied to the tag, 0 when still as in the save data
static unsigned char s_shown[TAGS][MARKS];     // the number each mark's state was given: MINE, OTHER or NOBODY
static int           s_gang;                   // the local player's gang
static int           s_wanted[16];             // owners a draw found no texture for, 0 is empty
static UINT  s_frame, s_seenTag;
static BOOL  s_loaded;
static BYTE * s_scratch;

static BOOL Online() { return HostNetGraffitiId() != 0 && HostInStory(); }

// The tag's index in the world's table, shared by all missions of a stage, or -1
int NetGraffitiKey(UINT stageID, UINT tagIndex) {
	if (stageID == (UINT)-1 || tagIndex >= 80) return -1;
	UINT stage = g_stageIdToStageIndex[(stageID & 0xFFFF) % 10 + ((stageID >> 16) % 10) * 10];
	return stage < 16 ? (int)(stage * 80 + tagIndex) : -1;
}

// Copies a picture into or out of a player's part of a texture. Same rectangle as FileManager::CopyTagToImage, in
// 4-byte blocks, 1024 per row.
static void CopyPicture(DWORD * blocks, UINT size, UINT part, DWORD * picture, BOOL out) {
	UINT x = g_tagRects[size][0] * 128, w = g_tagRects[size][2] * 128;
	UINT y = (g_tagRects[size][1] + part * 2) * 32, h = g_tagRects[size][3] * 32;
	for (UINT row = 0; row < h; row++) {
		if (out) memcpy(picture + row * w, blocks + (y + row) * 1024 + x, w * 4);
		else memcpy(blocks + (y + row) * 1024 + x, picture + row * w, w * 4);
	}
}

// Reads a file that must be exactly this long
static BOOL ReadWhole(const char * path, void * out, UINT bytes) {
	HANDLE file = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE) return FALSE;
	DWORD read = 0;
	BOOL ok = GetFileSize(file, NULL) == bytes && ReadFile(file, out, bytes, &read, NULL) && read == bytes;
	CloseHandle(file);
	return ok;
}

// Reads a disc graffiti, which must be of the given size
static BOOL ReadDiscTag(UINT tag, UINT size, void * out) {
	char path[256];
	if (tag >= 150) return FALSE;
	strcpy(path, g_MarkPressTextFilenames[tag]);
	path[0] = 'D';
	return ReadWhole(path, out, g_pictureBytes[size]);
}

// Uploads a texture to the graphics interface
static void Upload(UINT set, UINT which) {
	PaintTexture * texture = s_textures[set][which];
	if (texture == NULL) return;
	if (!s_parsed[set][which]) {
		g_textureSlots.ParseTexture(texture);
		s_parsed[set][which] = TRUE;
		return;
	}
	int slot = g_textureSlots.getTexIndex(texture->record.key);
	if (slot < 0) return;
	TextureDesc desc;
	desc.data = texture->blocks;
	desc.width = texture->record.width;
	desc.height = texture->record.height;
	desc.flags = texture->record.flags | 0x1000000;
	desc.levels = texture->record.levels;
	g_pMGameGLInterface->LoadTexture(slot, &desc);
}

// Fills a painter's part of its two textures. A picture that hasn't arrived, or isn't on this disc, is replaced by
// the disc's first of that size.
static void Paint(UINT n) {
	Painter & painter = s_painters[n];
	UINT set = n / 4, part = n % 4;
	if (s_scratch == NULL) s_scratch = (BYTE *)operator new(0x40000);
	for (UINT which = 0; which < 2; which++) {
		if (s_textures[set][which] != NULL) continue;
		PaintTexture * texture = (PaintTexture *)operator new(sizeof(PaintTexture));
		memset(texture, 0, sizeof(PaintTexture));
		texture->record.key = 0x7F5A0000 + set * 2 + which;
		texture->record.width = 0x400;   // the Xbox's record has 0x400 here: width 1024, height 0
		texture->record.flags = 0x206;
		s_textures[set][which] = texture;
	}
	painter.whole = TRUE;
	for (UINT size = 0; size < SIZES; size++) {
		BOOL have = FALSE;
		if (painter.choice.custom >> size & 1) {
			have = HostNetGraffitiPicture(size, painter.choice.hash[size], s_scratch);
			if (!have) painter.whole = FALSE;
		} else {
			have = ReadDiscTag(painter.choice.tag[size], size, s_scratch);
		}
		if (!have && !ReadDiscTag(g_firstTag[size], size, s_scratch)) memset(s_scratch, 0, g_pictureBytes[size]);
		CopyPicture(s_textures[set][size == 4 ? LARGE : SMALL]->blocks, size, part, (DWORD *)s_scratch, FALSE);
	}
	Upload(set, SMALL);
	Upload(set, LARGE);
	painter.made = s_frame;
}

// The painter's index, or -1
static int PainterOf(int owner) {
	for (int n = 0; n < PAINTERS; n++)
		if (s_painters[n].owner == owner) return n;
	return -1;
}

// Texture and part to draw a mark's paint from (Tag::DrawPaint). FALSE when the game's own texture is right. large:
// the tag is of the largest size.
BOOL NetGraffitiPaint(int key, UINT mark, BOOL large, UINT * textureKey, UINT * part) {
	if (key < 0 || mark >= MARKS || !Online()) return FALSE;
	int owner = s_applied[key][mark];
	if (owner == 0 || owner == HostNetGraffitiId()) return FALSE;
	int n = PainterOf(owner);
	if (n < 0 || !s_parsed[n / 4][large ? LARGE : SMALL]) {
		for (int w = 0; w < 16; w++)
			if (s_wanted[w] == owner || s_wanted[w] == 0) { s_wanted[w] = owner; break; }
		return FALSE;
	}
	s_painters[n].used = s_frame;
	*textureKey = s_textures[n / 4][large ? LARGE : SMALL]->record.key;
	*part = n % 4;
	return TRUE;
}

// Whether nobody online owns the mark. The story's rival gang paint is hidden then (Tag::DrawPaint).
BOOL NetGraffitiBare(int key, UINT mark) { return Online() && key >= 0 && mark < MARKS && s_applied[key][mark] == 0; }

// Whether other players' marks can be sprayed over (Tag::Exec0Default)
BOOL NetGraffitiShared() { return Online(); }

BOOL NetGraffitiLocked(int tag);

// Clears all owners for a new world (HostNetWorld, Menu/NetLobby.cpp)
void NetGraffitiReset() {
	memset(s_applied, 0, sizeof s_applied);
	memset(s_shown, NOBODY, sizeof s_shown);
	memset(s_painters, 0, sizeof s_painters);
	memset(s_wanted, 0, sizeof s_wanted);
	s_loaded = FALSE;
	// Use the graffiti the player last had in this gang, or the gang's own for sizes without one or with a drawing
	// (those are in the player's own save, which isn't loaded online)
	s_gang = HostNetGang();
	NetGraffitiChoice kept;
	BOOL known = HostNetGraffitiKept(&kept);
	for (UINT size = 0; size < SIZES && s_gang != 0; size++) {
		BOOL good = known && !(kept.custom >> size & 1) && kept.tag[size] / 28 == size && !NetGraffitiLocked(kept.tag[size]);
		g_SaveData.SetSelectedTag(0, (eTAGTYPE)size, good ? kept.tag[size] : HostGangSignature(s_gang, size), FALSE);
		HostLog("graffiti: gang %d, size %u: %s %d", s_gang, size, good ? "kept" : "the gang's own,", (int)g_SaveData.GetSelectedTag(0, (eTAGTYPE)size, FALSE));
	}
	for (UINT size = 0; size < SIZES; size++)   // a test's selection
		if (HostNetTestTag(size) >= 0) {
			g_SaveData.SetSelectedTag(0, (eTAGTYPE)size, HostNetTestTag(size), FALSE);
			s_gang = HostGangOfTag(HostNetTestTag(size));
		}
}

// Whether a disc graffiti can't be picked: another gang's, or not bought yet (CGraffitiEditor, state 3)
extern "C" int HostNetOwnsTag(int tag);
BOOL NetGraffitiLocked(int tag) {
	if (HostNetGraffitiId() == 0) return FALSE;
	return !HostNetOwnsTag(tag);
}

// Sends the local player's selection, with the picture of each drawing read from the game's texture files. Called
// once the game has loaded its own texture.
static void TellMine() {
	static const char * files[2] = { "Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS0.JTX", "Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS1.JTX" };
	NetGraffitiChoice choice;
	const void * pictures[SIZES];
	memset(&choice, 0, sizeof choice);
	DWORD * image = NULL;
	UINT read = 2;   // which of the two files image holds
	for (UINT size = 0; size < SIZES; size++) {
		pictures[size] = NULL;
		choice.tag[size] = (unsigned char)g_SaveData.GetSelectedTag(0, (eTAGTYPE)size, FALSE);
		if (!g_SaveData.GetCustomTagSelected(0, (eTAGTYPE)size, FALSE) && !HostNetTestCustom() && !HostModGraffiti(size, NULL)) continue;
		choice.tag[size] = g_firstTag[size];
		UINT which = size == 4 ? LARGE : SMALL;
		if (image == NULL) image = (DWORD *)operator new(0x100000);
		if (read != which && !ReadWhole(files[which], image, 0x100000)) continue;
		read = which;
		DWORD * picture = (DWORD *)operator new(g_pictureBytes[size]);
		CopyPicture(image, size, 0, picture, TRUE);
		pictures[size] = picture;
		choice.custom |= 1 << size;
	}
	HostNetGraffitiMine(s_gang, &choice, pictures);
	for (UINT size = 0; size < SIZES; size++)
		if (pictures[size] != NULL) operator delete((void *)pictures[size]);
	if (image != NULL) operator delete(image);
}

// Makes at most one painter per frame, for an owner that a draw asked for, in a free place or the one unused longest.
// Once a second, refreshes one whose choice changed or whose pictures arrived.
static void Painters() {
	for (int w = 0; w < 16; w++) {
		int owner = s_wanted[w];
		if (!owner) continue;
		s_wanted[w] = 0;
		NetGraffitiChoice choice;
		if (PainterOf(owner) >= 0 || !HostNetGraffitiOf(owner, &choice)) continue;
		int place = 0;
		for (int n = 1; n < PAINTERS; n++)
			if (s_painters[place].owner != 0 && (s_painters[n].owner == 0 || s_painters[n].used < s_painters[place].used)) place = n;
		if (s_painters[place].owner != 0 && s_frame - s_painters[place].used < 120) continue;   // all are in view
		s_painters[place].owner = owner;
		s_painters[place].choice = choice;
		s_painters[place].used = s_frame;
		Paint(place);
		HostLog("showing painter %d's graffiti", owner);
		return;
	}
	if (s_frame % 60 != 0) return;
	for (int n = 0; n < PAINTERS; n++) {
		Painter & painter = s_painters[n];
		NetGraffitiChoice choice;
		if (painter.owner == 0 || !HostNetGraffitiOf(painter.owner, &choice)) continue;
		if (painter.whole && !memcmp(&choice, &painter.choice, sizeof choice)) continue;
		painter.choice = choice;
		Paint(n);
		return;
	}
}

#ifdef JET2_TESTS
#include "sprayer.inc"
#else
static void TestSpray(int) {}
#endif

void NetGraffitiTick() {
	if (!g_tick60) return;
	int me = HostNetGraffitiId();
	if (me == 0 || !HostInStory()) {
		s_loaded = FALSE;
		return;
	}
	s_frame++;
	// The game reloaded its graffiti textures, which it frees between missions: send the player's choice again and
	// upload our textures again
	BOOL loaded = g_lpActMan->GetGlobal(eGLOBAL_MARKDEFAULTLOADED_MAYBE) != 0;
	if (loaded && !s_loaded) {
		TellMine();
		for (UINT set = 0; set < SETS; set++) {
			Upload(set, SMALL);
			Upload(set, LARGE);
		}
	}
	s_loaded = loaded;
	Painters();

	UINT newest = s_seenTag;
	for (CSysTagManagerChild * tag = g_lpTagManager.getTagList(); tag != NULL; tag = tag->next) {
		// Skip save points (type 5), which are each player's own. If another player sprayed over one, it would stop
		// being a save point until sprayed again, even with its menu open.
		int key = tag->excludeFromTagProgress || tag->type == 5 ? -1 : NetGraffitiKey(tag->stageID, tag->tagIndex);
		if (key < 0) continue;
		BOOL fresh = tag->id > s_seenTag;   // new since the last frame, its marks come from the save data
		if (tag->id > newest) newest = tag->id;
		int owner[MARKS];
		HostNetGraffitiOwners(key, owner);
		BOOL changed = FALSE;
		for (UINT i = 0; i < tag->GMarkCnt && i < MARKS; i++) {
			UINT state = tag->frontTagState >> i * 3 & 7;
			if (state == MINE && s_shown[key][i] != MINE) {
				// sprayed by the local player
				s_applied[key][i] = me;
				s_shown[key][i] = MINE;
				HostNetGraffitiSpray(key, i);
				continue;
			}
			if (owner[i] == 0) continue;
			BOOL ours = owner[i] == me || (owner[i] & GANG_BITS) != 0 && (owner[i] & GANG_BITS) == (me & GANG_BITS);
			UINT shown = ours ? MINE : OTHER;
			BOOL sprayed = owner[i] != s_applied[key][i];   // FALSE when only the local player's gang changed
			if (!sprayed && shown == s_shown[key][i]) continue;
			s_applied[key][i] = owner[i];
			s_shown[key][i] = (unsigned char)shown;
			changed = TRUE;
			tag->frontTagState &= ~(7 << i * 3);
			tag->frontTagState |= shown << i * 3;
			if (!sprayed || owner[i] == me) continue;   // the player's own, from an earlier connection
			if (fresh) {
				tag->marks[i].paintFade = 1.5f;
			} else {
				// just sprayed: fade the paint in with a puff, like the player's own
				tag->marks[i].paintFade = 0.0f;
				CEffectManager * effects = (CEffectManager *)g_lpActMan->GetAction(eACTID_EFFECTMANAGER);
				if (effects != NULL) effects->CreateEffect(0xC, &tag->marks[i].position, NULL);
#ifdef JET2_TESTS
				if (HostNetTestSpray() == 0) {   // the test's watcher goes there
					s_testTag = tag->id;
					s_testMark = i;
				}
#endif
				HostLog("painter %d sprayed mark %d of tag %d", owner[i], i, key);
			}
		}
		if (changed) {
			tag->backTagState2_MAYBE = tag->frontTagState;
			g_SaveData.SetTagState(tag->stageID, tag->tagIndex, 0, tag->frontTagState);
		}
	}
	s_seenTag = newest;
	TestSpray(me);
}
