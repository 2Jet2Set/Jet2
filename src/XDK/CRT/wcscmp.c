// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* wcscmp. string/wcscmp.c. */
#include "fold_wcscmp.h"
typedef unsigned short wchar_t;

// Address: 0x0017d3e6
// Status: matching
int __cdecl wcscmp(const wchar_t *src, const wchar_t *dst) {
    int ret = 0;

    while (!(ret = (int)(*src - *dst)) && *dst)
        ++src, ++dst;

    if (ret < 0)
        ret = -1;
    else if (ret > 0)
        ret = 1;

    return ret;
}
