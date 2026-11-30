/* JSRF Decompilation: MUSASHI/ISoundDirectSound.hpp
The second interface of MUSASHI's sound system (SoundSystemFactory); the game asks for it (interface id 0x001E391C) to get
the IDirectSound the system made. */

#ifndef ISOUNDDIRECTSOUND_HPP
#define ISOUNDDIRECTSOUND_HPP

#include <xtl.h>

// The second interface (vtable 0x001E3A5C at +4). Its slot 3 (0x00168400) is its own body: it
// sees the object from +4 and reaches the fields of the sound system through a cast.
struct __declspec(novtable) ISoundDirectSound {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * out) = 0;   // 0x00169010 thunk
	virtual ULONG   __stdcall AddRef() = 0;                                        // 0x00168FF0 thunk
	virtual ULONG   __stdcall Release() = 0;                                  // 0x00169000 thunk
	virtual HRESULT __stdcall QueryDirectSound(const IID * riid, void * * out);       // slot 3: the IDirectSound
};

#endif
