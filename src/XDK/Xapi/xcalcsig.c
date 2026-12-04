// CompileFlags: /O1giy /Gz /Gy
/* XAPI xcalcsig.c: XCalculateSignature* (HMAC-SHA1 over piecemeal data).
   xcalcsig.c.
   XShaHmacUpdate is a single call to the kernel XcSHAUpdate; it is dropped from the
   image and its callers there call XcSHAUpdate directly (as the callers here do).
   Original defect reproduced: XboxAlternateSignatureKeys is indexed as an array
   of pointers starting at its import slot, so alternate key i reads the i-th
   kernel import slot after it rather than the i-th key. */
#include "fold_xcalcsig.h"
#include "xapip.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
extern void *__cdecl memset(void *, int, unsigned int);
extern void *__cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memset, memcpy)

typedef unsigned char *PBYTE, *LPBYTE;
typedef BYTE XSHAHMAC_CONTEXT[0x74];
typedef struct { BYTE Signature[20]; } XCALCSIG_SIGNATURE, *PXCALCSIG_SIGNATURE;
// Layout: stand-in (the certificate is a padded view read at its raw offsets, and its address is the number 0x10118, where the XBE header's types belong)
typedef struct _XBE_CERT_SIG {
    DWORD SizeOfCertificate;
    DWORD TimeDateStamp;
    DWORD TitleID;
    char pad_0x0c[0x50];
    DWORD AlternateTitleIDs[16];
} XBE_CERT_SIG;
#define XeCertificate() (*(XBE_CERT_SIG **)0x10118)

typedef struct
{
    DWORD                dwFlags;
    PBYTE                pbTitleKey;
    XSHAHMAC_CONTEXT     shactx;
} XCALCSIG_CONTEXT, *PXCALCSIG_CONTEXT;

#define ARRAYSIZE(a) (sizeof(a) / sizeof(a[0]))
#define XCALCSIG_FLAG_NON_ROAMABLE 1
#define XBOX_KEY_LENGTH 16
#define XC_SYMMETRIC_KEY_SIZE 16
#define XCALCSIG_SIGNATURE_SIZE 20
#define A_SHA_DIGEST_LEN 20
#define HMAC_K_PADSIZE              64
#define HMAC_KI_XOR_FACTOR          ((DWORD)0x36363636)
#define HMAC_KO_XOR_FACTOR          ((DWORD)0x5C5C5C5C)

/* kernel call thunks (0x14b77c..0x14b788) */
VOID NTAPI XcSHAInit(PBYTE);
VOID NTAPI XcSHAUpdate(PBYTE, PBYTE, ULONG);
VOID NTAPI XcSHAFinal(PBYTE, PBYTE);

extern PBYTE XboxHDKey;
extern PBYTE XboxSignatureKey;
extern PBYTE XboxAlternateSignatureKeys[16];

HANDLE WINAPI GlobalAlloc(UINT, SIZE_T);
HANDLE WINAPI LocalFree(HANDLE);
HANDLE WINAPI XCalculateSignatureBeginEx(IN DWORD dwFlags, IN DWORD dwAltTitleId);

// Address: 0x00146A43
// Status: matching
VOID WINAPI XShaHmacInitialize(
            IN PBYTE                pbKey,
            IN DWORD                cbKey,
            IN OUT XSHAHMAC_CONTEXT Shactx)
{
    BYTE        rgbKipad[HMAC_K_PADSIZE];
    ULONG       dwBlock;

    if (cbKey > HMAC_K_PADSIZE)
        cbKey = HMAC_K_PADSIZE;

    memset(rgbKipad, 0, HMAC_K_PADSIZE);
    memcpy(rgbKipad, pbKey, cbKey);

    for (dwBlock = 0;
         dwBlock < (HMAC_K_PADSIZE/sizeof(DWORD));
         dwBlock++)
    {
        ((DWORD*)rgbKipad)[dwBlock] ^= HMAC_KI_XOR_FACTOR;
    }

    XcSHAInit(Shactx);
    XcSHAUpdate(Shactx, rgbKipad, HMAC_K_PADSIZE);
}

// Not in the image: unused, dropped by /OPT:REF (in xapilib's xcalcsig.obj).
VOID WINAPI XShaHmacUpdate(
            IN XSHAHMAC_CONTEXT Shactx,
            IN PBYTE            pbData,
            IN DWORD            cbData
            )
{
    XcSHAUpdate(Shactx, pbData, cbData);
}

