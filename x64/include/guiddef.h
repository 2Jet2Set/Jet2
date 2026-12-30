// The GUIDs of Jet2Decomp's XDK/Uuid
#pragma once
typedef struct _GUID {
	unsigned int   Data1;
	unsigned short Data2, Data3;
	unsigned char  Data4[8];
} GUID;
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
	extern const GUID __declspec(selectany) name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }
