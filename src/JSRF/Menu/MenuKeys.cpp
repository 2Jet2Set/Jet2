/* Key hints along the bottom of menus, such as "Space  Select    Shift  Back    WASD  Move", while the keyboard was
last used (HostKeyHint). The settings and Online have their own line. */

#include "../Event/Action.hpp"
#include <string.h>
#include <stdio.h>

extern "C" const char * HostKeyHint(int control);   // host/input.cpp: a control's key (host/pads.h order), or NULL on a pad
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);
BOOL PauseSettingsOpen();   // PauseSettings.cpp
BOOL NetLobbyOpen();        // NetLobby.cpp, has its own line

enum { KEY_A = 0, KEY_B = 1, KEY_START = 9, KEY_UP = 16, KEY_DOWN = 17, KEY_LEFT = 18, KEY_RIGHT = 19 };

static BOOL Up(int id) { return g_lpActMan->GetAction((eACTID)id) != NULL; }

// Appends "Space  Select" to the line if the control has a key
static void Add(char * line, int control, const char * does) {
	const char * key = HostKeyHint(control);
	if (key == NULL || strlen(line) > 150) return;
	sprintf(line + strlen(line), "%s%s  %s", line[0] ? "    " : "", key, does);
}

// Appends the movement keys: "WASD" if all are letters, else "Up/Down/Left/Right"
static void AddMove(char * line) {
	const char * up = HostKeyHint(KEY_UP), * down = HostKeyHint(KEY_DOWN), * left = HostKeyHint(KEY_LEFT), * right = HostKeyHint(KEY_RIGHT);
	if (up == NULL || down == NULL || left == NULL || right == NULL || strlen(line) > 120) return;
	const char * gap = line[0] ? "    " : "";
	if (!up[1] && !down[1] && !left[1] && !right[1]) sprintf(line + strlen(line), "%s%s%s%s%s  Move", gap, up, left, down, right);
	else sprintf(line + strlen(line), "%s%s/%s/%s/%s  Move", gap, up, down, left, right);
}

// Draws the open menu's key line for keyboard players, called every frame by CActMan's draw
void MenuKeyHints() {
	if (g_lpActMan == NULL || HostKeyHint(KEY_A) == NULL || PauseSettingsOpen() || NetLobbyOpen()) return;
	BOOL title = Up(eACTID_TITLESCREEN), pause = Up(eACTID_PAUSESCREEN);
	BOOL menu = title || pause || Up(eACTID_ROBOYMENUFULL) || Up(eACTID_CHARACTERSELECT) || Up(eACTID_SAVEMENU) ||
	            Up(eACTID_MESSAGEBOX) || Up(eACTID_GRAFFITIMENU) || Up(eACTID_GRAFFITIEDITOR) || Up(eACTID_GRAFFITITAGSELECT) ||
	            Up(eACTID_VERSUSTAGSELECT) || Up(eACTID_VERSUSMODESELECT) || Up(eACTID_VSMENU_MAYBE);
	for (int id = eACTID_MENUCHILD_MAYBE_MIN; id <= eACTID_MENUCHILD_MAYBE_MAX && !menu; id++) menu = Up(id);
	if (!menu) return;
	char line[200];
	line[0] = 0;
	Add(line, KEY_A, "Select");
	Add(line, KEY_B, "Back");
	AddMove(line);
	if (pause) Add(line, KEY_START, "Resume");
	else if (title) Add(line, KEY_START, "Start");
	drawText(41.0f, 463.0f, 1.05f, 0xC0000000, 0.5f, 0.5f, line);
	drawText(40.0f, 462.0f, 1.05f, 0xFFFFFFFF, 0.5f, 0.5f, line);
}

// Replaces pad button names in game text for keyboard and PlayStation players: "Press the B Button to go back."
// becomes "Press Shift to go back." All text drawn or measured passes through here (x64/edits.py), so widths match.
// On a keyboard, a name broken across lines ("press the B $nbutton") is kept.
extern "C" const char * HostPadHint(int control);   // host/input.cpp: a PlayStation pad's name for a control, else NULL

static BOOL Same(const char * text, const char * word) {   // text begins with word, ignoring case
	for (; *word; text++, word++) {
		char a = *text, b = *word;
		if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
		if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
		if (a != b) return FALSE;
	}
	return TRUE;
}

static BOOL Letter(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c & 0x80); }

