/* JSRF Decompilation: JSRF/Sound/CSoundSources.cpp
Object 0x001174D0-0x001179EF: CSoundSources, the mission manager's child 0xEA. It keeps the sound
sources of the stage, sorts them by their distance to the camera and plays the sound of the
nearest one with a volume that falls between its two distances; the Event pass stops the sound.
The child 0xE9 starts at its constructor 0x001179F0 (CVoiceQueue.cpp).
*/

#include <string.h>
#include "MusicAndVoiceLines.hpp"

// Address: 0x001174D0
// Status: matching
// Quality: stand-in (the size cleared is the number 0x3CC, a sizeof of the members)
CSoundSources::CSoundSources(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) : CActBase(lpParent, ActID, ActFlag) {
	memset(&this->reserved_MAYBE, 0, 0x3CC);
	this->playingId = -1;
}

// Address: 0x00117510
// Status: matching
CSoundSources::~CSoundSources() {
	StopEffectStream();
}

// Address: 0x00117820
// Status: matching
// Quality: stand-in (a second counter always equal to i indexes the arrays, and the camera is read through a cast to CDrawBase)
// Measures the distance of every source to the camera and sorts the numbers by it;
// returns 0 when there is no camera. The arrays are indexed by the running count n (equal to i), which
// gives the original induction pointer (order, with distances at -0x78) and store order.
int CSoundSources::SortSourcesByDistance() {
	CActBase * camera = g_lpActMan->GetAction(eACTID_PLAYERCAMERA_MIN);
	if (camera == NULL) {
		return 0;
	}
	UINT n = 0;
	for (UINT i = 0; i < this->count; i++) {
		float distance = vDist(&this->sources[i].position, (D3DVECTOR *)((CDrawBase *)camera)->cameraPosition);
		this->distances[n] = distance;
		this->order[n] = i;
		n++;
	}
	if (n > 1) {
		this->QuickSortDistances(0, 0, n - 1);
	}
	return 1;
}

// Address: 0x001178B0
// Status: matching
// Quality: stand-in (gotos from the two menu loops into the block of the sort test, for one copy of the stop)
// Plays the sound of the nearest source while the camera is near it: full volume up to its
// near distance, falling to silence at its far distance. Stops it when a mission menu
// (the actions 0x11E6-0x1207) exists or no source is near.
void CSoundSources::Exec0Default() {
	CActBase * camera = g_lpActMan->GetAction(eACTID_PLAYERCAMERA_MIN);
	if (camera != NULL && this->count != 0) {
		eACTID id = eACTID_MISSIONWINDOWITEM_MAYBE_MIN;
		do {
			if (g_lpActMan->GetAction(id) != NULL) {
				goto stop;
			}
			id = (eACTID)(id + 1);
		} while ((UINT)id <= 0x11F6);
		id = eACTID_UNKNOWN_0x11F7_MIN;
		do {
			if (g_lpActMan->GetAction(id) != NULL) {
				goto stop;
			}
			id = (eACTID)(id + 1);
		} while ((UINT)id <= 0x1207);
		if (this->SortSourcesByDistance()) {
			float distance = this->distances[0];
			SoundSource * source = &this->sources[this->order[0]];
			float volume;
			if (distance <= source->nearDistance) {
				volume = 1.0f;
			} else if (distance >= source->farDistance) {
				volume = 0.0f;
			} else {
				float t = 1.0f - (source->farDistance - distance) / (source->farDistance - source->nearDistance);
				volume = 1.0f - t * t;
			}
			volume = volume * 0.8f;
			SetEffectVolume(volume);
			if (volume > 0.0f) {
				PlayStreamEffect(source->soundId);
				this->playingId = source->soundId;
				return;
			}
stop:
			StopEffectStream();
			this->playingId = -1;
		}
	}
}

// Address: 0x00117560
// Status: matching
// Adds a sound source (at most 30): the sound of table entry `entry`, a place, and the distances.
void CSoundSources::AddSource(int entry, D3DVECTOR * place, float nearDistance, float farDistance) {
	if (this->count < 30) {
		this->sources[this->count].soundId = g_sourceSounds[entry].soundId;
		D3DVECTOR * position = &this->sources[this->count].position;
		position->x = place->x;
		position->y = place->y;
		position->z = place->z;
		this->sources[this->count].nearDistance = nearDistance;
		this->sources[this->count].farDistance = farDistance;
		this->count++;
	}
}

// Address: 0x001175E0
// Status: matching
// Quicksort of the distances (and with them the source numbers in order) from lo to hi;
// ascending, or descending when the first argument is not zero. Both halves are recursive
// calls; VC7 turns the second one into the jump back to the top.
void CSoundSources::QuickSortDistances(int descending, int lo, int hi) {
	float pivot = (this->distances[lo] + this->distances[hi]) * 0.5f;
	int i = lo;
	int j = hi;
	if (lo < hi) {
		do {
			if (descending == 0) {
				while (this->distances[i] < pivot) {
					i++;
				}
				while (this->distances[j] > pivot) {
					j--;
				}
			} else {
				while (this->distances[i] > pivot) {
					i++;
				}
				while (this->distances[j] < pivot) {
					j--;
				}
			}
			if (i >= j) {
				break;
			}
			float distance = this->distances[i];
			UINT number = this->order[i];
			this->distances[i] = this->distances[j];
			this->order[i] = this->order[j];
			this->distances[j] = distance;
			this->order[j] = number;
			i++;
			j--;
			if (i == j) {
				j++;
			}
		} while (i < j);
	}
	if (lo < i - 1) {
		this->QuickSortDistances(descending, lo, i - 1);
	}
	if (hi > j + 1) {
		this->QuickSortDistances(descending, j + 1, hi);
	}
}

// Address: 0x00117750
// Status: matching
void CSoundSources::Exec0Event() {
	StopEffectStream();
	this->playingId = -1;
}

// Address: 0x00117770
// Status: matching
// Adds a sound source to the child 0xEA; the distances are given in tenths.
void AddSoundSource(int entry, D3DVECTOR * place, float nearDistance, float farDistance) {
	CSoundSources * child = (CSoundSources *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xEA);
	if (child != NULL) {
		child->AddSource(entry, place, nearDistance * 10.0f, farDistance * 10.0f);
	}
}

// Address: 0x001177C0
// Status: matching
// Forgets all sound sources of the child 0xEA and stops its sound.
void ClearSoundSources() {
	CSoundSources * child = (CSoundSources *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0xEA);
	if (child != NULL) {
		StopEffectStream();
		child->count = 0;
		memset(child->sources, 0, sizeof child->sources);
		child->playingId = -1;
	}
}

// Address: 0x00117800
// Status: matching
// CSoundSources::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x002226E8
SourceSound g_sourceSounds[16] = {
	{ 0, 300.0f, 1000.0f },
	{ 1, 300.0f, 1000.0f },
	{ 2, 300.0f, 1000.0f },
	{ 3, 300.0f, 1000.0f },
	{ 4, 300.0f, 1000.0f },
	{ 5, 300.0f, 1000.0f },
	{ 6, 300.0f, 1000.0f },
	{ 7, 300.0f, 1000.0f },
	{ 8, 300.0f, 1000.0f },
	{ 9, 300.0f, 1000.0f },
	{ 0xa, 300.0f, 1000.0f },
	{ 0xb, 300.0f, 1000.0f },
	{ 0xc, 300.0f, 1000.0f },
	{ 0xd, 300.0f, 1000.0f },
	{ 0xe, 300.0f, 1000.0f },
	{ 0xf, 300.0f, 1000.0f }
};
