/* JSRF Decompilation: JSRF/CVoiceQueue.cpp
Object 0x001179F0-0x00117B9F: the mission manager child 0xE9: its constructor
(0x001179F0) and destructor (0x00117A30), then the player of its queue of positioned voice lines, the function that
adds a line, and its scalar deleting destructor.

Evidence for the edges. The constructor 0x001179F0 stores the vtable of the action and
0x00117A30 is its destructor, so the object starts before this range. The first function
here calls playSound (0x00119540), which the sound manager's object (TrtSoundXbox)
defines: a function of one object that calls a later-defined function of the same
object is emitted after it, so the two are different objects. 0x00117BA0 is the
constructor of the bank record WavInfo, the first function of that object.
*/

#include "CVoiceQueue.hpp"

// Address: 0x001179F0
// Status: matching
CVoiceQueue::CVoiceQueue(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
	memset(&this->reserved_MAYBE, 0, 0x20C);
}

// Address: 0x00117A30
// Status: matching
// Releases the voice lines listed in g_voiceLineSounds (ended by a negative id).
CVoiceQueue::~CVoiceQueue() {
	int id = g_voiceLineSounds[0].id;
	if (id >= 0) {
		BankSound * pair = g_voiceLineSounds;
		do {
			StopSoundOfBank(id, pair->index);
			pair++;
			id = pair->id;
		} while (id >= 0);
	}
}

// Address: 0x00117AB0
// Status: matching
// Plays the queued voice lines once the player camera exists.
void CVoiceQueue::Exec0Default() {
	CActBase * camera = g_lpActMan->GetAction(eACTID_PLAYERCAMERA_MIN);
	if (camera != NULL && this->played == 0) {
		for (UINT i = 0; i < this->count; i++) {
			BankSound * pair = &g_voiceLineSounds[this->lines[i].line];
			playSound(pair->id, pair->index, &this->lines[i].position);
		}
		this->played = 1;
	}
}

// Address: 0x00117B20
// Status: matching
// Adds a voice line and the place it is played at to the queue of the action 0xE9,
// and clears the played flag.
void __cdecl QueueVoiceLine(UINT line, D3DVECTOR * position) {
	CVoiceQueue * manager = (CVoiceQueue *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xE9);
	if (manager != NULL && manager->count < 32) {
		manager->played = 0;
		manager->lines[manager->count].line = line;
		manager->lines[manager->count].position = *position;
		manager->count++;
	}
}

// Address: 0x00117B80
// Status: matching
// CVoiceQueue::`scalar_deleting_destructor', generated with the vtable.


// Address: 0x002227A8
BankSound g_voiceLineSounds[5] = {
	{ 0x34, 0x20 },
	{ 0x34, 0x21 },
	{ 0x34, 0x22 },
	{ 0x34, 0x23 },
	{ 0xffffffff, 0xffffffff }
};
