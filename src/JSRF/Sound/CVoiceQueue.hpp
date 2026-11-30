/* JSRF Decompilation: JSRF/Sound/CVoiceQueue.hpp
Types of the object that ends at 0x00117B9F: the queue of positioned voice lines of
the mission manager child 0xE9. The object starts at its constructor (0x001179F0), followed by the
destructor (0x00117A30).

CVoiceQueue::Exec0Default and the scalar deleting destructor (0x00117B80) are
called with ecx = the action, so they are members.
*/

#ifndef CVOICEQUEUE_HPP
#define CVOICEQUEUE_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "TrtSoundXbox.hpp"
#include <xtl.h>

// A pair of a bank id and a sound id: the voice lines
struct BankSound {
	UINT id;
	UINT index;
};
extern BankSound g_voiceLineSounds[];
BOOL StopSoundOfBank(UINT id, UINT index);

int __cdecl playSound(UINT bank, UINT soundID_MAYBE, D3DVECTOR * position);

// One queued voice line: its index in g_voiceLineSounds and the place it is played at
struct VoiceLine {
	UINT      line;
	D3DVECTOR position;
};

struct CVoiceQueue : CActBase {
	UINT          reserved_MAYBE;
	UINT          played;      // 0x48, the queue has been played
	UINT          count;       // 0x4C, entries used (at most 32)
	VoiceLine lines[32];   // 0x50

	CVoiceQueue(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);   // 0x001179F0
	virtual ~CVoiceQueue();   // 0x00117A30
	virtual void Exec0Default();   // 0x00117AB0
};

void __cdecl QueueVoiceLine(UINT line, D3DVECTOR * position);

#endif
