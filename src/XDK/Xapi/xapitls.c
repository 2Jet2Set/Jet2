// CompileFlags: /O1giy /Gy
/* XAPI xapitls.c: the TLS index, the marks at both ends of the TLS block and the TLS directory the image
   points at. xapitls.c; the XDK 4361 xapilib.lib's
   xapitls.obj defines _tls_index in its .bss. The directory has to be in a file of its own: where its values are
   visible, the startup code in thread.c folds them. It holds what the imagebuilder made of it: the block is
   all zero fill, from _tls_start to _tls_end. The start mark takes the block's first word, so XapiLastErrorCode
   is at 4 and the CRT's __ptd_cur at 8. */

/* The image builder keeps the block's size and drops the section. */
#pragma comment(linker, "/SECTION:.tls,D")

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
typedef unsigned long ULONG;

typedef struct {
    ULONG StartAddressOfRawData;
    ULONG EndAddressOfRawData;
    ULONG AddressOfIndex;
    ULONG AddressOfCallBacks;
    ULONG SizeOfZeroFill;
    ULONG Characteristics;
} IMAGE_TLS_DIRECTORY_X;

// Address: 0x00264850
ULONG _tls_index = 0;

/* Special symbols to mark start and end of Thread Local Storage area. */

#pragma data_seg(".tls")

char _tls_start = 0;

#pragma data_seg(".tls$ZZZ")

char _tls_end = 0;

#pragma data_seg()

// Address: 0x001E0C2C
const IMAGE_TLS_DIRECTORY_X _tls_used = { 0, 0, (ULONG)&_tls_index, 0, 0xC, 0 };
