/* JSRF Decompilation: JSRF/Player/PlayerEffects.hpp
Declarations for the actions CPlayer::CPlayer makes with the vtables
0x001CD290, 0x001CD2E0, 0x001CD320 and 0x001CD3A0, and the two classes the
last two make (0x001CD360 and 0x001CD3E0). PlayerHelpers.hpp includes this
file, because CPlayer::CPlayer creates them; their code lives in
PlayerEffects.cpp (0x000947F0 to 0x000973AF; the Exec1Default of CSkateRibbon
and CSkateRibbonAlt_MAYBE and the scalar deleting destructors from 0x000973B0 on lie in
the following units).
*/

#ifndef PLAYEREFFECTS_HPP
#define PLAYEREFFECTS_HPP

#include "../Event/Action.hpp"

// The player's effect action (vtable 0x001CD290, 0xEC bytes): keeps the effects
// of CEffectManager that follow the player running (grinding
// sparks, speed lines, boost and so on). Each effect has a handle from
// CEffectManager::CreateEffect (-1 while it has none) and a flag
// for whether it is shown at the moment.
struct CPlayerEffects : CActBase {
	int handles[21]; // 0x44
	int active[21];  // 0x98

	CPlayerEffects(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CPlayerEffects();

	virtual void Exec1Default(); // 0x00094AB0
	virtual void Exec1Event();   // 0x00096F60, one body with CWindEffect::Exec1Event (identical-code folding)
};

// The player's wind effect (vtable 0x001CD2E0, 0x54 bytes): one effect of
// CEffectManager, chosen by the player's state in Exec1Default
struct CWindEffect : CActBase {
	BOOL playing; // 0x44, whether handle is a running effect
	int  kind;    // 0x48, which effect handle is (1..24, 0 for none)
	int  variant; // 0x4C, 1 when the player's +0xE70 is set, else 0
	int  handle;  // 0x50

	CWindEffect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CWindEffect();

	virtual void Exec1Default(); // 0x00096070
	virtual void Exec1Event();   // 0x00096F60, folded with the body of CPlayerEffects::Exec1Event
};

// The ribbons of the player's skates (vtables 0x001CD320 and 0x001CD3A0, 0x1E9C
// bytes each, identical but for the vtable): per side a ring of samples with
// two edge points each and an alpha for both, drawn as a triangle strip from
// a vertex buffer. CFadingRibbon and CFadingRibbonAlt_MAYBE (0xF54 bytes) copy one side
// and fade it out.

#include "../../MUSASHI/CVertexBuffer.hpp"

// Two points across the ribbon at one sample (0x18 bytes)
struct RibbonSegment {
	D3DVECTOR a; // 0x00
	D3DVECTOR b; // 0x0C
};

// The vertex the buffer holds (0x18 bytes, two per sample)
struct RibbonVertex {
	D3DVECTOR position; // 0x00
	DWORD     colour;   // 0x0C, only alpha
	float     u;        // 0x10, the sample's index
	float     v;        // 0x14, 0 for the point a, 1 for the point b
};

struct CSkateRibbon : CActBase {
	D3DVECTOR      current[2][2];    // 0x44, per side the two points of the player now
	CVertexBuffer * buffers[2];       // 0x74, one per side
	RibbonSegment  segments[2][120]; // 0x7C
	int                alphas[2][120][2]; // 0x16FC, per sample the alpha of a and b
	UINT               counts[2];        // 0x1E7C, samples per side
	int                sideFlags_MAYBE[2];    // 0x1E84
	int                handles[2][2];    // 0x1E8C, effects of CEffectManager (-1 while none)

	CSkateRibbon(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CSkateRibbon();

	virtual void Exec1Default();                  // 0x000973D0
	virtual void DrawListDefault(unsigned phase); // 0x00096560
	virtual void Exec1Event();                    // 0x00096F60, folded
	virtual void DrawListEvent(unsigned phase);   // 0x000967B0, folded
};

// The fading copy of one side of an CSkateRibbon (vtable 0x001CD360)
struct CFadingRibbon : CActBase {
	RibbonSegment  segments[120];  // 0x44
	int                alphas[120][2]; // 0xB84
	UINT               count;          // 0xF44
	int                age;            // 0xF48, frames left, from 0x168
	int                fade;           // 0xF4C, 0x100 down to 0 in the last 60 frames
	CVertexBuffer * buffer;         // 0xF50

	CFadingRibbon(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CSkateRibbon * source, int side);
	virtual ~CFadingRibbon();

	virtual void Exec1Default();                  // 0x00096980, one body with CFadingRibbonAlt_MAYBE
	virtual void DrawListDefault(unsigned phase); // 0x00096F80, one body with CFadingRibbonAlt_MAYBE
	virtual void Exec1Event();                    // 0x00096F60, folded
	virtual void DrawListEvent(unsigned phase);   // 0x000967B0, folded
};

struct CSkateRibbonAlt_MAYBE : CActBase {
	D3DVECTOR      current[2][2];    // 0x44, per side the two points of the player now
	CVertexBuffer * buffers[2];       // 0x74, one per side
	RibbonSegment  segments[2][120]; // 0x7C
	int                alphas[2][120][2]; // 0x16FC, per sample the alpha of a and b
	UINT               counts[2];        // 0x1E7C, samples per side
	int                sideFlags_MAYBE[2];    // 0x1E84
	int                handles[2][2];    // 0x1E8C, effects of CEffectManager (-1 while none)

	CSkateRibbonAlt_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CSkateRibbonAlt_MAYBE();

	virtual void Exec1Default();                  // 0x00097870
	virtual void DrawListDefault(unsigned phase); // 0x00096B60
	virtual void Exec1Event();                    // 0x00096F60, folded
	virtual void DrawListEvent(unsigned phase);   // 0x000967B0, folded
};

// The fading copy of one side of an CSkateRibbonAlt_MAYBE (vtable 0x001CD3E0)
struct CFadingRibbonAlt_MAYBE : CActBase {
	RibbonSegment  segments[120];  // 0x44
	int                alphas[120][2]; // 0xB84
	UINT               count;          // 0xF44
	int                age;            // 0xF48
	int                fade;           // 0xF4C
	CVertexBuffer * buffer;         // 0xF50

	CFadingRibbonAlt_MAYBE(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, CSkateRibbonAlt_MAYBE * source, int side);
	virtual ~CFadingRibbonAlt_MAYBE();

	virtual void Exec1Default();                  // 0x00096980, one body with CFadingRibbon
	virtual void DrawListDefault(unsigned phase); // 0x00096F80, one body with CFadingRibbon
	virtual void Exec1Event();                    // 0x00096F60, folded
	virtual void DrawListEvent(unsigned phase);   // 0x000967B0, folded
};

// The effect action of a pickup taken (vtable 0x001CD420, 0x50 bytes): keeps
// one effect of CEffectManager on a point of the player
struct CPickupEffect : CActBase {
	int handle;   // 0x44, from CEffectManager::CreateEffect
	int point;    // 0x48, index in the player's +0xCE0
	int type;     // 0x4C, the effect type (0x12 also points it along the player's +0xDDC)

	CPickupEffect(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, int type, int point);
	virtual ~CPickupEffect();

	virtual void Exec0Default(); // 0x000972C0
	virtual void Exec0Event();   // 0x00097350
};

#endif
