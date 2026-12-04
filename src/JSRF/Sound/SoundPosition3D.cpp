/* JSRF Decompilation: JSRF/Sound/SoundPosition3D.cpp
The object after TrtSoundXbox: the order the compiler emits TrtSoundXbox in ends there.
*/

#include "TrtSoundXbox.hpp"

// Address: 0x001189D0
// Status: matching
// Gives the 3D position to the sound `index` of the bank `id`. The last argument is not read.
void CTrtSoundXbox::SetPosition3D(UINT id, UINT index, D3DVECTOR * position, int bank) {
	DS3DBufferData buffer;
	memset(&buffer, 0, sizeof(buffer));
	buffer.dwSize = sizeof(buffer);
	buffer.vPosition.x = position->x;
	buffer.vPosition.y = position->y;
	buffer.vPosition.z = position->z;
	SoundParameters settings;
	memset(&settings, 0, sizeof(settings));
	settings.block3D = &buffer;
	settings.size = sizeof(settings);
	settings.flags = 8;
	g_soundCOM_MAYBE->ApplySoundParams(id, index + 1, &settings);
}

// Address: 0x00118A60
// Status: matching
// Quality: stand-in (the camera's position read at the raw offset 0x44)
// Starts the 3D position of the sound of a handle: the given position, or the player camera's
// (the origin without one). A sound farther than ten times its range from the listener is
// stopped instead.
BOOL CTrtSoundXbox::StartPosition3D(int handle, D3DVECTOR * position) {
	if (handle < 0) {
		return FALSE;
	}
	UINT id = handle >> 16 & 0xFFFF;
	UINT index = handle & 0xFFFF;
	int bank = this->FindWavInfo(id);
	if (bank < 0) {
		return FALSE;
	}
	WavInfo * wav = this->wavInfoArrs[bank];
	D3DVECTOR place;
	if (position != NULL) {
		if ((wav->flags & 1) == 0) {
			float range = wav->entries[index].range * 10.0f;
			if (range * range < vDistSquared(&this->listener, position)) {
				this->StopBankSound(id, index);
				return FALSE;
			}
		}
		place.x = position->x;
		place.y = position->y;
		place.z = position->z;
	} else {
		CActBase * camera = g_lpActMan->GetAction(eACTID_PLAYERCAMERA_MIN);
		if (camera != NULL) {
			place = *(D3DVECTOR *)((BYTE *)camera + 0x44);
		} else {
			memset(&place, 0, sizeof(place));
		}
	}
	this->SetPosition3D(id, index, &place, bank);
	return TRUE;
}
