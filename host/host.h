#pragma once
void HostDumpThread(void * thread);
void HostDumpOtherThreads();
void HostLog(const char * format, ...);
[[noreturn]] void HostFatal(const char * format, ...);
