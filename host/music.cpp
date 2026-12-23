// Custom music: songs in mods/music play as radio songs. The launcher encodes each to a WAV in mods/music/.cache
// (host/musiccache.h), and songs that aren't encoded aren't listed. The game asks for D:\$custom\N.adx, and
// host/files.cpp opens song N's WAV instead (HostCustomMusicFile).
#include <windows.h>
#include "host.h"
#include "musiccache.h"
#include "native.h"

extern "C" int HostCustomMusicSetting(void);   // host/window.cpp
extern "C" int HostCustomMusicCount(void);

namespace {

namespace fs = std::filesystem;

struct Song {
	std::wstring file;   // the WAV in the cache
	std::string title;   // the source's file name, no extension
};
std::vector<Song> s_songs;
bool s_started;

// JSRF_TEST_MUSIC="COUNT,SECONDS,FIRST" replaces mods/music with COUNT tones of that length, named from Test FIRST on,
// written to test-music in the working folder
bool TestSongs() {
	const char * test = getenv("JSRF_TEST_MUSIC");
	if (!test) return false;
	int count = 4, seconds = 8, first = 0;
	sscanf(test, "%d,%d,%d", &count, &seconds, &first);
	std::error_code e;
	fs::create_directories("test-music", e);
	for (int n = 0; n < count; n++) {
		fs::path file = fs::absolute(fs::path("test-music") / (std::to_string(n) + ".wav"), e);
		FILE * out = _wfopen(file.wstring().c_str(), L"wb");
		if (!out) continue;
		unsigned frames = 44100u * seconds, bytes = frames * 4;
		struct { char riff[4]; unsigned size; char wave[8]; unsigned fmtSize; unsigned short format, channels; unsigned rate, byteRate; unsigned short align, bits; char data[4]; unsigned dataSize; } header = {
			{ 'R', 'I', 'F', 'F' }, 36 + bytes, { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' }, 16, 1, 2, 44100, 44100 * 4, 4, 16, { 'd', 'a', 't', 'a' }, bytes };
		fwrite(&header, sizeof header, 1, out);
		std::vector<short> samples(frames * 2);
		for (unsigned i = 0; i < frames; i++)
			samples[i * 2] = samples[i * 2 + 1] = (short)(3000 * sin(6.2831853 * (220 + 110 * n) * i / 44100));
		fwrite(samples.data(), 2, samples.size(), out);
		fclose(out);
		s_songs.push_back({ file.wstring(), "Test " + std::to_string(first + n) });
	}
	HostLog("custom music: %d test songs of %d seconds", (int)s_songs.size(), seconds);
	return true;
}

void Start() {
	if (s_started) return;
	s_started = true;
	if (TestSongs()) return;
	wchar_t exe[MAX_PATH];
	GetModuleFileNameW(nullptr, exe, MAX_PATH);
	std::string native = HostNativePath(exe);   // must match the launcher's, since cache files are named by it
	bool listed;
	int missing = 0;
	for (const musiccache::SongFile & song : musiccache::List(musiccache::Folder(fs::path(std::u8string(native.begin(), native.end())).parent_path()), &listed)) {
		if (musiccache::Ready(song)) s_songs.push_back({ song.cached.wstring(), song.title });
		else missing++;
	}
	HostLog("custom music: %d songs ready%s", (int)s_songs.size(), missing ? ", some not converted yet (open the launcher)" : "");
}

}  // namespace

// host/window.cpp calls this at boot if the setting is on
void HostCustomMusicStart() {
	Start();
}

// Empty if there's no song n
std::wstring HostCustomMusicFile(int n) {
	if (!s_started) return L"";
	return n >= 0 && n < (int)s_songs.size() ? s_songs[n].file : L"";
}

extern "C" {

// 0 off, 1 mixed, 2 only. Mixed becomes 0 when no song is encoded. Only stays 2, and the radio is silent.
int HostCustomMusicMode(void) {
	int mode = HostCustomMusicSetting();
	if (!mode) return 0;
	Start();
	return mode == 2 || HostCustomMusicCount() > 0 ? mode : 0;
}

int HostCustomMusicCount(void) {
	return s_started ? (int)s_songs.size() : 0;
}

// "D:\$custom\N.adx", or 0 if there's no such song
int HostCustomMusicPath(int n, char * path, int size) {
	if (n < 0 || n >= HostCustomMusicCount()) return 0;
	snprintf(path, size, "D:\\$custom\\%d.adx", n);
	return 1;
}

// What a save keeps for song n: a hash of its title, so it is still the same song once others are added
unsigned HostCustomMusicKey(int n) {
	if (n < 0 || n >= HostCustomMusicCount()) return 0x1E;
	unsigned hash = 2166136261u;
	for (unsigned char c : s_songs[n].title) hash = (hash ^ c) * 16777619u;
	return 0x80000001 | hash;
}

// The music number of a saved song, or 0x1E, the game's default, if it is gone. Saves up to 0.9.28 have the number.
int HostCustomMusicFind(unsigned key) {
	int count = HostCustomMusicMode() ? HostCustomMusicCount() : 0;
	if (key < 0x80000000) return key - 0x100 < (unsigned)count ? (int)key : 0x1E;
	for (int n = 0; n < count; n++)
		if (HostCustomMusicKey(n) == key) return 0x100 + n;
	return 0x1E;
}

// Song n's file name, for the garage's list
int HostCustomMusicTitle(int n, char * title, int size) {
	if (n < 0 || n >= HostCustomMusicCount()) return 0;
	snprintf(title, size, "%s", s_songs[n].title.c_str());
	return 1;
}

}
