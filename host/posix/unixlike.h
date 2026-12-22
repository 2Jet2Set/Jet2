// The system's own calls for files, folders and time. mingw-w64 has most of them for Windows; the rest are declared here
// (sys_windows.cpp).
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#ifdef _WIN32
#define O_CLOEXEC _O_NOINHERIT
extern "C" {
long long pread(int fd, void * buffer, size_t bytes, long long offset);
long long pwrite(int fd, const void * buffer, size_t bytes, long long offset);
int fsync(int fd);
int setenv(const char * name, const char * value, int replace);
int unsetenv(const char * name);
int HostRename(const char * from, const char * to);
}
#define rename HostRename
#define mkdir(name, mode) mkdir(name)
#else
#define O_BINARY 0
#endif
