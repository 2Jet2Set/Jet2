/* The rate the game logic runs at. The Xbox game counts everything in 60 Hz frames. The port steps g_tickRate times a
second (60, 120, 240 or 480) at the same game speed, each tick being g_tickStep of a frame.

An action only runs on the 60 Hz frames (g_tick60) unless its Exec0 starts with TICK_EVERY(this), which makes its
class run every tick. In an Exec, g_step is the part of a frame to do and g_frame says whether to do the
once-a-frame work. They are 1 and TRUE for a class that isn't converted, so code using them (base classes, helpers)
works for both kinds. Rules:

- All Execs of a converted class run every tick (Default, Event, FreezeCam, CoveredPause, UncoveredPause, 0 and 1).
  Each must be written for it or start with `if (!g_frame) return;`.
- Scale continuous motion by g_step: positions, angles, animation frames, float timers, fades. Speeds change by
  acceleration * g_step and move by speed * g_step.
- An approach (x += (target - x) * k) uses TickApproach(k).
- An integer step (whole angle units) uses TickWhole with a TickRest, which keeps the fraction without changing the
  class layout.
- Count and decide under `if (g_frame)`: integer counters and waits, cues, sounds, random numbers, spawning,
  deleting, state changes by a count. State changes by a position or contact may come on any tick. A float timer
  may use g_step if nothing tests it for an exact value.
- An object that isn't an action (a flock member, a part) runs with its driver's g_step. Convert the two together.
- The stage, objects and rails register for collision on the 60 Hz frames and stay in between.
  registerStageCollisions, registerStageGrindPath and registerObjectCollisions do nothing between frames, so
  calling them every tick is fine. MoveObjectCollision, PoseObject and TransformRail work on any tick.
- Queries and colliders (addQuery, addColliderSphereQuery, ...) last one tick. Add them and read their results
  every tick.
- A collider's offset (its move since the last setup, read by others as hit strength) is in 60 Hz frame units at
  every rate. TransformSphereCollider and TransformCylinderCollider divide it by g_colliderStep. Code that computes such a
  move itself divides by g_step.
- Between frames a converted class only meets other converted classes. It meets the rest on the 60 Hz frames.
- Tags, talk, points and regions are cleared and run on the 60 Hz frames. Register with them and read them under
  g_frame.
- Draws run every tick for every class. What a draw advances uses g_drawStep and g_draw60, never g_step. */
#pragma once

#include <xtl.h>

struct CActBase;

extern int g_tickRate;      // ticks a second
extern float g_tickStep;    // part of a 60 Hz frame per tick
extern BOOL g_tick60;       // this tick starts a 60 Hz frame and runs every action

extern BOOL g_draw60;       // first draw of this 60 Hz frame, when draws do their counting
extern float g_drawStep;    // 60 Hz frames since the last drawn tick

void TickRateDraw(BOOL drawn);                  // each tick, after its actions
extern float g_step;        // in an Exec: the part of a 60 Hz frame to do (1 if not converted)
extern BOOL g_frame;        // in an Exec: whether to do the once-a-frame work (TRUE if not converted)
#define TICK_EVERY(action) TickRateEvery(action)
void TickRateEvery(const CActBase * action);    // makes the action's class run every tick, and sets g_step and g_frame

extern float g_colliderStep; // g_tickStep in an action that runs every tick, else 1 (the player sets its own)

// The share an approach by k a frame covers in g_step of a frame
float TickApproach(float k);

// Whole units to turn in g_step of a frame, for a step of (int)perFrame a frame. *rest carries the fraction, or slow
// steps would never move.
int TickWhole(float * rest, float perFrame);

// A float kept between ticks for owner (an object's address) under a slot number, zero at first. For classes that
// can't take a new member.
float * TickRest(const void * owner, int slot);

void TickRateBegin();                           // at the start of each tick
void TickRateConvert(const void * vtable);      // makes a class run every tick
BOOL TickRateRuns(const CActBase * lpAct);
void TickRateQueryObjects();                    // the collision work of a tick between 60 Hz frames
void TickRateTraceHits();                       // JSRF_TRACE, after the collision work of a 60 Hz frame
void TickRateResetQueries();                    // between 60 Hz frames: drops the queries, keeps what's registered

// The pad is read every tick. Actions on the 60 Hz frames see all presses and releases since the last frame.
void TickRateInputRead();                       // after readInput
BOOL TickRateEnter(const CActBase * lpAct);     // whether lpAct runs this tick. If so, sets the pad state it sees.
void TickRateLeave();                           // after its Exec, restores the pad state
void TickRateInputFrameEnd();                   // after the actions of a 60 Hz frame
