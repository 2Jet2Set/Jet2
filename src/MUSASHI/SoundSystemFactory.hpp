/* JSRF Decompilation: MUSASHI/SoundSystemFactory.hpp
Declarations for SoundSystemFactory.cpp (MUSASHI, 0x00167E70-0x0016B71F): the class factory and
the sound system of the library. CSoundSystem (vtable 0x001E3A70, second vtable 0x001E3A5C at +4) owns a vector of
sound managers, and creates them (slot 4) and forwards its slots to them; the manager
CSoundManager (vtable 0x001E3B00, 36 slots) of a DirectSound is the second half of the file.

The objects are COM style: the methods are __stdcall members (the object is the first
stack argument). The factory, the sound system (two bases, two vtables) and the manager are
classes with virtual functions in slot order, so the compiler emits their vtables and the
adjustor thunks of the sound system's second vtable.
The manager: +0x0C holds the IDirectSound it was initialized with (0 before). +0x10 is a vector of the
sound objects; most methods take the index of one of them (slot 7 hands it out with a
reference) and forward the call to its vtable, or, for the index -1, to every object but the
first. +0x20 is a vector of groups, each a vector of sound objects (slot 0x68 steps through
one group).
*/

#ifndef SOUNDSYSTEMFACTORY_HPP
#define SOUNDSYSTEMFACTORY_HPP

#include <string.h>
#include "ClassFactory.hpp"
#include <xtl.h>

struct CSoundManager;
struct SoundObject;
struct SoundParameters;
struct SoundSetup;

// The vtable of the sound objects (only the slots called here are typed).
// Layout: stand-in (a hand-made vtable of the sound objects, cast over CSoundBuffer and CStreamSound where their interface class belongs)
struct SoundObjectVtbl {
	HRESULT (__stdcall * QueryInterface)(SoundObject * self, const IID * riid, void * * ppvObject);
	ULONG   (__stdcall * AddRef)(SoundObject * self);                 // 0x04
	ULONG   (__stdcall * Release)(SoundObject * self);                // 0x08
	HRESULT (__stdcall * InitFromDesc)(SoundObject * self, void * record);   // 0x0C initializes from a creation record
	void *  unused_0x10;
	HRESULT (__stdcall * MakeCopy)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * FillParams)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * ApplyParams)(SoundObject * self, SoundParameters * params);
	HRESULT (__stdcall * UpdatePlayback)(SoundObject * self);
	HRESULT (__stdcall * GetStateFlags)(SoundObject * self, DWORD * a);
	HRESULT (__stdcall * StartPlaying)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * StopPlayback)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * SetPosition)(SoundObject * self, DWORD a, DWORD b);
	HRESULT (__stdcall * SetVolumeRange)(SoundObject * self, DWORD a, DWORD b);
	HRESULT (__stdcall * CreateParts)(SoundObject * self);
	HRESULT (__stdcall * Reset)(SoundObject * self);
	HRESULT (__stdcall * SetFormat)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * GetFormat)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * NotImplemented_MAYBE)(SoundObject * self, DWORD a);   // 0x48 the stub of the sound objects (E_NOTIMPL, CSoundBuffer slot 18)
	HRESULT (__stdcall * SetPaused)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * GetPosition)(SoundObject * self, DWORD a, DWORD b);
	HRESULT (__stdcall * AddBlock)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * AddQueueEntry)(SoundObject * self, DWORD a, DWORD b);
	HRESULT (__stdcall * StartQueueEntry)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * GetCurrentBlock)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * SetCurrentBlock)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * SetNotifyDescription)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * GetNotifyDescription)(SoundObject * self, DWORD a);
	HRESULT (__stdcall * GetLength)(SoundObject * self, DWORD a, DWORD b);
};
struct SoundObject {
	const SoundObjectVtbl * vtbl;
};

// The description InitSounds is initialized with: its size (0xC), the number of entries and
// the entries (0x38 bytes each).
extern const IID g_soundManagerIid;

struct SoundSetup {
	DWORD size;
	UINT  count;
	// Layout: stand-in (the entries are bytes walked by a numbered size where SoundCreationEntry belongs)
	BYTE * entries;
};

