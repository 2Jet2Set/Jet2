// The names of files as this system's own calls have them, and SDL's: UTF-8, and the system's slashes. The game's and
// the host's names are Windows' (wide, with backslashes).
#pragma once
#include <windows.h>
#include <string>
// (posix/kernel.cpp has HostNativePath and HostRealExecutable, and posix/windows.h their declarations)

// The folder the program's own file is in, with the slash at its end: where the libraries it loads are
inline std::string HostProgramFolder() {
	std::string path = HostRealExecutable();
	return path.substr(0, path.find_last_of("/\\") + 1);
}