// Address: 0x00146AA5
// Status: matching
VOID WINAPI XShaHmacComputeFinal(
            IN XSHAHMAC_CONTEXT Shactx,
            IN PBYTE            pbKey,
            IN DWORD            cbKey,
            OUT PBYTE           pbHmac)
{
    BYTE        rgbKopad[HMAC_K_PADSIZE + A_SHA_DIGEST_LEN];
    ULONG       dwBlock;

    if (cbKey > HMAC_K_PADSIZE)
        cbKey = HMAC_K_PADSIZE;

    memset(rgbKopad, 0, HMAC_K_PADSIZE);
    memcpy(rgbKopad, pbKey, cbKey);

    for (dwBlock = 0;
         dwBlock < (HMAC_K_PADSIZE/sizeof(DWORD));
         dwBlock++)
    {
        ((DWORD*)rgbKopad)[dwBlock] ^= HMAC_KO_XOR_FACTOR;
    }

    XcSHAFinal(Shactx, rgbKopad + HMAC_K_PADSIZE);

    XcSHAInit(Shactx);
    XcSHAUpdate(Shactx, rgbKopad, sizeof(rgbKopad));
    XcSHAFinal(Shactx, pbHmac);
}

// Address: 0x00146B17
// Status: matching
BOOL XapiConvertSignatureToNonRoamable(
            PXCALCSIG_CONTEXT    pCalcSig,
            PXCALCSIG_SIGNATURE  psignatureRoamable,
            PXCALCSIG_SIGNATURE  psignatureNonRoamable)
{
    XShaHmacInitialize(XboxHDKey, XBOX_KEY_LENGTH,
                pCalcSig->shactx);

    XcSHAUpdate(pCalcSig->shactx,
                psignatureRoamable->Signature,
                XCALCSIG_SIGNATURE_SIZE);

    XShaHmacComputeFinal(pCalcSig->shactx,
                XboxHDKey, XBOX_KEY_LENGTH,
                psignatureNonRoamable->Signature);

    return(TRUE);
}

// Address: 0x00146B52
// Status: matching
HANDLE WINAPI XCalculateSignatureBeginEx(
            IN DWORD dwFlags,
            IN DWORD dwAltTitleId)
{
    PXCALCSIG_CONTEXT pCalcSig;
    XBE_CERT_SIG *Certificate = XeCertificate();

    pCalcSig = (PXCALCSIG_CONTEXT)GlobalAlloc(0, sizeof(XCALCSIG_CONTEXT));
    if (!pCalcSig)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        goto Error;
    }

    pCalcSig->dwFlags = dwFlags;

    if (Certificate->TitleID != dwAltTitleId)
    {
        int i;

        for (i = 0; i < ARRAYSIZE(Certificate->AlternateTitleIDs); i++)
        {
            if (0 == Certificate->AlternateTitleIDs[i])
            {
                SetLastError(ERROR_ACCESS_DENIED);
                goto Error;
            }

            if (dwAltTitleId == Certificate->AlternateTitleIDs[i])
            {
                break;
            }
        }

        if (i >= sizeof(Certificate->AlternateTitleIDs))
        {
            SetLastError(ERROR_ACCESS_DENIED);
            goto Error;
        }

        pCalcSig->pbTitleKey = (PBYTE)XboxAlternateSignatureKeys[i];
    }
    else
    {
        pCalcSig->pbTitleKey = (PBYTE)XboxSignatureKey;
    }

    XShaHmacInitialize(pCalcSig->pbTitleKey,
                       XC_SYMMETRIC_KEY_SIZE,
                       pCalcSig->shactx);

    return((HANDLE)pCalcSig);

Error:
    return(INVALID_HANDLE_VALUE);
}

// Address: 0x00146BCD
// Status: matching
DWORD WINAPI XCalculateSignatureUpdate(
            IN HANDLE hCalcSig,
            IN const BYTE *pbData,
            IN ULONG cbData)
{
    PXCALCSIG_CONTEXT pCalcSig = (PXCALCSIG_CONTEXT)hCalcSig;

    XcSHAUpdate(pCalcSig->shactx, (PBYTE)pbData, cbData);

    return(0);
}

// Address: 0x00146BE7
// Status: matching
DWORD WINAPI XCalculateSignatureEnd(
            IN HANDLE hCalcSig,
            OUT PXCALCSIG_SIGNATURE pSignature)
{
    BOOL                fResult = TRUE;
    PXCALCSIG_CONTEXT   pCalcSig = (PXCALCSIG_CONTEXT)hCalcSig;
    XCALCSIG_SIGNATURE  xcsSignature;
    BOOL                fNonRoamable;

    fNonRoamable = ((pCalcSig->dwFlags & XCALCSIG_FLAG_NON_ROAMABLE) != 0);

    if (pSignature)
    {
        XShaHmacComputeFinal(pCalcSig->shactx,
                    pCalcSig->pbTitleKey,
                    XC_SYMMETRIC_KEY_SIZE,
                    (fNonRoamable)?xcsSignature.Signature:pSignature->Signature);

        if (fNonRoamable)
        {
            fResult = XapiConvertSignatureToNonRoamable(
                        pCalcSig, &xcsSignature, pSignature);
        }
    }

    LocalFree(pCalcSig);

    return(fResult?0:GetLastError());
}

// Address: 0x00146C44
// Symbol: _XCalculateSignatureBegin@4
// Status: matching
HANDLE WINAPI XCalculateSignatureBegin(IN DWORD dwFlags)
{
    return XCalculateSignatureBeginEx(dwFlags, XeCertificate()->TitleID);
}
