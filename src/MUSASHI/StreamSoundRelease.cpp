/* JSRF Decompilation: MUSASHI/StreamSoundRelease.cpp
The object after CSoundBuffer: the order the compiler emits CSoundBuffer in ends there. Its
function is the Release of the stream sound CStreamSound (CStreamSound), which the class's
other functions follow.
*/

#include "fold_StreamSoundRelease.h"
#include "CSoundBuffer.hpp"
#include "CStreamSound.hpp"

// Dinkumware's _Ucopy, expanded in the first try of _Insert_n as the original (0x0016E580 is the
// out-of-line copy of the same member).
// Layout: stand-in (a made-up free copy of the library's member _Ucopy for one caller to expand)
inline SoundBlock * _Ucopy(SoundBlockVector * vector, PtrIt<SoundBlock> first, PtrIt<SoundBlock> last, SoundBlock * dest) {
	PtrCategory category;
	return _Uninit_copy(first, last, dest, vector, category);
}

// Address: 0x0016FCE0
// Status: matching
// Symbol: ?Release@CStreamSound@@UAGKXZ
// Slot 2 of the stream sound; CSoundBuffer's copy (CSoundBuffer) folds into it.
ULONG __stdcall CStreamSound::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}