// The sound manager (vtable 0x001E3B00, 36 slots). The class has virtual functions in slot order,
// so the compiler emits the vtable as data with its relocations (verified at 0x001E3B00). The two
// Dinkumware vectors of the manager are instances local to this object: the vector of sound
// objects (+0x10, 4 byte elements) and the vector of groups (+0x20, 16 byte elements, each a
// vector of sound objects). Their helpers are the code between the manager's slots.
#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The shared copy of a range of pointers (std::copy), and the thiscall adapters of the
// uninitialized copy of the previous object's vectors.
DWORD * __cdecl CopyPointers(DWORD * from, DWORD * to, DWORD * dest);

struct CSoundBuffer;
// Layout: stand-in (the vector holds both kinds of sound object typed as CSoundBuffer, so every use casts its items)
typedef std::vector<CSoundBuffer *> SoundObjectVector;
typedef std::vector<SoundObjectVector> SoundGroupList;

// The description of a sound object handed to the manager's slot 5
#include "SoundCreationEntry.hpp"

// The creation record the manager builds from it for the sound object's slot 3 (0x23C bytes):
// SoundDesc of CSoundBuffer.hpp (which the sound objects keep), written out here with the
// fields this object fills.
// It is 8 byte aligned on the stack (and esp, -8).
struct SoundCreationRecord {
	DWORD size;             // 0x00 0x23C
	DWORD flags;            // 0x04
	LPDIRECTSOUND directSound; // 0x08
	DWORD bufferFlags;         // 0x0C
	union {
		struct {
			DWORD formatOrSource_MAYBE;     // 0x10
			DWORD valueOrSize_MAYBE;     // 0x14
			DWORD soundFormat_MAYBE;     // 0x18
			WORD  sizeWord_MAYBE;     // 0x1C
		};
		char name[0x104];       // 0x10
	};
	char name2[0x104];      // 0x114
	DWORD regionLength;        // 0x218
	DWORD region[4];     // 0x21C
	DWORD streamFormat_MAYBE;        // 0x22C
	DWORD unused_0x230;        // 0x230
	DWORD loopMode;        // 0x234
	DWORD loopStart_MAYBE;        // 0x238
};

