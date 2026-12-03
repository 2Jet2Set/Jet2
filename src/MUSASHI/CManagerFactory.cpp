/* JSRF Decompilation: MUSASHI/CManagerFactory.cpp
MUSASHI, 0x0015F190-0x0015F1EF: the constructors of the linear curve CLinearCurve and of the base
of the cubic curve, CCubicCurveBase, each followed by the inline virtual functions its vtable brings
along. See CManagerFactory.hpp.
*/

#include "fold_CManagerFactory.h"
#include "CManagerFactory.hpp"

// Address: 0x0015F190
// Status: matching
// Constructor of the linear curve: the shared part first (no keys, no scale, no references),
// then the vtable pointer.
CLinearCurve::CLinearCurve() {
}

// Address: 0x0015F1B0
// Status: matching
// Symbol: ?AddRef@CLinearCurve@@UAGKXZ
// AddRef, an inline virtual of all three curve classes (one body in the image): this is the linear
// curve's, made when its constructor stores the vtable.

// Address: 0x0015F1C0
// Status: matching
// Constructor of the base of the cubic curve.
CCubicCurveBase::CCubicCurveBase() {
}

// Address: 0x0015F1E0
// Status: matching
// Slot 3 of the base of the cubic curve: initializing does nothing. It comes out with the other
// inline virtuals of that class behind its constructor; the rest fold into copies elsewhere.
