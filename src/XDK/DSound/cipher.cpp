// CompileFlags: /O1giy /GF /GX /Gy
// DirectSound cipher; the
// claims are checked against the 4134 XBE.
#include "segments.h"
#include "../Win32.h"
// Layout: stand-in (memcpy and PUCHAR declared by hand with an intrinsic pragma, standing for the system headers)
extern "C" void * __cdecl memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)
typedef UCHAR *PUCHAR;
#define KEY_SIZE 8
#define PRIVATE_KEY_SEED ((ULONGLONG)0x7fa49bca49de12ba)

// A nonzero seed replaces the persistent shift register before it advances.
// The caller must limit Length to the eight bytes of the register.
// Address: 0x001A54FC
// Status: matching
void __stdcall lfsr(ULONGLONG seed, PVOID contents, ULONG length) {
    static ULONGLONG shiftReg;
    if (seed != 0) {
        shiftReg = seed;
    }
    shiftReg = ((((shiftReg >> 63) ^ (shiftReg >> 3) ^ (shiftReg >> 2) ^
                  shiftReg) & 1) << 63) | (shiftReg >> 1);
    if (contents) {
        memcpy(contents, &shiftReg, length);
    }
}

// Seed and advance the register 80 times, leaving the final eight bytes in key.
// Address: 0x001A5575
// Status: matching
void __stdcall XAudiopUtility_GenerateKey(PUCHAR key) {
    ULONGLONG seed = PRIVATE_KEY_SEED;
    lfsr(seed, 0, 0);
    for (ULONG i = 0; i < KEY_SIZE * 10; i++) {
        lfsr(0, key, KEY_SIZE);
    }
}

// With an embedded key, src and dst must differ and size must include the
// eight-byte key prefix. Otherwise key is required; a null key returns -1.
// Address: 0x001A55A2
// Status: matching
int __stdcall XAudiopUtility_Decode(PUCHAR key, PUCHAR src, DWORD size,
                                    PUCHAR dst, BOOL isKeyEmbedded) {
    ULONGLONG seed;
    UCHAR privateKey[KEY_SIZE], devKey[KEY_SIZE];
    ULONG i;
    int err = ERROR_SUCCESS;
    UCHAR temp, temp2;

    XAudiopUtility_GenerateKey(privateKey);
    if (isKeyEmbedded) {
        for (i = 0; i < KEY_SIZE; i++) {
            devKey[i] = privateKey[i] ^ src[i];
        }
        if (key) {
            memcpy(key, devKey, KEY_SIZE);
        }
    } else {
        if (key == 0) {
            return -1;
        }
        memcpy(devKey, key, KEY_SIZE);
    }
    memcpy(&seed, privateKey, sizeof(seed));
    lfsr(seed, 0, 0);
    if (isKeyEmbedded) {
        src += KEY_SIZE;
        size -= KEY_SIZE;
    }
    temp = 0;
    for (i = 0; i < size; i++) {
        temp = src[i];
        temp -= privateKey[i % KEY_SIZE] * devKey[i % KEY_SIZE];
        lfsr(0, &temp2, sizeof(UCHAR));
        dst[i] = temp2 ^ temp ^ privateKey[i % KEY_SIZE];
    }
    return err;
}
