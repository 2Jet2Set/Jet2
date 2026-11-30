/* The action 0xE8 (vtable 0x001CB000, 0x50 bytes, Musashi): the effects of the game.
Its children are the systems of quads (CParticleSystem); every effect is named by the number of its system
(the "handle" CreateEffect returns), and a system can be linked to another one (linkedHandle) that
follows it. The tags and the mission call its members with the action found by its ID. */
#ifndef CEFFECTMANAGER_HPP
#define CEFFECTMANAGER_HPP

#include "../Event/Action.hpp"

struct ParticleParams;

struct CEffectManager : CActBase {
	int  effectFile;     // index of the effect file, found by Exec0Default
	BYTE pad_0x48[4];
	int  waitingForFile;     // 1 until Exec0Default has found the file
	CEffectManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int unused);
	virtual ~CEffectManager();
	virtual void Exec0Default();                       // 0x00060AC0
	virtual void Exec0Event();                         // inline, folded into 0x000AECC0
	virtual void Exec0FreezeCam();                     // the same body

	int  CreateEffect(int kind, D3DVECTOR * position, D3DVECTOR * normal);
	int  CreateEffectOn(eACTID id, int kind, D3DVECTOR * position, D3DVECTOR * normal);
	int  CreateEffectTurned(eACTID id, int kind, D3DVECTOR * position, int * angles);
	void SetDirection(int handle, D3DVECTOR * direction);
	void SetNormal(int handle, D3DVECTOR * direction);
	void StopEmission(int handle);
	void DeleteEffect(int handle);
	void DeleteGroup(int group);
	void DeleteChildren();
	void RestartEffect(int handle, int stopped);
	int  IsOver(int handle);
	void SetBlend(int handle, float factor);
	int  SystemSize(ParticleParams * settings);
	int  MakeQuadSystem(int kind, CActBase * parent, ParticleParams * settings, ParticleParams * endSettings, D3DVECTOR * position, D3DVECTOR * normal);
	int  MakeQuadSystemKind84(ParticleParams * settings, D3DVECTOR * position, D3DVECTOR * normal);
};

#endif
