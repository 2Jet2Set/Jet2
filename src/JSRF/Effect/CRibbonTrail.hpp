/* The ribbon trail effect actions MakeRibbon makes (vtable 0x001C4500, 0xC0 bytes, RibbonTrail) and the parameters they are made with. */
#ifndef CRIBBONTRAIL_HPP
#define CRIBBONTRAIL_HPP

#include "../Event/Action.hpp"

struct TrailEntry;
struct CVertexBuffer;

// Parameters of the ribbon, copied to the action at 0x44 (0x2C bytes)
struct TrailParam {
	D3DVECTOR position;     // 0x00
	float     width;        // 0x0C
	UINT      maxPoints;    // 0x10
	DWORD     colour;       // 0x14
	UINT      texKey;       // 0x18, key for getTexIndex
	float     alphaStart;   // 0x1C
	DWORD     acrossFirst_MAYBE;  // 0x20, second texture coordinate of the first side
	float     alphaEnd;     // 0x24
	DWORD     acrossSecond_MAYBE; // 0x28, second texture coordinate of the second side

	// Inline: the original reads the width through a float-returning accessor
	// (DrawEntry pushes it with fld / fstp)
	float getWidth() { return this->width; }
};

struct CRibbonTrail : CActBase {
	TrailParam   param;          // 0x44
	TrailEntry * live[8];        // 0x70, one per drawing action that is adding points
	TrailEntry * dying[8];       // 0x90, ribbons that fade out
	UINT             liveCount;      // 0xB0
	UINT             dyingCount;     // 0xB4
	CVertexBuffer * buffer;        // 0xB8
	BOOL             enabled;        // 0xBC

	CRibbonTrail(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, TrailParam * param);
	virtual ~CRibbonTrail();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	virtual void Exec0Event()                { this->Exec0Default(); }                // folded into 0x000AECC0
	virtual void DrawListEvent(unsigned phase) { this->DrawListDefault(phase); }      // folded into 0x000B3DE0
	virtual void Exec0FreezeCam()            { this->Exec0Default(); }                // folded into 0x000AECC0
	virtual void DrawListFreezeCam(unsigned phase) { this->DrawListDefault(phase); }  // folded into 0x000B3DE0

	void AddPoint();
	void AddPointInView();
	void DrawEntry(TrailEntry * entry);
	void RemoveDying(UINT index);
	void EndEntry(UINT index);
	void SetEnabled(BOOL enabled);
};

#endif
