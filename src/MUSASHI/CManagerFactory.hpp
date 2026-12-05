/* JSRF Decompilation: MUSASHI/CManagerFactory.hpp
Declarations for CManagerFactory.cpp (MUSASHI, 0x0015F190-0x0016007F): the curve objects, the class
factory and the entry point of the input wrapper, and the first methods of the
manager CInputManager.

The curve objects (made by MakeLinearCurve and MakeCubicCurve)
interpolate a table of 16 byte keys. Both kinds keep, at +0x44, a descriptor of the
table (CurveKeys: key count, first key, stride and the keys around the current segment) and, at
+0x48, the factor that turns a parameter in 0..1 into a position along the segments. The first
kind (vtable 0x001E1798) interpolates linearly between two keys; the second (vtable 0x001E17E0,
base 0x001E17BC) between four keys with a table of 256 sets of four weights (the cubic through
the points at -1, 0, 1 and 2, built once and shared by all the objects, g_cubicWeights).
Smilebit wrote the key access in SSE assembly; those routines take the descriptor in ecx and a
destination in edx (__fastcall) and are __asm blocks, as in CollisionPlane.
*/

#ifndef CMANAGERFACTORY_HPP
#define CMANAGERFACTORY_HPP

#include "Controller.hpp"
#include <xtl.h>

#include "CurveBase.hpp"

extern int   g_linearCurveCount;     // the number of curve objects made by slot 3 of the linear curve

// ---- the linear curve (vtable 0x001E1798) ----
// The classes have virtual functions in slot order, so the compiler emits their vtables with the
// constructors. AddRef (0x0015F1B0) is one body in all three vtables, slot 6 (0x0015F450)
// too: inline virtuals, folded in the image.

struct CLinearCurve : ICurve, CurveBase {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015F580 slot 0
	virtual ULONG   __stdcall AddRef() { return ++refCnt; }                           // 0x0015F1B0 slot 1
	virtual ULONG   __stdcall Release();                                               // 0x0015F2A0 slot 2
	virtual HRESULT __stdcall Initialize(void * points, UINT stride, UINT count);   // 0x0015F390 slot 3
	virtual UINT    __stdcall GetSegment();                                          // 0x0015F480 slot 4
	virtual void    __stdcall SelectSegment(int segment);                               // 0x0015F4A0 slot 5
	virtual void    __stdcall ReplaceKeys(void * points, UINT stride, UINT count);   // 0x0015F450 slot 6
	virtual void    __stdcall InterpolateSegment(float * out, float t);                      // 0x0015F4C0 slot 7
	virtual void    __stdcall GetPoint(D3DVECTOR4 * out, float t);                   // 0x0015F4E0 slot 8

	CLinearCurve();                                                                    // 0x0015F190
	void __stdcall DecrementCurveCount();                                                     // 0x0015F3C0 (called by Release)
};

// ---- the cubic curve (vtable 0x001E17E0, base 0x001E17BC) ----
// The base is a class of its own with stubs: QueryInterface refuses (0x00157F00), Release
// (0x0014D080) and slot 8 (0x00157F30) do nothing, slot 3 (0x0015F1E0) returns 0; they are bodies
// shared with other classes. This class's own QueryInterface, AddRef and Release are inline in
// the class.

struct CCubicCurveBase : ICurve, CurveBase {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) { return 0x8000FFFF; }   // 0x00157F00 slot 0
	virtual ULONG   __stdcall AddRef() { return ++refCnt; }                           // 0x0015F1B0 slot 1
	virtual ULONG   __stdcall Release() { return 0; }                                 // 0x0014D080 slot 2
	virtual HRESULT __stdcall Initialize(void * points, UINT stride, UINT count) { return 0; }   // 0x0015F1E0 slot 3
	virtual UINT    __stdcall GetSegment();                                          // 0x0015F5E0 slot 4
	virtual void    __stdcall SelectSegment(int segment);                               // 0x0015F730 slot 5
	virtual void    __stdcall ReplaceKeys(void * points, UINT stride, UINT count) { SetKeys(points, stride, count); }   // 0x0015F450 slot 6
	virtual void    __stdcall InterpolateSegment(float * out, float t);                      // 0x0015F750 slot 7
	virtual void    __stdcall GetPoint(D3DVECTOR4 * out, float t) { }                // 0x00157F30 slot 8

	CCubicCurveBase();                                                                    // 0x0015F1C0
};

