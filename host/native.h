// File names for system calls and SDL: UTF-8 with the system's slashes. The game's and the host's are Windows' (wide,
// backslashes).
#pragma once
#include <windows.h>
#include <string>
// posix/kernel.cpp has HostNativePath and HostRealExecutable, posix/windows.h their declarations

// With a trailing slash. The libraries it loads are there.
inline std::string HostProgramFolder() {
	std::string path = HostRealExecutable();
	return path.substr(0, path.find_last_of("/\\") + 1);
}
