// File names for system calls and SDL: UTF-8 with the system's slashes. The game's and the host's are Windows' (wide,
// backslashes).
#pragma once
#include <windows.h>
#include <string.h>
#include <string>
#include <SDL3/SDL_misc.h>
// posix/kernel.cpp has HostNativePath and HostRealExecutable, posix/windows.h their declarations

// With a trailing slash. The libraries it loads are there.
inline std::string HostProgramFolder() {
	std::string path = HostRealExecutable();
	return path.substr(0, path.find_last_of("/\\") + 1);
}

// In the system's file manager
inline void HostOpenFolder(const wchar_t * path) {
	std::string folder = HostNativePath(path);
#ifndef _WIN32   // Windows takes the path as it is
	std::string url = "file://";
	for (unsigned char c : folder) {
		char hex[4];
		snprintf(hex, sizeof hex, "%%%02X", c);
		url += isalnum(c) || strchr("/-_.~", c) ? std::string(1, (char)c) : hex;
	}
	folder = url;
#endif
	SDL_OpenURL(folder.c_str());
}
