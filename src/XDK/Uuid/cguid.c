/* The ids of cguid.h: cguid.obj of uuid.lib (genx/types/uuid), defined as guiddef.h does under INITGUID, each a
   selectany constant the link keeps only when used. Of its 148 the game uses only the first. */
// Layout: stand-in (guiddef.h's GUID and DEFINE_GUID, written out in the file)
typedef struct _GUID {
	unsigned long  Data1;
	unsigned short Data2;
	unsigned short Data3;
	unsigned char  Data4[8];
} GUID;

#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
	extern const GUID __declspec(selectany) name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }

// Address: 0x001E4CA4
// Symbol: _GUID_NULL
DEFINE_GUID(GUID_NULL, 0L, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
