// What a stubbed library function does until the host defines it.
#include <windows.h>
#include "host.h"

extern "C" void __stdcall HostStubCalled(const char * name) {
	static const char * seen[1024];
	static int count;
	for (int i = 0; i < count; i++) if (seen[i] == name) return;
	if (count < 1024) seen[count++] = name;
	HostLog("stub: %s", name);
}
