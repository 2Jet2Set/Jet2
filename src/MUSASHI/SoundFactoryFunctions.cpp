/* JSRF Decompilation: MUSASHI/SoundFactoryFunctions.cpp
MUSASHI, 0x00167E70-0x0016B71F: the class factory of the sound system of the library
(0x00167E70-0x00168128, see SoundSystemFactory.hpp) with its creation functions, the sound system
CSoundSystem (vtable 0x001E3A70, second vtable 0x001E3A5C at +4) with its vector of managers
(0x00168230-0x00169550) and the sound manager CSoundManager (vtable 0x001E3B00) with the
STL helpers that follow it.

Evidence for the edges. The object starts at 0x00167E70, the scalar deleting destructor of the
class factory whose vtable 0x001E38E4 holds (QueryInterface 0x00179350, AddRef 0x00177FE0 and
Release 0x001664D0 are shared library bodies, the last one folded with the input wrapper's
factory), CreateInstance 0x00167E90, LockServer 0x00167FA0 and that destructor, with the
helper 0x00167F00 that constructs the sound system. Below it is the Controller of the input
wrapper (CGamepad.cpp), which ends with its own constructor 0x00167D60 and scalar
deleting destructor 0x00167E20, the last function of a vtable that lists nothing after it: the
Controller vtable 0x001E3828 ends at 0x001E38A8 and the strings "MUSASHI.GameSound8.1" of this
object follow at 0x001E38AC, then the factory vtable 0x001E38E4, the interface ids
0x001E38FC-0x001E395C and the vtables 0x001E3A5C, 0x001E3A70 and 0x001E3B00 without a gap.
The earlier reading that the object continues below 0x00167E70 into the part
0x00166630-0x00167E6B does not hold: that part is three objects of the input wrapper (the
class factory and entry points 0x001664D0-0x001667CC with vtable 0x001E20A0, the manager
0x001667D0-0x00166C9F with vtable 0x001E21A0, the Controller 0x00166CA0-0x00167E6B with vtable
0x001E3828); the factories of both components have the same shape and the same function order
(scalar deleting destructor, CreateInstance, helper, LockServer, then the three entry
points). The helper 0x00167F00 calls the constructor 0x001693E0 above it: a forward call, so a
further object edge lies in 0x00167F00-0x001693E0, probably at 0x00168230 where the sound
system's own functions begin (the entry points and the effects image loader 0x00168130 come
before it); the two parts are kept in this unit until that is settled. It ends at 0x0016A6FA:
the tail 0x0016A540-0x0016A6FA are Dinkumware helpers of the manager's vectors, and the object
continues to 0x0016B71F (merged from unit_0016A730.cpp): the constructor 0x0016B100 stores the
vtable 0x001E3B00, whose 36 slots are 0x00169D50..0x0016B6D0 and the scalar deleting destructor
0x0016B5C0 (the compiler emits a vtable in the object of the constructor, so the constructor and
all slots belong together), and the vector instances there (_Xlen 0x0016A680, _Insert_n
0x0016A790 for the sound objects, 0x0016B2D0 for the groups) continue the STL helpers that start
at 0x0016A540. From 0x0016B720 on the functions use another class (fields +0x24C, +0x250, +0x254,
+0x284 of a 0x290 byte object, calls through its own vtable at +0x1C, +0x28, +0x2C, +0x5C): the
sound object class of the library, not written here.

The factory, the sound system and the manager are classes with virtual functions in slot order
(see the header): the compiler emits their vtables, which match.py verifies at 0x001E38E4,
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
*/

#include "SoundSystemFactory.hpp"
#include "CStreamSound.hpp"
#include "CEventGroup.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The factory's constructor, defined where the factory is made (SoundSystemFactory.cpp has why).
inline CSoundFactory::CSoundFactory() : reserved_MAYBE(0), refCnt(1) {
}