struct CSoundManager {
	// IUnknown
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);      // 0x00169D50 QueryInterface
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // shared body 0x00177FE0
	virtual ULONG __stdcall Release();                                           // 0x00169550 Release
	virtual HRESULT __stdcall InitSounds(LPDIRECTSOUND directSound, SoundSetup * setup);   // slot 3
	virtual HRESULT __stdcall UpdatePlayback();                                         // slot 4
	virtual HRESULT __stdcall CreateSound(SoundCreationEntry * desc);                     // slot 5
	virtual HRESULT __stdcall EnterSound(UINT index, IUnknown * sound);             // slot 6: enters a sound object
	virtual HRESULT __stdcall GetSound(UINT index, SoundObject * * out);        // slot 7
	virtual HRESULT __stdcall RemoveSound(SoundObject * item);                     // slot 8
	virtual HRESULT __stdcall MakeCopy(SoundObject * item, DWORD out);      // slot 9
	virtual HRESULT __stdcall AddSoundToGroup(UINT group, IUnknown * sound);             // slot 10: enters a sound object into a group
	virtual HRESULT __stdcall RemoveSoundFromGroups(IUnknown * sound);                         // slot 11: removes it from the groups
	virtual HRESULT __stdcall FillParams(DWORD index, DWORD params);               // slot 12
	virtual HRESULT __stdcall ApplyParams(int index, SoundParameters * params);                 // slot 13
	virtual HRESULT __stdcall GetStateFlags(DWORD index, DWORD * flags);               // slot 14
	virtual HRESULT __stdcall StartPlaying(int index, DWORD flags);                 // slot 15
	virtual HRESULT __stdcall StopPlayback(int index, DWORD flags);                 // slot 16
	virtual HRESULT __stdcall SetPosition(int index, DWORD ms, DWORD origin);  // slot 17
	virtual HRESULT __stdcall SetVolumeRange(int index, DWORD minVolume, DWORD maxVolume);  // slot 18
	virtual HRESULT __stdcall CreateParts(int index);                                // slot 19
	virtual HRESULT __stdcall Reset(int index);                                // slot 20
	virtual HRESULT __stdcall SetFormat(int index, DWORD format);                 // slot 21
	virtual HRESULT __stdcall GetFormat(DWORD index, DWORD format);               // slot 22
	virtual HRESULT __stdcall CallNotImplemented_MAYBE(int index, DWORD value);                 // slot 23
	virtual HRESULT __stdcall SetPaused(int index, DWORD paused);                 // slot 24
	virtual HRESULT __stdcall GetPosition(DWORD index, DWORD position, DWORD flags);   // slot 25
	virtual HRESULT __stdcall ApplyParamsToGroup(UINT group, SoundParameters * params);                // slot 26
	virtual HRESULT __stdcall AddBlock(DWORD index, DWORD desc);               // slot 27
	virtual HRESULT __stdcall AddQueueEntry(DWORD index, DWORD offset, DWORD flags);   // slot 28
	virtual HRESULT __stdcall StartQueueEntry(DWORD index, DWORD entry);               // slot 29
	virtual HRESULT __stdcall GetCurrentBlock(DWORD index, DWORD block);               // slot 30
	virtual HRESULT __stdcall SetCurrentBlock(DWORD index, DWORD block);               // slot 31
	virtual HRESULT __stdcall SetNotifyDescription(DWORD index, DWORD description);               // slot 32
	virtual HRESULT __stdcall GetNotifyDescription(DWORD index, DWORD description);               // slot 33
	virtual HRESULT __stdcall GetLength(DWORD index, DWORD length, DWORD flags);   // slot 34
	virtual ~CSoundManager();                                                          // slot 35: 0x0016B180 with the scalar deleting destructor 0x0016B5C0

	CSoundManager(IUnknown * outer);                                                   // 0x0016B100

	IUnknown * outer;                 // 0x04 the aggregating object it was created from
	ULONG refCnt;                     // 0x08
	LPDIRECTSOUND directSound;        // 0x0C
	SoundObjectVector sounds;           // 0x10
	SoundGroupList groups;       // 0x20
};

extern const IID g_iidSoundDirectSound;
extern const IID g_iidSoundSystem;
extern const IID g_clsidSoundSystem;
extern const IID g_directSound8;

HRESULT __stdcall NewSoundSystem(IUnknown * outer, IUnknown * * out);
HRESULT __stdcall GetSoundClassObject(const IID * clsid, const IID * riid, void * * out);
HRESULT __stdcall CreateSoundObject(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out);
HRESULT __stdcall CreateSoundSystem(DWORD window, IUnknown * * out, IUnknown * outer);
extern LONG g_factoryLockCount;     // the number of locks of the class factory
extern LONG g_libraryObjectCount;     // the number of the library's objects alive (each object counts itself)

void * __cdecl operator new[](size_t);
void __cdecl operator delete[](void *);

struct CSoundSystem;

