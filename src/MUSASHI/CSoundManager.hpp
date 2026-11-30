/* JSRF Decompilation: MUSASHI/CSoundManager.hpp
The interface of MUSASHI's sound system (class 0x001E395C, interface 0x001E394C), as the game holds it in
g_soundCOM_MAYBE; SoundSystemFactory's CSoundSystem implements it. Slots 11 to 34 forward to a sound manager by index. */

#ifndef CSOUNDMANAGER_HPP
#define CSOUNDMANAGER_HPP

#include <xtl.h>

struct CSoundManager;
struct SoundParameters;

struct __declspec(novtable) ISoundSystem {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * out) = 0;   // QueryInterface
	virtual ULONG   __stdcall AddRef() = 0;
	virtual ULONG   __stdcall Release() = 0;                                  // Release
	virtual HRESULT __stdcall CreateDirectSound(DWORD window) = 0;
	virtual HRESULT __stdcall CreateManager(UINT index, void * setup, CSoundManager * * out) = 0;
	virtual HRESULT __stdcall GetManager(UINT index, CSoundManager * * out) = 0;
	virtual HRESULT __stdcall RemoveManager(int index) = 0;
	virtual HRESULT __stdcall UpdateManagers() = 0;
	virtual HRESULT __stdcall GetCaps(DSCAPS * caps) = 0;
	virtual HRESULT __stdcall GetSpeakerConfig(DWORD * config) = 0;
	virtual HRESULT __stdcall NotImplemented_MAYBE(DWORD value) = 0;
	virtual HRESULT __stdcall FillSoundParams(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall ApplySoundParams(UINT index, DWORD a, SoundParameters * b) = 0;
	virtual HRESULT __stdcall GetSoundState(UINT index, DWORD a, DWORD * b) = 0;
	virtual HRESULT __stdcall StartSound(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall StopSoundItem(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall SetSoundPosition(UINT index, DWORD a, DWORD b, DWORD c) = 0;
	virtual HRESULT __stdcall SetSoundVolumeRange(UINT index, DWORD a, DWORD b, DWORD c) = 0;
	virtual HRESULT __stdcall CreateSoundParts(UINT index, DWORD a) = 0;
	virtual HRESULT __stdcall ResetSound(UINT index, DWORD a) = 0;
	virtual HRESULT __stdcall SetSoundFormat(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall GetSoundFormat(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall ForwardNotImplemented_MAYBE(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall PauseSound(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall GetSoundPosition(UINT index, DWORD a, DWORD b, DWORD c) = 0;
	virtual HRESULT __stdcall ApplyGroupParams(UINT index, DWORD a, SoundParameters * b) = 0;
	virtual HRESULT __stdcall AddSoundBlock(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall AddSoundQueueEntry(UINT index, DWORD a, DWORD b, DWORD c) = 0;
	virtual HRESULT __stdcall StartSoundQueueEntry(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall GetSoundCurrentBlock(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall SetSoundCurrentBlock(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall SetSoundNotifyDescription(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall GetSoundNotifyDescription(UINT index, DWORD a, DWORD b) = 0;
	virtual HRESULT __stdcall GetSoundLength(UINT index, DWORD a, DWORD b, DWORD c) = 0;
	virtual HRESULT __stdcall CopySoundItem(UINT managerIndex, UINT itemIndex, UINT targetIndex) = 0;
};

#endif
