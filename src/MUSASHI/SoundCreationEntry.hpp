/* JSRF Decompilation: MUSASHI/SoundCreationEntry.hpp
The description of a sound object that the sound manager's slot 5 makes an object from (0x38 bytes, SoundSystemFactory);
which fields are valid is told by the flag bits. The game's sound system (CTrtSoundXbox, SoundBankPlay) hands the
manager a list of them per bank: a head (flags 0x2003) with the format of the bank, then one per sound (0x18503) and
one per copy of a sound (0x18007). */

#ifndef SOUNDCREATIONENTRY_HPP
#define SOUNDCREATIONENTRY_HPP

struct SoundCreationEntry {
	DWORD size;                      // 0x00 0x38
	DWORD flags;                     // 0x04
	DWORD bufferFlags;               // 0x08 (flag 0x1): 0x40110 or 0x40000 for a sound, 0x111 in the head
	DWORD group;                     // 0x0C group for the manager's slot 10 (flag 0x10000)
	UINT  index;                     // 0x10 index of the new object (or of the existing one, flag 0x20000)
	UINT  source;                    // 0x14 index of a sound object whose interface is used (flag 0x4)
	DWORD headFormat_MAYBE;          // 0x18 (flags 0x8, 0x2000): the format of the head
	DWORD name_MAYBE;                // 0x1C (flag 0x20) or a name (flag 0x10)
	DWORD soundFormat_MAYBE;         // 0x20 (flags 0x80, 0x100) or a name (flag 0x40): the format of a sound's record
	DWORD dataSize_MAYBE;            // 0x24 (flags 0x800 (a word), 0x400, 0x200): the size of a sound's data
	DWORD * algorithmGuid_MAYBE;     // 0x28 four words (flag 0x1000)
	DWORD unused_0x2C;                  // 0x2C
	DWORD playFlags_MAYBE;           // 0x30 (flag 0x8000): 1, or 3 when the sound loops
	DWORD playValue_MAYBE;           // 0x34 (flag 0x8000 with bit 0x10 of 0x30)
};

#endif