// The factory of the sound system (vtable 0x001E38E4: QueryInterface 0x00179350, AddRef
// 0x00177FE0, Release 0x001664D0, CreateInstance 0x00167E90, LockServer 0x00167FA0, scalar
// deleting destructor 0x00167E70). Virtual functions in slot order, so the compiler emits the
// vtable as data with its relocations. QueryInterface and AddRef are shared library bodies
// (QueryInterface only declared); Release is the one body of
// every class factory (0x001664D0, claimed in CInputClassFactory.cpp), defined here inline as the
// same code. The scalar deleting destructor is generated (the destructor has nothing to do).
struct CSoundFactory {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00179350, not defined here
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG __stdcall Release() {
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall CreateInstance(IUnknown * outer, const IID * riid, void * * out);   // 0x00167E90 CreateInstance
	virtual HRESULT __stdcall LockServer(BOOL lock);                              // 0x00167FA0 LockServer
	virtual ~CSoundFactory();                                                        // 0x00167E70 scalar deleting destructor

	CSoundFactory();

	DWORD reserved_MAYBE;   // 0x04, zero, never read
	ULONG refCnt;         // 0x08
};

// The vector of the sound managers of CSoundSystem (Dinkumware's std::vector with an empty
// allocator at +0); this instance has its own _Xlen, _Insert_n and resize in this object.
typedef std::vector<CSoundManager *> SoundManagerVector;

// The file object OpenStream opens.
struct StreamFile;
// Layout: stand-in (a hand-made vtable of the stream objects with padded slots, cast over a real class where its interface belongs)
struct StreamFileVtbl {
	void * pad_0x00[2];
	ULONG (__stdcall * Release)(StreamFile * self);   // 0x08
	void * unused_0x0C;
	HRESULT (__stdcall * Read)(StreamFile * self, void * buffer, DWORD size, DWORD a, DWORD b);   // 0x10 read
	void * pad_0x14[2];
	HRESULT (__stdcall * GetSize)(StreamFile * self, DWORD * size);   // 0x1C size (64 bit: low, high)
};
struct StreamFile {
	const StreamFileVtbl * vtbl;
};
extern "C" HRESULT __stdcall OpenStream(DWORD a, DWORD b, const char * path, DWORD d, DWORD e, StreamFile * * file, DWORD g);
int __stdcall LoadEffectsImage(DWORD * soundCOM_MAYBE, char * fpath, UINT * location);

// The sound system is a COM style class with two bases, both pure interfaces without data: the
// interface of 36 slots (vtable 0x001E3A70, the primary base at +0) and a second interface of
// four slots (vtable 0x001E3A5C at +4) that hands out the IDirectSound. The class overrides the
// IUnknown slots of both, so the compiler makes the adjustor thunks of the second vtable
// (0x00168FF0 AddRef, 0x00169000 Release, 0x00169010 QueryInterface) and stores both vtables in
// the constructor and the destructor. The IUnknown slots carry the names of the
// class's bodies (QueryInterface 0x00168310, Release 0x00168230) so that one function
// overrides the slot in both interfaces; AddRef is the shared library body 0x00174C20,
// defined in the class as the same code (as CMemoryStream of CMemoryStream does).
#include "CSoundManager.hpp"

#include "ISoundDirectSound.hpp"

// The two IUnknown slots of both interfaces and the outer object, which its constructor stores
// ahead of the class's vtables. It has no vtable of its own; the count the two slots work on is
// the class's. Its adjustor thunks are a group apart from the class's (CSoundSystem.cpp).
struct __declspec(novtable) CSoundSystemBase : public ISoundSystem, public ISoundDirectSound {
	virtual ULONG   __stdcall AddRef();                                             // shared body 0x00174C20
	virtual ULONG   __stdcall Release();                                       // 0x00168230 slot 2 Release

	CSoundSystemBase(IUnknown * outer);

