// The game's memory from the system, and the mission files in it.
#include <windows.h>
#include <stdlib.h>
#include <stdint.h>
#include "host.h"

extern "C" void * HostLowAlloc(void * address, SIZE_T bytes, DWORD type, DWORD protect);   // posix/memory.cpp

extern "C" void * __stdcall HostVirtualAlloc(void * address, SIZE_T bytes, DWORD type, DWORD protect) {
	void * base = HostLowAlloc(address, bytes, type, protect);
	HostEvent("VirtualAlloc %p, %zu bytes, type %lx: %p", address, bytes, type, base);
	return base;
}

// The mission files in use (CMission::WaitMssnBin and setupFromBin take one, the mission's end lets it go): one
// released while its mission still runs is a bug, and the log gets who released it, the frames of the caller. An online
// map change crashed in CMission::InitStage1 reading a mission file already released.
extern "C" void HostLogStack(const char * why);   // host/log.cpp
struct MissionFile { void * mission, * file; };
static MissionFile s_missionFiles[4];
static SRWLOCK s_missionLock = SRWLOCK_INIT;

void HostTextureMission();   // host/textures.cpp
extern "C" void HostMissionFile(void * mission, void * file, unsigned id) {
	HostTextureMission();
	HostLog("mission %x takes its file %p", id, file);
	AcquireSRWLockExclusive(&s_missionLock);
	MissionFile * slot = nullptr;
	for (MissionFile & m : s_missionFiles)
		if (m.mission == mission || (!slot && !m.mission)) slot = &m;
	if (slot) *slot = { mission, file };
	ReleaseSRWLockExclusive(&s_missionLock);
}

extern "C" void HostMissionEnded(void * mission) {
	AcquireSRWLockExclusive(&s_missionLock);
	for (MissionFile & m : s_missionFiles)
		if (m.mission == mission) m = {};
	ReleaseSRWLockExclusive(&s_missionLock);
}

// The 64-bit game's missions hold what was built of the file (WideLoadMission), which goes with the file's own block:
// WideBlockFreed tells of each thing built that it frees
extern "C" void HostMissionBuiltFreed(void * built) {
	AcquireSRWLockExclusive(&s_missionLock);
	bool inUse = false;
	for (MissionFile & m : s_missionFiles)
		if (m.mission && m.file == built) inUse = true, m = {};
	ReleaseSRWLockExclusive(&s_missionLock);
	if (!inUse) return;
	char line[96];
	snprintf(line, sizeof line, "ERROR: a running mission's file %p is released, by:", built);
	HostLogStack(line);
}

extern "C" int __stdcall HostVirtualFree(void * address, SIZE_T bytes, DWORD type) {
	HostEvent("VirtualFree %p, %zu bytes, type %lx", address, bytes, type);
	if (type == MEM_RELEASE && address) {
		AcquireSRWLockExclusive(&s_missionLock);
		bool inUse = false;
		for (MissionFile & m : s_missionFiles)
			if (m.file == address) inUse = true, m = {};
		ReleaseSRWLockExclusive(&s_missionLock);
		if (inUse) {
			char line[96];
			snprintf(line, sizeof line, "ERROR: a running mission's file %p is released, by:", address);
			HostLogStack(line);
		}
	}
	return VirtualFree(address, bytes, type);
}

// The game's HeapAlloc of the process heap
extern "C" void * __stdcall HostHeapAlloc(HANDLE, DWORD, SIZE_T bytes) { return malloc(bytes); }   // the game's, zeroed (crt.cpp)
extern "C" int __stdcall HostHeapFree(HANDLE, DWORD, void * p) {
	free(p);
	return TRUE;
}
