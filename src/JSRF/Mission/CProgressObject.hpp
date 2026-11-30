/* JSRF Decompilation: JSRF/Mission/CProgressObject.hpp
Types of the object 0x000663E0-0x0006691D: CProgress (vtable 0x001CB0A8, 0xC0
bytes), the "now loading" screen: a looping animation drawn over the game
while data loads (Show/Hide), also shown while the disc is unreadable.

The class is in CProgress.hpp, which its callers include.
*/

#ifndef CPROGRESSOBJECT_HPP
#define CPROGRESSOBJECT_HPP

#include "../Event/Action.hpp"
#include "../Player/Motion.hpp"
#include "../Hud/Timer.hpp" // Timer, g_timer, ShowProblemWithDisc
#include "../../MUSASHI/MMatrix.hpp"

void pauseMusicVoiceStreams(BOOL paused);
BOOL StopSound(int handle);
UINT GetReadAttempts();

// What FileGet(eFILETYPE_PROGRESS, 0, 0, 0) returns: two sprites and the
// frame table (the frame count at +2)
struct ProgressFile {
	Progress * sprite0;  // 0x00
	Progress * sprite1;  // 0x04
	DWORD                unused_0x08;
	Motion *              frames;   // 0x0C
};

// Bits of CProgress::flags
#define PROGRESS_DISC_CHECK  0x01 // set after 15 seconds
#define PROGRESS_NO_DRAW     0x02 // Show(..., TRUE): no animation, only the fade
#define PROGRESS_PAUSED      0x04 // Show paused the music and made a sound
#define PROGRESS_UNCOVERED   0x08 // hidden while the uncovered pause is running

#include "CProgress.hpp"
extern CProgress * g_lpProgress;

#endif
