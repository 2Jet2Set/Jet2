#pragma once
#include <windows.h>
#include <stdio.h>
// Input logging and replay (host/inputlog.cpp)
#pragma pack(push, 1)
struct LogPad {   // same layout as XPad in host/input.cpp
	WORD buttons;
	BYTE analog[8];
	SHORT lx, ly, rx, ry;
};
#pragma pack(pop)
void InputLogPad(int port, LogPad & pad);   // records the pad, or replaces it in a replay
DWORD InputLogMask(DWORD mask);             // the same for which pads are plugged in
void InputLogFrame();                       // once a frame
LogPad InputLogShown(int port);             // as the game last saw it, for the flight recorder (host/log.cpp)
// Appends a run's recording to a log. session is a file in logs, or null for this run. Past most bytes, only the
// header and the newest part are copied. False if there's no recording.
bool InputLogCopy(const char * session, FILE * out, size_t most);
bool InputReplaying();
