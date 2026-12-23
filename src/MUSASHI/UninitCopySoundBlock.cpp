/* std::_Uninit_copy for the sound buffers' blocks (0x0016CFB0), missing outside Windows. Copies the blocks to dest
and returns the end of the copies. */

#include <new>
#include "CSoundBuffer.hpp"

SoundBlock * __cdecl _Uninit_copy(PtrIt<SoundBlock> first, PtrIt<SoundBlock> last, SoundBlock * dest, void * alloc, PtrCategory category) {
	for (SoundBlock * from = first.current; from != last.current; from++, dest++)
		new (dest) SoundBlock(*from);
	return dest;
}
