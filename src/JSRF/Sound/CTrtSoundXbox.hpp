/* The sound manager CTrtSoundXbox (action id 4, vtable 0x001D7B20, TrtSoundXbox) and the bank record
WavInfo it keeps, as far as the methods of their object use them. */
#ifndef CTRTSOUNDXBOX_HPP
#define CTRTSOUNDXBOX_HPP

#include "../Event/Action.hpp"
#include <xtl.h>

struct SoundBankRecord;

// DS3DLISTENER of the XDK (0x40 bytes)
// Layout: stand-in (a copy of the DS3DLISTENER that dsound.h declares)
struct DS3DListenerData {
	DWORD     dwSize;
	D3DVECTOR vPosition;
	D3DVECTOR vVelocity;
	D3DVECTOR vOrientFront;
	D3DVECTOR vOrientTop;
	float     flDistanceFactor;
	float     flRolloffFactor;
	float     flDopplerFactor;
};

// The bank record of a sound file (0x3C bytes), made by AddWavInfo for each id
struct WavInfo {
	UINT             id;          // 0x00
	UINT             count;       // 0x04, sounds of the file (dword 1 of the file)
	UINT             copies;      // 0x08, voices made of each sound
	UINT             flags;       // 0x0C, bit 0: every sound is streamed
	UINT             fading_MAYBE;                // 0 in every bank (nothing sets it): FadeVolumes skips the bank
	UINT *           dataSizes;    // 0x14, count dwords: dword 2 of each sound record
	BYTE * *         formats;    // 0x18, count pointers: the format of each sound record
	DWORD *          playModes_MAYBE;    // 0x1C, count dwords: entries[i].playMode_MAYBE
	int *            loopStarts;    // 0x20, count dwords: start of the loop in milliseconds at 22050 Hz
	int *            loopEnds;    // 0x24, the end of it
	float *          volume;      // 0x28, count floats, 1.0 at the start
	float *          target;      // 0x2C, count floats, 1.0 at the start
	float *          step;        // 0x30, count floats, 0
	int *            fadeEnds;    // 0x34, count dwords, 0
	SoundBankRecord * entries;     // 0x38

	WavInfo(UINT id, void * fileBuf, UINT copies);
	~WavInfo();                   // 0x00117E10
};

// The sound manager (action id 4, 0x431C bytes)
struct CTrtSoundXbox : CActBase {
	UINT              reserved_MAYBE;
	UINT              effectsLocReverb;                // 0
	UINT              effectsLocCrosstalk;                // 1
	IUnknown *        voices[400];             // 0x50, by bank id
	BYTE              pad_0x690[0x69C - 0x690];
	UINT              execCount;               // 0x69C
	DSCAPS            caps;     // 0x6A0, what the sound system reports (slot 8)
	UINT              enabled_MAYBE;               // 1, set by the constructor only
	BYTE              pad_0x6B4[0x3EB4 - 0x6B4];
	UINT              menuOpen;              // set by SetMenuOpen
	float             volume;                  // 0x3EB8, sound effect volume of the save data
	D3DVECTOR         listener;                // 0x3EBC, the position of listener3D at the end of the last update
	DS3DListenerData  listener3D;              // 0x3EC8, made from the camera by SetListenerFromCamera or SetListenerFromEvent
	BYTE              pad_0x3F08[0x3F14 - 0x3F08];
	int               echo_MAYBE;              // 0x3F14, -1, 0 or 1 (the sewers)
	UINT              wavInfoArrCount;         // 0x3F18
	WavInfo *         wavInfoArrs[256];        // 0x3F1C

	CTrtSoundXbox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CTrtSoundXbox();
	void Exec0Default();
	void Exec0Event();
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	// The position of the record of the bank `id` in wavInfoArrs, or -1 (inlined by the callers)
	inline int FindWavInfo(UINT id) {
		for (UINT i = 0; i < this->wavInfoArrCount; i++) {
			if (this->wavInfoArrs[i]->id == id) {
				return i;
			}
		}
		return -1;
	}

	BOOL IsBankSoundPlaying(UINT id, UINT index);
	BOOL StopBankSound(UINT id, UINT index);
	void SetListenerFromCamera();
	void SetListenerFromEvent();
	void SwitchReverb();
	UINT FindFreeCopy(UINT id, UINT index);
	void FadeVolumes();
	void UpdateDevice();
	BOOL ReleaseWavInfo(UINT id, int copy);
	void SetPosition3D(UINT id, UINT index, D3DVECTOR * position, int bank);
	BOOL StartPosition3D(int handle, D3DVECTOR * position);
	void DescribeBank(int bank);
	UINT StartSoundCopy(UINT id, UINT index, int copy, D3DVECTOR * position, int bank);
	int  PlaySound(UINT id, UINT soundID_MAYBE, D3DVECTOR * position);
	UINT AddWavInfo(UINT id, void * fileBuf);
};

#endif
