#pragma once
// Versus mode between machines over the network (host/net.cpp)
#include "inputlog.h"   // LogPad: the Xbox pad's state

namespace net {

// Whether this process is playing a session (JSRF_NET)
bool Session();
int Players();
int Slot();                              // this machine's port
void Boot();                             // JSRF_NET, before the options are read (host/window.cpp)
void Options();                          // the session's settings over the player's (ReadOptions)
void Tick(const LogPad & local);         // before a tick's pads are read. Returns once every player's pad has arrived.
void Pad(int port, LogPad & pad);        // a player's pad this tick
void Checkpoint(unsigned long tick, unsigned hash);   // state hash after a tick, compared between the machines
double Pace();                           // tick time factor that keeps the machines together
void End(const char * why);              // restarts the game without the session
bool MainThread();                       // the game's thread, whose file reads are waited for

}
