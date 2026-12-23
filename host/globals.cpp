// Data the game writes directly, and the critical section functions it calls by their kernel names
#include <windows.h>

extern "C" {

void HostEnterCriticalSection(CRITICAL_SECTION * section);   // files.cpp
void HostInitializeCriticalSection(CRITICAL_SECTION * section);
void HostLeaveCriticalSection(CRITICAL_SECTION * section);

// the deferred render states (D3DRS_FOGENABLE on) follow the first 82
alignas(16) DWORD D3D__RenderState[82 + 64];
alignas(16) DWORD D3D__TextureState[128];
DWORD D3D__DirtyFlags;
DWORD * D3D__IndexData;

void RtlEnterCriticalSection(CRITICAL_SECTION * section) { HostEnterCriticalSection(section); }
void RtlInitializeCriticalSection(CRITICAL_SECTION * section) { HostInitializeCriticalSection(section); }
void RtlLeaveCriticalSection(CRITICAL_SECTION * section) { HostLeaveCriticalSection(section); }

}

// The game reads the active pad as g_inputs[4], so it must come right after the array (x64/edits.py HOOKS). An Inputs
// is 0x40 bytes. Mach-O symbols need a leading _.
#ifdef __APPLE__
#define INPUTS "_g_inputs"
#define ACTIVE "_g_activeControllerInput_MAYBE"
#else
#define INPUTS "g_inputs"
#define ACTIVE "g_activeControllerInput_MAYBE"
#endif
__asm__(R"(
	.data
	.balign 16
	.globl )" INPUTS R"(
)" INPUTS R"(:
	.zero 256
	.globl )" ACTIVE R"(
)" ACTIVE R"(:
	.zero 64
	.text
)");