	IUnknown * outer;                 // 0x08 the object it was created from (AddRef'ed)
};

struct CSoundSystem : public CSoundSystemBase {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * out);         // 0x00168310 slot 0
	virtual HRESULT __stdcall CreateDirectSound(DWORD window);                          // 0x00168480 slot 3
	virtual HRESULT __stdcall CreateManager(UINT index, void * setup, CSoundManager * * out);    // 0x00169460 slot 4
	virtual HRESULT __stdcall GetManager(UINT index, CSoundManager * * out);       // 0x00168AF0 slot 5
	virtual HRESULT __stdcall RemoveManager(int index);                              // 0x00168EC0 slot 6
	virtual HRESULT __stdcall UpdateManagers();                                       // 0x00168550 slot 7
	virtual HRESULT __stdcall GetCaps(DSCAPS * caps);                          // 0x00168500 slot 8
	virtual HRESULT __stdcall GetSpeakerConfig(DWORD * config);                         // 0x001684E0 slot 9
	// slot 10: E_NOTIMPL, the body 0x001504B0 of MGameGL.cpp (folded), written here as the same code
	virtual HRESULT __stdcall NotImplemented_MAYBE(DWORD value) { return 0x80004001; }
	virtual HRESULT __stdcall FillSoundParams(UINT index, DWORD a, DWORD b);   // 0x001685B0 forwards to slot 0x30
	virtual HRESULT __stdcall ApplySoundParams(UINT index, DWORD a, SoundParameters * b);   // 0x00168610 forwards to slot 0x34
	virtual HRESULT __stdcall GetSoundState(UINT index, DWORD a, DWORD * b);   // 0x00168670 forwards to slot 0x38
	virtual HRESULT __stdcall StartSound(UINT index, DWORD a, DWORD b);   // 0x001686D0 forwards to slot 0x3C
	virtual HRESULT __stdcall StopSoundItem(UINT index, DWORD a, DWORD b);   // 0x00168730 forwards to slot 0x40
	virtual HRESULT __stdcall SetSoundPosition(UINT index, DWORD a, DWORD b, DWORD c);   // 0x00168790 forwards to slot 0x44
	virtual HRESULT __stdcall SetSoundVolumeRange(UINT index, DWORD a, DWORD b, DWORD c);   // 0x00168850 forwards to slot 0x48
	virtual HRESULT __stdcall CreateSoundParts(UINT index, DWORD a);   // 0x001688B0 forwards to slot 0x4C
	virtual HRESULT __stdcall ResetSound(UINT index, DWORD a);   // 0x00168910 forwards to slot 0x50
	virtual HRESULT __stdcall SetSoundFormat(UINT index, DWORD a, DWORD b);   // 0x00168970 forwards to slot 0x54
	virtual HRESULT __stdcall GetSoundFormat(UINT index, DWORD a, DWORD b);   // 0x001689D0 forwards to slot 0x58
	virtual HRESULT __stdcall ForwardNotImplemented_MAYBE(UINT index, DWORD a, DWORD b);   // 0x00168A30 forwards to slot 0x5C
	virtual HRESULT __stdcall PauseSound(UINT index, DWORD a, DWORD b);   // 0x00168A90 forwards to slot 0x60
	virtual HRESULT __stdcall GetSoundPosition(UINT index, DWORD a, DWORD b, DWORD c);   // 0x001687F0 slot 24, forwards to slot 0x64
	virtual HRESULT __stdcall ApplyGroupParams(UINT index, DWORD a, SoundParameters * b);   // 0x00168B60 forwards to slot 0x68
	virtual HRESULT __stdcall AddSoundBlock(UINT index, DWORD a, DWORD b);   // 0x00168BC0 forwards to slot 0x6C
	virtual HRESULT __stdcall AddSoundQueueEntry(UINT index, DWORD a, DWORD b, DWORD c);   // 0x00168C20 forwards to slot 0x70
	virtual HRESULT __stdcall StartSoundQueueEntry(UINT index, DWORD a, DWORD b);   // 0x00168C80 forwards to slot 0x74
	virtual HRESULT __stdcall GetSoundCurrentBlock(UINT index, DWORD a, DWORD b);   // 0x00168CE0 forwards to slot 0x78
	virtual HRESULT __stdcall SetSoundCurrentBlock(UINT index, DWORD a, DWORD b);   // 0x00168D40 forwards to slot 0x7C
	virtual HRESULT __stdcall SetSoundNotifyDescription(UINT index, DWORD a, DWORD b);   // 0x00168DA0 forwards to slot 0x80
	virtual HRESULT __stdcall GetSoundNotifyDescription(UINT index, DWORD a, DWORD b);   // 0x00168E00 forwards to slot 0x84
	virtual HRESULT __stdcall GetSoundLength(UINT index, DWORD a, DWORD b, DWORD c);   // 0x00168E60 forwards to slot 0x88
	virtual HRESULT __stdcall CopySoundItem(UINT managerIndex, UINT itemIndex, UINT targetIndex);   // 0x00168260 slot 34
	virtual ~CSoundSystem();                                                // 0x00168F60, slot 35: scalar deleting destructor 0x001690A0

	CSoundSystem(IUnknown * outer);                                         // 0x001693E0

	ULONG refCnt;                     // 0x0C
	DWORD window;                     // 0x10 the window of the cooperative level
	LPDIRECTSOUND directSound;        // 0x14
	DWORD audioFlags;                 // 0x18 XGetAudioFlags
	SoundManagerVector managers;       // 0x1C
};

#endif
