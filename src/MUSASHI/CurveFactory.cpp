// CompileFlags: /Ogityb1 /GF /Gy
// Layout: stand-in (built without /GX, unlike the rest of its component)
/* JSRF Decompilation: MUSASHI/CurveFactory.cpp
MUSASHI, 0x0015F1F0-0x0015F38F: what makes and frees the curve objects: the two creators the game
calls, the constructor of the cubic curve and both Release functions. See CManagerFactory.hpp.

Evidence for the edges. Below: the constructor of the cubic curve calls its base's constructor
0x0015F1C0 as a function it has not seen (CManagerFactory.cpp). Above: Release 0x0015F2A0 calls
0x0015F3C0, a call forward, so the object ends ahead of it; 0x0015F390 begins the methods of the
curves (LinearCurve.cpp).

The object is built without /GX. The constructors of the linear curve and of the cubic curve's
base are in another object, and with /GX each creator guards its `new` against a constructor that
throws, which the original does not.
*/

#include "CManagerFactory.hpp"

// Address: 0x0015F1F0
// Status: matching
// Makes a linear curve over a table of keys (points, stride, count) and hands out its interface.
HRESULT __stdcall MakeLinearCurve(void * points, UINT stride, UINT count, ICurve * * out) {
	CLinearCurve * curve = new CLinearCurve;
	if (curve != NULL) {
		HRESULT hr = curve->QueryInterface(&g_iidLinearCurve, (void * *)out);
		if (hr >= 0) {
			hr = curve->Initialize(points, stride, count);
			if (hr >= 0) {
				return 0;
			}
		}
		delete curve;
		*out = NULL;
		return hr;
	}
	*out = NULL;
	return E_OUTOFMEMORY;
}

// Address: 0x0015F280
// Status: matching
// Constructor of the cubic curve.
CCubicCurve::CCubicCurve() {
}

// Address: 0x0015F2A0
// Status: matching
// Release of the linear curve: the last reference counts the curve out and deletes it.
ULONG __stdcall CLinearCurve::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->DecrementCurveCount();
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x0015F2D0
// Status: matching
// Makes a cubic curve over a table of keys and hands out its interface.
HRESULT __stdcall MakeCubicCurve(void * points, UINT stride, UINT count, ICurve * * out) {
	CCubicCurve * curve = new CCubicCurve;
	if (curve != NULL) {
		HRESULT hr = curve->QueryInterface(&g_iidCubicCurve, (void * *)out);
		if (hr >= 0) {
			hr = curve->Initialize(points, stride, count);
			if (hr >= 0) {
				return 0;
			}
		}
		delete curve;
		*out = NULL;
		return hr;
	}
	*out = NULL;
	return E_OUTOFMEMORY;
}

// Address: 0x0015F360
// Status: matching
// Release of the cubic curve: the last reference lets go of the shared weights and deletes it.
ULONG __stdcall CCubicCurve::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->ReleaseWeights();
		delete this;
		count = 0;
	}
	return count;
}
