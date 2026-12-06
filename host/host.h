#pragma once
#include <stdio.h>
void HostDumpThread(void * thread);
void HostDumpOtherThreads();
void HostLog(const char * format, ...);
void HostRecentLog(FILE * out);   // the last lines logged, oldest first
[[noreturn]] void HostFatal(const char * format, ...);

// Where the time of a frame goes, for the hitch log: seconds and counts since the last frame.
enum { SPENT_COMPILE, SPENT_HASH, SPENT_CREATE, SPENT_KINDS };
extern double g_spent[SPENT_KINDS];
extern unsigned g_spentCount[SPENT_KINDS];
double HostSeconds();
#include <string>
void HostShaderFailed(const std::string & source, const char * errors);   // logs it and saves the source (device.cpp)