struct CCubicCurve : CCubicCurveBase {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015F800 slot 0
	virtual ULONG   __stdcall Release();                                               // 0x0015F360 slot 2
	virtual HRESULT __stdcall Initialize(void * points, UINT stride, UINT count);   // 0x0015F860 slot 3
	virtual void    __stdcall GetPoint(D3DVECTOR4 * out, float t);                   // 0x0015F770 slot 8

	CCubicCurve();                                                                    // 0x0015F280
	void    __stdcall ReleaseWeights();                                                  // 0x0015F9A0 (called by Release)
};

// The key access routines (SSE, in the descriptor's registers).
void __fastcall SetCurrentSegment(CurveKeys * keys, int segment);                    // 0x0015F3D0
void __fastcall InterpolateLinear(CurveKeys * keys, float * out, float t);           // 0x0015F3F0
void __fastcall CopyVector16(float * out, CurveKeys * keys);                    // 0x0015F600
void __fastcall CopyLastKey(float * out, CurveKeys * keys);                    // 0x0015F610
void __fastcall SetCubicSegment(CurveKeys * keys, int segment);                    // 0x0015F630
void __fastcall InterpolateCubic(CurveKeys * keys, float * out, float t);           // 0x0015F6B0

// Truncation of a float (MMath)
int __cdecl tint(float x);                                                     // 0x0014C6A0

// The initializer shared by both kinds of curve objects (in CDrawBuffer.cpp).

extern int   g_cubicCurveCount;     // the number of cubic curve objects (they share the weights)
extern float * g_cubicWeights;   // the weights of the cubic curves
extern float g_weightScratch;     // scratch float of the weight computation
extern LONG  g_inputLockCount;     // locks of the server (LockServer)
extern const IID g_iidLinearCurve; // the interface id of CLinearCurve
extern const IID g_iidCubicCurve; // the interface id of CCubicCurve

// The creation of the lower input interface (the XDK's DirectInput8Create shaped function).
HRESULT __stdcall CreateInputWrapperManager(DWORD instance, DWORD version, const IID * riid, void * * out, IUnknown * outer);   // 0x00166760

// ---- the class factory (vtable 0x001E185C) ----

extern const IID IID_IInputManager;     // the interface id of the manager
extern const IID CLSID_CInputManager;     // the class id of the manager
extern const IID IID_IDirectInput8;     // the interface id that the lower input library creates

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The class has virtual functions in slot order, so the compiler emits the vtable 0x001E185C as
// data with its relocations. QueryInterface (0x00179350) and AddRef (0x00177FE0) are shared
// library bodies (QueryInterface is only declared);
// Release is the one body of every class factory (0x001664D0, claimed in CInputClassFactory.cpp),
// defined here inline as the same code. The scalar deleting destructor 0x0015FA60 is generated
// with the vtable (the destructor has nothing to do).
struct CManagerFactory {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);           // 0x00179350, not defined here
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG __stdcall Release() {
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall CreateInstance(IUnknown * outer, const IID * riid, void * * ppv);  // 0x0015FA80 slot 3
	virtual HRESULT __stdcall LockServer(BOOL lock);                                         // 0x0015FB90 slot 4
	virtual ~CManagerFactory();                                                            // slot 5: 0x0015FA60

	CManagerFactory();

	DWORD outer;          // 0x04, as in the other class factories
	ULONG refCnt;       // 0x08
};

HRESULT __stdcall MakeManager(IUnknown * outer, CInputManager * * out);                      // 0x0015FAF0
HRESULT __stdcall GetClassObject(const IID * clsid, const IID * riid, void * * ppv);                  // 0x0015FBC0
HRESULT __stdcall CreateClassInstance(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * ppv);   // 0x0015FC40

// 0 selects the counting callback, -1 removes the callback (LinearCurve)
void __stdcall setVBlankCallback(D3DVBLANKCALLBACK callback);

#endif
