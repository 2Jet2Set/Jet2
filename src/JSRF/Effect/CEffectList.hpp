/* JSRF Decompilation: JSRF/Effect/CEffectList.hpp
Declarations for the action CEffectList (vtable 0x001CDD60, 0x4C bytes),
which holds the list of the elements that CreateEffectList makes from a table of
20-byte records and runs, draws and frees them. The constructor (0x000C3860)
and destructor (0x000C3970) are in CEffectList.cpp with the methods; the
range assigned for this file started at 0x000C39E0.
*/

#ifndef CEFFECTLIST_HPP
#define CEFFECTLIST_HPP

#include "../Event/Action.hpp"
#include "CScatterEffect_MAYBE.hpp" // CScatterEffect_MAYBE, CScatterEffectFx_MAYBE, CScatterEffectPlain_MAYBE
#include <xtl.h>
#include "../../MUSASHI/MMatrix.hpp"

// A record of the table that the constructor reads (0x14 bytes)
struct EffectRecordHead {
	BYTE kind;        // 0x00, 0xFF ends the table
	BYTE variant;    // 0x01, records from 0x28 on are skipped
	BYTE pad_0x02[0x12];
};

// The elements of the list of CEffectList are objects of the classes with the
// vtables 0x1CDC60, 0x1CDCB0 and 0x1CDCF8 (CScatterEffect_MAYBE); they share the base
// class CScatterEffect_MAYBE
typedef CScatterEffect_MAYBE EffectElement;

struct CEffectList : CActBase {
	EffectElement * first;               // 0x44
	DWORD             unused_0x48;

	CEffectList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, BYTE * table);   // 0x000C3860
	virtual ~CEffectList();                               // 0x000C3970
	virtual void Exec0Default();                           // 0x000C39E0
	virtual void Exec1Default();                           // 0x000C3A20
	virtual void DrawListDefault(unsigned phase);        // 0x000C3A60
	virtual void Exec0FreezeCam();                         // inline, folded into 0x000AECC0
	virtual void Exec1FreezeCam();                         // inline, folded into 0x000AEE80
	virtual void DrawListFreezeCam(unsigned phase);      // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase); // inline, folded into 0x000B3DE0
};

#endif
