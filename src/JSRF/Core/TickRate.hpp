/* JSRF PC port: JSRF/Core/TickRate.hpp
The rate the game's logic runs at. The Xbox game steps once a frame at 60 Hz and counts everything in those frames; the
port steps g_tickRate times a second (60, 120 or 240; the game runs at the same speed), each tick g_tickStep of
such a frame.

A system made to run at the tick rate scales what moves continuously by g_tickStep (positions, speeds, angles,
animation frames) and keeps what counts or decides on the 60 Hz frames, done only when g_tick60 is set (counters,
waits, cues, random numbers, collision and trigger registration). Its class registers its vtable with
TickRateConvert; every other action runs on the 60 Hz frames alone, as on the Xbox. At 60 every tick is one of those
frames and the game is as it was.
*/
#pragma once

#include <xtl.h>

struct CActBase;

extern int g_tickRate;      // ticks a second
extern float g_tickStep;    // of a 60 Hz frame, a tick
extern BOOL g_tick60;       // this tick starts a 60 Hz frame (and runs every action)

void TickRateBegin();                           // at the start of each tick
void TickRateConvert(const void * vtable);      // a class whose objects run every tick
BOOL TickRateRuns(const CActBase * lpAct);      // whether an action runs this tick
void TickRateResetQueries();                    // between 60 Hz frames: the collision queries go, what was registered stays

// The pad is read every tick. An action that runs every tick sees the presses and releases of that tick; one that runs
// on the 60 Hz frames sees all of them since the last such frame, as if the pad had been read then alone.
void TickRateInputRead();                       // after readInput
BOOL TickRateEnter(const CActBase * lpAct);     // whether lpAct runs this tick; if so, the pad it sees, until
void TickRateLeave();                           // after its Exec
void TickRateInputFrameEnd();                   // after the actions of a 60 Hz frame
