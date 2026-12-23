/* Menu texts from a European disc.

Jet2 is the USA game, whose text tables have a row for each of five languages, but the French, German and Spanish
rows are English or placeholders. The European executable has them translated, plus an Italian row. With a European
disc, the chosen language's rows are read from its D:\default.xbe and put in the game's tables. EuropeTables.inc
(tools/europe.py) has their addresses for each known executable, identified by link time. With any other disc the
tables stay as they are.

Italian is played as Spanish (HostLanguage, host/window.cpp), so its row replaces the Spanish one.

Kinds of table:
    rows    a pointer per language to a row of n texts
    pause   the same, declared as pointers to whole arrays (the pause screen's 84 texts per language)
    flat    the texts themselves, k per language, after `first` that belong to no language
    local   a flat table that's a function's static, filled where it's used (EuropeFlat)
    radio   a pointer per language to n lines of DJKTransmissionInfo. Only the text differs between languages.
    labels  texts with a language each, ending at language -1 (EuropeLabels) */
#include <xtl.h>
#include <string.h>
#include <stdlib.h>
#include "Europe.hpp"
#include "../Hud/CFramedTransmission.hpp"   // DJKTransmissionInfo

extern "C" int HostLanguage(void);         // host/window.cpp: the language the game uses, 0 to 4
extern "C" int HostLanguageChosen(void);   // the chosen language, 0 to 5
extern "C" void * HostDiscFileWhole(const char * name, unsigned * size);   // host/files.cpp
extern void HostLog(const char * format, ...);

static const unsigned k_builds[] = {
#define EUROPE_BUILD(...) __VA_ARGS__
#define EUROPE_ROWS(...)
#define EUROPE_PAUSE(...)
#define EUROPE_FLAT(...)
#define EUROPE_RADIO(...)
#define EUROPE_LOCAL(...)
#define EUROPE_LABELS(...)
#include "EuropeTables.inc"
#undef EUROPE_BUILD
#undef EUROPE_ROWS
#undef EUROPE_PAUSE
#undef EUROPE_FLAT
#undef EUROPE_RADIO
#undef EUROPE_LOCAL
#undef EUROPE_LABELS
};
enum { BUILDS = sizeof(k_builds) / sizeof(k_builds[0]) };

// the game's global tables
#define EUROPE_BUILD(...)
#define EUROPE_ROWS(name, n, ...) extern char ** name[];
#define EUROPE_PAUSE(name, n, ...) extern char * (* name[])[n];
#define EUROPE_FLAT(name, k, first, ...) extern char * name[];
#define EUROPE_RADIO(name, n, ...) extern DJKTransmissionInfo * name[];
#define EUROPE_LOCAL(...)
#define EUROPE_LABELS(...)
#include "EuropeTables.inc"
#undef EUROPE_ROWS
#undef EUROPE_PAUSE
#undef EUROPE_FLAT
#undef EUROPE_RADIO
#undef EUROPE_LOCAL
#undef EUROPE_LABELS

enum eKIND { ROWS, FLAT, RADIO, LOCAL, LABELS };
struct Table {
	eKIND    kind;
	void *   table;        // the game's table, NULL for a function's static
	int      n;            // rows, radio: entries per row; flat, local: texts per language; labels: bytes per entry
	int      first;        // flat, local: texts before the first language's
	unsigned at[BUILDS];   // address in each European executable
};
static const Table k_tables[] = {
#define EUROPE_ROWS(name, n, ...) { ROWS, name, n, 0, { __VA_ARGS__ } },
#define EUROPE_PAUSE(name, n, ...) { ROWS, name, n, 0, { __VA_ARGS__ } },
#define EUROPE_FLAT(name, k, first, ...) { FLAT, name, k, first, { __VA_ARGS__ } },
#define EUROPE_RADIO(name, n, ...) { RADIO, name, n, 0, { __VA_ARGS__ } },
#define EUROPE_LOCAL(name, k, first, ...)
#define EUROPE_LABELS(name, bytes, ...)
#include "EuropeTables.inc"
#undef EUROPE_ROWS
#undef EUROPE_PAUSE
#undef EUROPE_FLAT
#undef EUROPE_RADIO
#undef EUROPE_LOCAL
#undef EUROPE_LABELS
};
// tables passed in by the game, by eEUROPE
static const Table k_locals[EUROPE_COUNT] = {
#define EUROPE_ROWS(...)
#define EUROPE_PAUSE(...)
#define EUROPE_FLAT(...)
#define EUROPE_RADIO(...)
#define EUROPE_LOCAL(name, k, first, ...) { LOCAL, NULL, k, first, { __VA_ARGS__ } },
#define EUROPE_LABELS(name, bytes, ...) { LABELS, NULL, bytes, 0, { __VA_ARGS__ } },
#include "EuropeTables.inc"
#undef EUROPE_BUILD
#undef EUROPE_ROWS
#undef EUROPE_PAUSE
#undef EUROPE_FLAT
#undef EUROPE_RADIO
#undef EUROPE_LOCAL
#undef EUROPE_LABELS
};

