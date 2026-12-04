// CompileFlags: /O1giy /Gz /Gy
/* XAPI rect.c: the RECT functions of xapilib's rect.obj.  The 4134 build has no parameter
   validation (RIP_ON_NOT_TRUE_WITH_MESSAGE is empty in retail).  Only SetRect and CopyRect are
   in the image; the others are unused and dropped by /OPT:REF, but they took part in the
   linker's sort of identical functions, so they are defined here, in the member's order.
   rect.c. */
#include "fold_rect.h"
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef struct tagRECT
{
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
} RECT, *LPRECT;

typedef struct tagPOINT
{
    LONG x;
    LONG y;
} POINT, *LPPOINT;

#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
extern int __cdecl memcmp(const void *, const void *, unsigned int);
extern void *__cdecl memset(void *, int, unsigned int);
#pragma intrinsic(memcmp, memset)
#define RtlEqualMemory(a, b, n) (memcmp((a), (b), (n)) == 0)
#define RtlZeroMemory(p, n) memset((p), 0, (n))

BOOL APIENTRY SetRectEmpty(LPRECT prc);

// Address: 0x00182B81
// Symbol: _SetRect@20
// Status: matching
BOOL APIENTRY SetRect(
    LPRECT prc,
    int left,
    int top,
    int right,
    int bottom)
{
    prc->left = left;
    prc->top = top;
    prc->right = right;
    prc->bottom = bottom;
    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY IsRectEmpty(
    CONST RECT *prc)
{
    return ((prc->left >= prc->right) || (prc->top >= prc->bottom));
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY PtInRect(
    CONST RECT *prc,
    POINT  pt)
{
    return ((pt.x >= prc->left) && (pt.x < prc->right) &&
            (pt.y >= prc->top)  && (pt.y < prc->bottom));
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY OffsetRect(
    LPRECT prc,
    int cx,
    int cy)
{
    prc->left   += cx;
    prc->right  += cx;
    prc->bottom += cy;
    prc->top    += cy;
    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY InflateRect(
    LPRECT prc,
    int cx,
    int cy)
{
    prc->left   -= cx;
    prc->right  += cx;
    prc->top    -= cy;
    prc->bottom += cy;
    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY EqualRect(
    CONST RECT *prc1,
    CONST RECT *prc2)
{
    return RtlEqualMemory(prc1, prc2, sizeof(RECT));
}

// Address: 0x00182BA5
// Symbol: _CopyRect@8
// Status: matching
BOOL APIENTRY CopyRect(
    LPRECT prcDst,
    CONST RECT *prcSrc)
{
    *prcDst = *prcSrc;
    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY SetRectEmpty(
    LPRECT prc)
{
    RtlZeroMemory(prc, sizeof(RECT));
    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY IntersectRect(
    LPRECT prcDst,
    CONST RECT *prcSrc1,
    CONST RECT *prcSrc2)
{
    prcDst->left  = max(prcSrc1->left, prcSrc2->left);
    prcDst->right = min(prcSrc1->right, prcSrc2->right);

    if (prcDst->left < prcDst->right) {

        prcDst->top = max(prcSrc1->top, prcSrc2->top);
        prcDst->bottom = min(prcSrc1->bottom, prcSrc2->bottom);

        if (prcDst->top < prcDst->bottom) {
            return TRUE;
        }
    }

    SetRectEmpty(prcDst);

    return FALSE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY UnionRect(
    LPRECT prcDst,
    CONST RECT *prcSrc1,
    CONST RECT *prcSrc2)
{
    BOOL frc1Empty, frc2Empty;

    frc1Empty = ((prcSrc1->left >= prcSrc1->right) ||
            (prcSrc1->top >= prcSrc1->bottom));

    frc2Empty = ((prcSrc2->left >= prcSrc2->right) ||
            (prcSrc2->top >= prcSrc2->bottom));

    if (frc1Empty && frc2Empty) {
        SetRectEmpty(prcDst);
        return FALSE;
    }

    if (frc1Empty) {
        *prcDst = *prcSrc2;
        return TRUE;
    }

    if (frc2Empty) {
        *prcDst = *prcSrc1;
        return TRUE;
    }

    prcDst->left   = min(prcSrc1->left,   prcSrc2->left);
    prcDst->top    = min(prcSrc1->top,    prcSrc2->top);
    prcDst->right  = max(prcSrc1->right,  prcSrc2->right);
    prcDst->bottom = max(prcSrc1->bottom, prcSrc2->bottom);

    return TRUE;
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's rect.obj).
BOOL APIENTRY SubtractRect(
    LPRECT prcDst,
    CONST RECT *prcSrc1,
    CONST RECT *prcSrc2)
{
    int cSidesOut;
    BOOL fIntersect;
    RECT rcInt;

    fIntersect = IntersectRect(&rcInt, prcSrc1, prcSrc2);

    *prcDst = *prcSrc1;

    if (fIntersect) {
        cSidesOut = 0;
        if (rcInt.left   <= prcSrc1->left)
            cSidesOut++;
        if (rcInt.top    <= prcSrc1->top)
            cSidesOut++;
        if (rcInt.right  >= prcSrc1->right)
            cSidesOut++;
        if (rcInt.bottom >= prcSrc1->bottom)
            cSidesOut++;

        if (cSidesOut == 4) {
             SetRectEmpty(prcDst);
             return FALSE;
        }

        if (cSidesOut == 3) {
            if (rcInt.left > prcSrc1->left)
                prcDst->right = rcInt.left;

            else if (rcInt.right < prcSrc1->right)
                prcDst->left = rcInt.right;

            else if (rcInt.top > prcSrc1->top)
                prcDst->bottom = rcInt.top;

            else if (rcInt.bottom < prcSrc1->bottom)
                prcDst->top = rcInt.bottom;
        }
    }

    if ((prcDst->left >= prcDst->right) || (prcDst->top >= prcDst->bottom))
        return FALSE;

    return TRUE;
}
