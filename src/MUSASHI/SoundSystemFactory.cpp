// CompileFlags: /Ogityb2 /GF /GX /Gy
/* JSRF Decompilation: MUSASHI/SoundSystemFactory.cpp
MUSASHI, 0x00167E70-0x0016B71F: the class factory of the sound system of the library
(0x00167E70-0x00168128, see SoundSystemFactory.hpp) with its creation functions, the sound system
CSoundSystem (vtable 0x001E3A70, second vtable 0x001E3A5C at +4) with its vector of managers
(0x00168230-0x00169550) and the sound manager CSoundManager (vtable 0x001E3B00) with the
STL helpers that follow it.

The object runs from 0x00167E70 to 0x0016B71F. The functions from 0x0016B720 on belong to the sound object
class of the library and are not in this file.

The factory, the sound system and the manager are classes with virtual functions in slot order
(see the header): the compiler emits their vtables at 0x001E38E4,
0x001E3A70, 0x001E3A5C and 0x001E3B00; the scalar deleting destructors of the factory and the
manager (0x00167E70, 0x0016B5C0) are generated from the virtual destructors.

0x001699BB is the middle of a function: 0x001699B0 tests the initialized flag and falls into 0x001699BB, and
the failure path at 0x001699F5 is its other range. It is slot 14 (0x1E3B38) of the vtable
0x1E3B00.
Whole manager in vtable order: QueryInterface 0x00169D50 (slot 0), Release 0x00169550, init
0x00169DE0 (slot 3), slot 5 0x001695A0, slot 7 0x00169E90, slot 8 0x0016A5C0 and the wrappers
0x00169960 (slot 12) to 0x00169CF0.

The sound system is a class with two bases (see the header): the compiler emits its vtables
0x001E3A70 and 0x001E3A5C and the adjustor thunks 0x00168FF0-0x00169010, claimed by their
generated symbols. The comparisons of
interface ids (`sete dl` against `sete cl`) were solved by the conditional expression in
SameIID (ClassFactory.hpp).

Order. The destructor is the first function to store the vtable, so the scalar deleting destructor
comes out right behind it; the object is compiled with /Ob2, as /O2 gives, which expands the
destructor in it, and the destructor's own copy, which nothing calls, is left out by the linker.
The constructor is declared in the class and defined where the factory is made (SoundFactoryFunctions.cpp):
written in the class it would send the scalar deleting destructor behind CreateInstance.
*/

#include "fold_SoundSystemFactory.h"
#include "SoundSystemFactory.hpp"
#include "CStreamSound.hpp"
#include "CEventGroup.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// Address: 0x00167E70
// Status: matching
// The scalar deleting destructor, with this destructor expanded in it.
CSoundFactory::~CSoundFactory() {
}

// Address: 0x00167E90
// Status: matching
// IClassFactory::CreateInstance: the sound system for its own interface ids (IUnknown and
// 0x001E394C), nothing else.
HRESULT __stdcall CSoundFactory::CreateInstance(IUnknown * outer, const IID * riid, void * * out) {
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &g_iidSoundSystem)) {
		return NewSoundSystem(outer, (IUnknown * *)out);
	}
	*out = NULL;
	return E_NOINTERFACE;
}

// The names the factory's class goes by; no code reads them. Their strings lie ahead of the factory's vtable.
// Address: 0x0022EBB8
const char * g_soundFactoryNames[3] = { "MGameSound8", "MUSASHI.MGameSound8", "MUSASHI.MGameSound8.1" };