// An Xbox executable's section: rawSize bytes at raw in the file, loaded at address
struct XbeSection {
	UINT flags, address, size, raw, rawSize, name, references, head, tail;
	BYTE digest[20];
};
static const BYTE * s_image;    // the whole file, kept because the game's texts point into it
static unsigned     s_size;
static int          s_build = -1;   // index in k_builds
static int          s_from, s_to;   // the language to read (2 to 5) and the game's row for it

static UINT Read32(unsigned offset) {
	UINT value;
	memcpy(&value, s_image + offset, 4);
	return value;
}

// The bytes at an address of the executable, NULL if the file doesn't have that many there
static const BYTE * At(UINT address, unsigned bytes) {
	UINT base = Read32(0x104), count = Read32(0x11C), headers = Read32(0x120) - base;
	for (UINT i = 0; i < count; i++) {
		unsigned at = headers + i * sizeof(XbeSection);
		if (at + sizeof(XbeSection) > s_size) return NULL;
		XbeSection s;
		memcpy(&s, s_image + at, sizeof s);
		if (address >= s.address && address - s.address < s.rawSize) {
			unsigned offset = address - s.address;
			if (bytes > s.rawSize - offset || s.raw > s_size || s.rawSize > s_size - s.raw) return NULL;
			return s_image + s.raw + offset;
		}
	}
	return NULL;
}

static bool Word(UINT address, UINT * value) {
	const BYTE * p = At(address, 4);
	if (p == NULL) return false;
	memcpy(value, p, 4);
	return true;
}

// Reads the text pointer at an address. False if there's no valid text. A null pointer is only valid with mayBeNull
// (radio lines that are only a sound).
static bool Text(UINT address, char ** text, bool mayBeNull = false) {
	UINT pointer;
	if (!Word(address, &pointer)) return false;
	*text = NULL;
	if (pointer == 0) return mayBeNull;
	const BYTE * p = At(pointer, 1);
	if (p == NULL) return false;
	for (const BYTE * end = p; end < s_image + s_size; end++) {
		if (*end == 0) {
			*text = (char *)p;
			return true;
		}
	}
	return false;
}

// Reads the disc's executable once. True if it's a known European one and the language isn't Japanese or English.
static bool Load() {
	static bool tried;
	if (!tried) {
		tried = true;
		s_from = HostLanguageChosen();
		s_to = HostLanguage();
		if (s_from < 2) return false;
		s_image = (const BYTE *)HostDiscFileWhole("D:\\default.xbe", &s_size);
		if (s_image == NULL || s_size < 0x180 || memcmp(s_image, "XBEH", 4) != 0) return false;
		for (int i = 0; i < BUILDS; i++) {
			if (Read32(0x114) == k_builds[i]) s_build = i;
		}
		HostLog(s_build >= 0 ? "texts: language %d from the disc's European executable"
		                     : "texts: language %d, and the disc's executable is not a European one: the menus are the USA game's",
		        s_from);
	}
	return s_build >= 0;
}

// Reads n texts from pointers at an address. NULL if any is missing. Ends with an extra NULL, which the trick names
// need.
static char ** Texts(UINT address, int n) {
	char ** row = (char **)malloc((n + 1) * sizeof(char *));
	for (int i = 0; i < n; i++) {
		if (!Text(address + 4 * i, &row[i])) {
			free(row);
			return NULL;
		}
	}
	row[n] = NULL;
	return row;
}

