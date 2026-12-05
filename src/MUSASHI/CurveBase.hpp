/* JSRF Decompilation: MUSASHI/CurveBase.hpp
The interface of the curve objects (CManagerFactory.hpp) that MakeLinearCurve and MakeCubicCurve hand out: a table of keys,
segments of it and points on it. Both curve classes have its slots in this order. */

#ifndef CURVEBASE_HPP
#define CURVEBASE_HPP

#include <xtl.h>

struct D3DVECTOR4; // MMatrix.hpp

// The descriptor of the key table (this->keys of a curve object).
struct CurveKeys {
	float *  weights;    // 0x00 cubic curves only: 256 sets of four weights, 16 bytes each
	int      last;       // 0x04 index of the last key (the number of keys minus one)
	BYTE *   first;      // 0x08 the first key
	UINT     stride;     // 0x0C the distance between two keys (0x10)
	BYTE *   key0;       // 0x10 the keys of the current segment: the two ends for a linear
	BYTE *   key1;       // 0x14 curve (key0, key1), the four keys around it for a cubic one
	BYTE *   key2;       // 0x18
	BYTE *   key3;       // 0x1C
};

// What both kinds of curve objects share: the part of the object after the vtable pointer
// (+0x04-0x4F). Its constructor is inline; the constructors of the classes store the vtable
// pointer after it, as the original does.
struct CurveBase {
	// The key descriptor (CurveKeys, 0x20 bytes) is placed at a 32-byte boundary inside this buffer by InitKeys.
	BYTE       keyBuffer[0x40];
	CurveKeys * keys;      // 0x44
	float      scale;     // 0x48
	LONG       refCnt;    // 0x4C

	CurveBase() : keys(NULL), scale(0), refCnt(0) { }

	// The initializer of both kinds of curve objects (in SmoothNormals.cpp): sets up the key descriptor inside this
	// part for the table of keys.
	HRESULT __stdcall InitKeys(void * points, UINT stride, UINT count);   // 0x0015F0F0

	void SetKeys(void * points, UINT stride, UINT count) {
		this->keys->first = (BYTE *)points;
		this->keys->stride = stride;
		this->keys->last = count - 1;
	}
};

struct __declspec(novtable) ICurve {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) = 0;
	virtual ULONG   __stdcall AddRef() = 0;
	virtual ULONG   __stdcall Release() = 0;
	virtual HRESULT __stdcall Initialize(void * points, UINT stride, UINT count) = 0;   // takes the table of keys
	virtual UINT    __stdcall GetSegment() = 0;
	virtual void    __stdcall SelectSegment(int segment) = 0;                              // selects a segment
	virtual void    __stdcall ReplaceKeys(void * points, UINT stride, UINT count) = 0;
	virtual void    __stdcall InterpolateSegment(float * out, float t) = 0;                     // a point of the segment
	virtual void    __stdcall GetPoint(D3DVECTOR4 * out, float t) = 0;                 // a point of the whole curve

	ICurve() { }
};

// The creators: make a curve, ask it for its interface and give it the table of keys.
HRESULT __stdcall MakeLinearCurve(void * points, UINT stride, UINT count, ICurve * * out);   // 0x0015F1F0 linear
HRESULT __stdcall MakeCubicCurve(void * points, UINT stride, UINT count, ICurve * * out);   // 0x0015F2D0 cubic

#endif
