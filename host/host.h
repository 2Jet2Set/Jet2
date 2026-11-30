#pragma once
void HostDumpThread(void * thread);
void HostLog(const char * format, ...);
[[noreturn]] void HostFatal(const char * format, ...);