// Copies into the game's row, because the port adds texts after the first n (such as the settings names on the
// options page). A language that shares the Japanese or English row gets a new one.
static void FillRows(const Table & t) {
	UINT row;
	if (!Word(t.at[s_build] + 4 * s_from, &row)) return;
	char ** texts = Texts(row, t.n);
	if (texts == NULL) return;
	char *** table = (char ***)t.table;
	if (table[s_to] == table[0] || table[s_to] == table[1]) {
		table[s_to] = texts;
		return;
	}
	memcpy(table[s_to], texts, t.n * sizeof(char *));
	free(texts);
}

static void FillFlat(const Table & t, char ** table) {
	char ** texts = Texts(t.at[s_build] + 4 * (t.first + s_from * t.n), t.n);
	if (texts == NULL) return;
	for (int i = 0; i < t.n; i++) {
		table[t.first + s_to * t.n + i] = texts[i];
	}
	free(texts);
}

static void FillRadio(const Table & t) {
	UINT row;
	if (!Word(t.at[s_build] + 4 * s_from, &row)) return;
	DJKTransmissionInfo * lines = (DJKTransmissionInfo *)malloc(t.n * sizeof(DJKTransmissionInfo));
	for (int i = 0; i < t.n; i++) {
		UINT at = row + 20 * i;   // four words and the text's address
		if (!Word(at, &lines[i].type) || !Word(at + 4, &lines[i].index) || !Word(at + 8, (UINT *)&lines[i].soundBank)
		    || !Word(at + 12, &lines[i].field) || !Text(at + 16, &lines[i].text, true)) {
			free(lines);
			return;
		}
	}
	((DJKTransmissionInfo **)t.table)[s_to] = lines;
}

void EuropeTexts() {
	if (!Load()) return;
	for (const Table & t : k_tables) {
		switch (t.kind) {
		case ROWS: FillRows(t); break;
		case FLAT: FillFlat(t, (char **)t.table); break;
		case RADIO: FillRadio(t); break;
		default: break;
		}
	}
}

char ** EuropeFlat(eEUROPE table, char ** texts) {
	static bool done[EUROPE_COUNT];
	if (!done[table]) {
		done[table] = true;
		if (Load() && k_locals[table].kind == LOCAL) FillFlat(k_locals[table], texts);
	}
	return texts;
}

// The game's two label lists. The longer entries also have the player they're for.
struct Label8 {
	int    language;
	char * text;
};
struct Label12 {
	int    language;
	int    owner;
	char * text;
};

void * EuropeLabels(eEUROPE table, void * labels) {
	static void * made[EUROPE_COUNT];
	static bool done[EUROPE_COUNT];
	const Table & t = k_locals[table];
	if (!done[table]) {
		done[table] = true;
		if (Load() && t.kind == LABELS) {
			enum { MOST = 64 };
			Label12 * long12 = (Label12 *)malloc((MOST + 1) * sizeof(Label12));
			Label8 * short8 = (Label8 *)malloc((MOST + 1) * sizeof(Label8));
			int count = 0;
			bool whole = false;
			for (UINT at = t.at[s_build]; count < MOST; at += t.n) {
				UINT language, owner = (UINT)-1;
				char * text;
				if (!Word(at, &language)) break;
				if (language == (UINT)-1) {
					whole = true;
					break;
				}
				if (t.n == 12 && !Word(at + 4, &owner)) break;
				if (!Text(at + t.n - 4, &text)) break;
				if ((int)language != s_from) continue;
				long12[count].language = short8[count].language = s_to;
				long12[count].owner = (int)owner;
				long12[count].text = short8[count].text = text;
				count++;
			}
			long12[count].language = short8[count].language = -1;
			long12[count].owner = -1;
			long12[count].text = short8[count].text = NULL;
			if (whole && count > 0) {
				made[table] = t.n == 12 ? (void *)long12 : (void *)short8;
			}
			free(t.n == 12 ? (void *)short8 : (void *)long12);
			if (made[table] == NULL) free(t.n == 12 ? (void *)long12 : (void *)short8);
		}
	}
	return made[table] != NULL ? made[table] : labels;
}