// Address: 0x00167F00
// Status: matching
// Constructs the sound system (0x2C bytes) for the outer object.
HRESULT __stdcall NewSoundSystem(IUnknown * outer, IUnknown * * out) {
	if (out != NULL) {
		CSoundSystem * system = new CSoundSystem(outer);
		if (system != NULL) {
			*out = (IUnknown *)system;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}

// Address: 0x00167FA0
// Status: matching
// IClassFactory::LockServer: counts the locks (g_factoryLockCount).
HRESULT __stdcall CSoundFactory::LockServer(BOOL lock) {
	if (lock) {
		_InterlockedIncrement(&g_factoryLockCount);
	} else {
		_InterlockedDecrement(&g_factoryLockCount);
	}
	return S_OK;
}

// Address: 0x00167FD0
// Status: matching
// Hands out the class factory of the sound system for its class id (DllGetClassObject).
HRESULT __stdcall GetSoundClassObject(const IID * clsid, const IID * riid, void * * out) {
	if (SameIID(clsid, &g_clsidSoundSystem)) {
		CSoundFactory * factory = new CSoundFactory;
		if (factory != NULL) {
			HRESULT hr = factory->QueryInterface(riid, out);
			factory->Release();
			return hr;
		}
		return E_OUTOFMEMORY;
	}
	return CLASS_E_CLASSNOTAVAILABLE;
}

// Address: 0x00168050
// Status: matching
// CoCreateInstance for the sound system: gets the factory, creates the object (its reference
// lives in the dead stack slot of the class id argument) and asks it for the interface.
HRESULT __stdcall CreateSoundObject(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out) {
	IClassFactory * factory;
	HRESULT hr = GetSoundClassObject(clsid, &IID_IClassFactory, (void * *)&factory);
	if (hr >= 0) {
		IUnknown * object;
		hr = factory->CreateInstance(outer, *riid, (void * *)&object);
		if (hr >= 0) {
			hr = object->QueryInterface(*riid, out);
			if (object != NULL) {
				object->Release();
				object = NULL;
			}
		}
		if (factory != NULL) {
			factory->Release();
		}
	}
	return hr;
}

// Address: 0x001E38FC
const IID g_directSound8 = { 0xc50a7e93, 0xf395, 0x4834, { 0x9e, 0xf6, 0x7f, 0xa9, 0x9d, 0xe5, 9, 0x66 } };

// Address: 0x001E390C
const IID IID_CPositionNotifier = { 0x588211c7, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E391C
const IID g_iidSoundDirectSound = { 0x588211c6, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E392C
const IID g_soundManagerIid = { 0x588211c3, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E393C
const IID IID_SoundObject = { 0x588211c2, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E394C
const IID g_iidSoundSystem = { 0x588211c1, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E395C
const IID g_clsidSoundSystem = { 0x588211c0, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// The PCM formats of the sound system, each its own constant (18 bytes, the next one four-aligned behind it): 44.1, 22.05 and
// 11.025 kHz, stereo and mono, 16 and 8 bits. The game gives the second to its sound manager.
// Address: 0x001E396C
extern const WAVEFORMATEX g_pcmStereo44100_16 = { 1, 2, 44100, 176400, 4, 16, 0 };

// Address: 0x001E3980
extern const WAVEFORMATEX g_pcmStereo22050_16 = { 1, 2, 22050, 88200, 4, 16, 0 };

// Address: 0x001E3994
extern const WAVEFORMATEX g_pcmStereo11025_16 = { 1, 2, 11025, 44100, 4, 16, 0 };

// Address: 0x001E39A8
extern const WAVEFORMATEX g_pcmStereo44100_8 = { 1, 2, 44100, 88200, 2, 8, 0 };

// Address: 0x001E39BC
extern const WAVEFORMATEX g_pcmStereo22050_8 = { 1, 2, 22050, 44100, 2, 8, 0 };

// Address: 0x001E39D0
extern const WAVEFORMATEX g_pcmStereo11025_8 = { 1, 2, 11025, 22050, 2, 8, 0 };

// Address: 0x001E39E4
extern const WAVEFORMATEX g_pcmMono44100_16 = { 1, 1, 44100, 88200, 2, 16, 0 };

// Address: 0x001E39F8
extern const WAVEFORMATEX g_pcmMono22050_16 = { 1, 1, 22050, 44100, 2, 16, 0 };

// Address: 0x001E3A0C
extern const WAVEFORMATEX g_pcmMono11025_16 = { 1, 1, 11025, 22050, 2, 16, 0 };

// Address: 0x001E3A20
extern const WAVEFORMATEX g_pcmMono44100_8 = { 1, 1, 44100, 44100, 1, 8, 0 };

// Address: 0x001E3A34
extern const WAVEFORMATEX g_pcmMono22050_8 = { 1, 1, 22050, 22050, 1, 8, 0 };

// Address: 0x001E3A48
extern const WAVEFORMATEX g_pcmMono11025_8 = { 1, 1, 11025, 11025, 1, 8, 0 };

// Address: 0x00265194
LONG g_factoryLockCount = 0;