// Length of the colour code ("$c5") and opening quote (the Japanese font's, 81 67) before a name
static size_t Marks(const char * text) {
	size_t n = 0;
	if (text[0] == '$' && text[1] == 'c' && text[2]) n = 3;
	if (text[n] == '\x81' && text[n + 1] == 'g') n += 2;
	return n;
}

// How much of word text begins with. May be partial when text ends first, as for a line being typed out.
static size_t Begun(const char * text, const char * word) {
	size_t n = 0;
	for (char one[2] = {}; word[n] && text[n]; n++) {
		one[0] = word[n];
		if (!Same(text + n, one)) return 0;
	}
	return n;
}

// Length of the button name at text, 0 if none. Writes its replacement to into (64 bytes).
static size_t Named(const char * text, char * into) {
	// text before and after the button's letter: English, then the European discs' languages
	static const struct { const char * before, * behind; } forms[] = {
		{ "the ", " button" }, { "", " button" }, { "le bouton ", "" }, { "bouton ", "" }, { "die ", "-Taste" }, { "", "-Taste" },
		{ "el bot\xF3n ", "" }, { "bot\xF3n ", "" }, { "il pulsante ", "" }, { "pulsante ", "" }, { "il tasto ", "" }, { "tasto ", "" } };
	static const char letters[] = "ABXY";   // controls 0 to 3 (host/pads.h)
	static const struct { const char * name; int control; } words[] = {
		{ "left trigger", 6 }, { "right trigger", 7 }, { "START button", KEY_START }, { "left thumbstick button", 10 } };
	const BOOL keys = HostKeyHint(KEY_A) != NULL;
	for (size_t f = 0; f < sizeof forms / sizeof forms[0]; f++) {
		size_t before = strlen(forms[f].before), whole = strlen(forms[f].behind);
		if (!Same(text, forms[f].before)) continue;
		size_t marks = Marks(text + before), at = before + marks;
		const char * letter = text[at] ? strchr(letters, text[at]) : NULL;
		if (letter == NULL) continue;
		size_t behind = Begun(text + at + 1, forms[f].behind);
		// a line still being typed out: "the B b", or on a pad, where only the letter changes, "the B "
		if (behind != whole && (text[at + 1 + behind] || behind < (size_t)(keys || !before ? 2 : 1))) continue;
		if (behind == whole && Letter(text[at + 1 + behind]) && text[at + 1 + behind] != '\x81') continue;
		const char * name = keys ? HostKeyHint((int)(letter - letters)) : HostPadHint((int)(letter - letters));
		if (name == NULL) continue;
		if (keys) sprintf(into, "%.*s%s", (int)marks, text + before, name);
		else sprintf(into, "%.*s%s%.*s", (int)at, text, name, (int)behind, text + at + 1);
		return at + 1 + behind;
	}
	size_t the = Same(text, "the ") ? 4 : 0, marks = Marks(text + the), at = the + marks;
	for (size_t w = 0; w < sizeof words / sizeof words[0]; w++) {
		size_t length = strlen(words[w].name);
		if (!Same(text + at, words[w].name) || (Letter(text[at + length]) && text[at + length] != '\x81')) continue;
		const char * name = keys ? HostKeyHint(words[w].control) : HostPadHint(words[w].control);
		if (name == NULL) continue;
		sprintf(into, "%.*s%s", (int)marks, text + the, name);
		return at + length;
	}
	return 0;
}

char * MenuKeyText(char * text) {
	static char made[8][256];               // a line is measured, then drawn, and several can be shown at once
	static int next;
	if (text == NULL || g_lpActMan == NULL || (HostKeyHint(KEY_A) == NULL && HostPadHint(KEY_A) == NULL)) return text;
	char * out = NULL;
	size_t used = 0;
	for (const char * p = text; *p; ) {
		char name[64];
		size_t length = 0;
		// not mid-word, but the last letter of a code ("$n") doesn't count
		if (p == text || !Letter(p[-1]) || (p - text >= 2 && p[-2] == '$')) length = Named(p, name);
		if (length && out == NULL) {   // first button found: copy the text so far
			used = (size_t)(p - text);
			if (used >= sizeof made[0] - 64) return text;
			out = made[next++ & 7];
			memcpy(out, text, used);
		}
		if (out == NULL) { p++; continue; }
		size_t more = length ? strlen(name) : 1;
		if (used + more >= sizeof made[0] - 1) return text;   // too long, leave it unchanged
		memcpy(out + used, length ? name : p, more);
		used += more;
		p += length ? length : 1;
	}
	if (out == NULL) return text;
	out[used] = 0;
	return out;
}
