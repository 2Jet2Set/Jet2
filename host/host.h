#pragma once
#include <stdint.h>
#include <stdio.h>
void HostDumpThread(void * thread);
void HostDumpOtherThreads();
void HostLog(const char * format, ...);
extern char g_card[128];
void HostMachine(char * text, size_t size);
extern thread_local bool g_systemHeap;   // host/crt.cpp
bool HostSpecs();   // a hidden run that finds the settings for this computer (host/specs.cpp)
void HostLogEnded(const char * why);   // logs a clean exit (host/log.cpp)
void HostEvent(const char * format, ...);   // adds a line to the flight recorder, logged on a crash (host/log.cpp)
void HostLogCopy(FILE * out);   // this run's log and what a crash adds to it
[[noreturn]] void HostFatal(const char * format, ...);

// Where a frame's time goes, for the hitch log
enum { SPENT_COMPILE, SPENT_HASH, SPENT_CREATE, SPENT_KINDS };
extern double g_spent[SPENT_KINDS];
extern unsigned g_spentCount[SPENT_KINDS];
double HostSeconds();
uint64_t HostHashBytes(const void * data, size_t bytes);   // to detect changed memory (device.cpp)
uint64_t HostProbeBytes(const void * data, size_t bytes);  // samples the data, needs at least 8 bytes
#include <string>
void HostShaderFailed(const std::string & source, const char * errors);   // logs it and saves the source (device.cpp)
