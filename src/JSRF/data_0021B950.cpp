/* JSRF Decompilation: JSRF/data_0021B950.cpp
Data only: the tables the whole game shares (stage and character names, the ranks, the score tables). Used from everywhere, they sit together between the data of two objects.
Their strings come out ahead of data_0021C9E0's in .rdata: two objects, cut ahead of the trick names (the image's strings run
from 0x21C620 down to 0x21B950, then from 0x21D57C down; one object would put the later tables' strings first).
*/

#include "Menu/PauseScreen.hpp"



#include <xtl.h>


extern char * g_testRunRankNamesJapanese[8];
extern char * g_testRunRankNamesEnglish[8];
extern char * g_testRunRankNamesFrench[8];
extern char * g_testRunRankNamesGerman[8];
extern char * g_testRunRankNamesSpanish[8];
// Address: 0x0021B950
char * g_stageNamesJapanese[14] = {
	"\203V\203u\203\204\203^\201[\203~\203i\203\213",
	"\203`\203\205\203E\203I\203E\212X",
	"\203h\201[\203Q\203\223\215\342",
	"\203q\203J\203Q\222\312\202\350",
	"\203\215\203b\203J\203N\221\344",
	"\203g\201[\203L\203\207\201[\222n\211\272\211\272\220\205\216{\220\335",
	"\203L\203{\203E\203\226\213u",
	"\203g\201[\203L\203\207\201[\222n\211\272\211\272\220\205\216{\220\335\215\305\220[\225\224",
	"\227v\215\307\213\217\217Z\213\346",
	"\202X\202X\224\324\212X",
	"\217\343\213\363\203L\203\207\203E\203\212\203\205\203E\212X",
	"\226\234\224\216\203X\203^\203W\203A\203\200\227\\\222\350\222n",
	"\215\221\223\271\203[\203\215\215\206",
	"\215\202\221w\203r\203\213\214Q\201\225\203t\203@\203\211\203I\203p\201[\203N"
};

// Address: 0x0021B988
char * g_stageNamesEnglish[14] = {
	"Shibuya Terminal",
	"Chuo street",
	"Dogenzaka Hill",
	"Hikage street",
	"Rokkaku-dai Heights",
	"Tokyo Underground Sewage Facility",
	"Kibogaoka Hill",
	"The bottom point of Sewage Facility",
	"The fortified residential zone",
	"99th Street",
	"Sky Dinosaurian Square",
	"The future site of Rokkaku Expo Stadium",
	"Highway Zero",
	"The skyscraper district and Pharaoh Park"
};

// Address: 0x0021B9C0
char * g_stageNamesFrench[14] = {
	"Shibuya Terminal",
	"Chuo street",
	"Dogenzaka Hill",
	"Hikage street",
	"Rokkaku-dai Heights",
	"Tokyo Underground Sewage Facility",
	"Kibogaoka Hill",
	"The bottom point of Sewage Facility",
	"The fortified residential zone",
	"99th Street",
	"Sky Dinosaurian Square",
	"The future site of Rokkaku Expo Stadium",
	"Highway Zero",
	"The skyscraper district and Pharaoh Park"
};

// Address: 0x0021B9F8
char * g_stageNamesGerman[14] = {
	"Shibuya Terminal",
	"Chuo street",
	"Dogenzaka Hill",
	"Hikage street",
	"Rokkaku-dai Heights",
	"Tokyo Underground Sewage Facility",
	"Kibogaoka Hill",
	"The bottom point of Sewage Facility",
	"The fortified residential zone",
	"99th Street",
	"Sky Dinosaurian Square",
	"The future site of Rokkaku Expo Stadium",
	"Highway Zero",
	"The skyscraper district and Pharaoh Park"
};

// Address: 0x0021BA30
char * g_stageNamesSpanish[14] = {
	"Shibuya Terminal",
	"Chuo street",
	"Dogenzaka Hill",
	"Hikage street",
	"Rokkaku-dai Heights",
	"Tokyo Underground Sewage Facility",
	"Kibogaoka Hill",
	"The bottom point of Sewage Facility",
	"The fortified residential zone",
	"99th Street",
	"Sky Dinosaurian Square",
	"The future site of Rokkaku Expo Stadium",
	"Highway Zero",
	"The skyscraper district and Pharaoh Park"
};

// Address: 0x0021BA68
// Layout: stand-in (each table cast to the type it has)
char ** stageNames[5] = {
	(char * *)g_stageNamesJapanese,
	(char * *)g_stageNamesEnglish,
	(char * *)g_stageNamesFrench,
	(char * *)g_stageNamesGerman,
	(char * *)g_stageNamesSpanish
};

// Address: 0x0021BA80
char * g_charNamesJapanese[24] = {
	"\203r\201[\203g",
	"\203R\201[\203\223",
	"\203K\203\200",
	"\203R\203\223\203{",
	"\203\212\203Y",
	"\203\\\201[\203_",
	"\203\210\201[\203\210\201[",
	"\202m\202s\201[\202R\202O\202O\202O",
	"\203K\203\211\203\200",
	"\203u\203M\203B",
	"\203L\203\205\201[\203u",
	"\203\211\203\224\203V\203\207\203b\203J\201[\203Y",
	"\203|\203C\203Y\203\223\203W\203\203\203\200",
	"\203m\203C\203Y\203^\203\223\203N",
	"\203C\203\202\201[\203^\203\213\203Y",
	"\203h\203D\201[\203\200\203\211\203C\203_\201[\203Y",
	"\203\211\203s\203b\203h\202X\202X",
	"\203|\203b\203c",
	"\203S\203E\203W",
	"\203\215\203{\203B",
	"\203N\203\211\203b\203`",
	"\203W\203\203\203Y",
	"\203A\203N\203\200",
	"\203[\203\215\203r\201[\203g"
};

// Address: 0x0021BAE0
char * g_charNamesEnglish[24] = {
	"Beat",
	"Corn",
	"Gum",
	"Combo",
	"Rhyth",
	"Soda",
	"Yoyo",
	"NT-3000",
	"Garam",
	"Boogie",
	"Cube",
	"Love Shockers",
	"Poison Jam",
	"Noise Tank",
	"Immortals",
	"Doom Riders",
	"Rapid 99",
	"Pots",
	"Gouji",
	"Roboy",
	"Clutch",
	"Jazz",
	"A.KU.MU",
	"Zero Beat"
};

// Address: 0x0021BB40
char * g_charNamesFrench[24] = {
	"Beat",
	"Corn",
	"Gum",
	"Combo",
	"Rhyth",
	"Soda",
	"Yoyo",
	"NT-3000",
	"Garam",
	"Boogie",
	"Cube",
	"Love Shockers",
	"Poison Jam",
	"Noise Tank",
	"Immortals",
	"Doom Riders",
	"Rapid 99",
	"Pots",
	"Gouji",
	"Roboy",
	"Clutch",
	"Jazz",
	"A.KU.MU",
	"Zero Beat"
};

// Address: 0x0021BBA0
char * g_charNamesGerman[24] = {
	"Beat",
	"Corn",
	"Gum",
	"Combo",
	"Rhyth",
	"Soda",
	"Yoyo",
	"NT-3000",
	"Garam",
	"Boogie",
	"Cube",
	"Love Shockers",
	"Poison Jam",
	"Noise Tank",
	"Immortals",
	"Doom Riders",
	"Rapid 99",
	"Pots",
	"Gouji",
	"Roboy",
	"Clutch",
	"Jazz",
	"A.KU.MU",
	"Zero Beat"
};

// Address: 0x0021BC00
char * g_charNamesSpanish[24] = {
	"Beat",
	"Corn",
	"Gum",
	"Combo",
	"Rhyth",
	"Soda",
	"Yoyo",
	"NT-3000",
	"Garam",
	"Boogie",
	"Cube",
	"Love Shockers",
	"Poison Jam",
	"Noise Tank",
	"Immortals",
	"Doom Riders",
	"Rapid 99",
	"Pots",
	"Gouji",
	"Roboy",
	"Clutch",
	"Jazz",
	"A.KU.MU",
	"Zero Beat"
};

extern char ** charNames[5];

// Address: 0x0021BC60
char ** charNames[5] = {
	g_charNamesJapanese,
	g_charNamesEnglish,
	g_charNamesFrench,
	g_charNamesGerman,
	g_charNamesSpanish
};

// Address: 0x0021BC78
D3DVECTOR g_stageCameraTargets[23] = { { 0.0f, 0.0f, -18.4f }, { 0.0f, 0.0f, -15.5f }, { 0.0f, 0.0f, -15.5f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -18.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -18.4f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f }, { 0.0f, 0.0f, -15.0f } };

// Address: 0x0021BD8C
D3DVECTOR g_pinPanelTarget = { 0.0f, 0.0f, -18.5f };

// Address: 0x0021BD98
D3DVECTOR g_stageCameraPositions[23] = { { -1.22f, -0.8f, 12.461f }, { -2.253f, 1.4f, 41.35f }, { -6.963f, -0.9f, 49.861f }, { -2.109f, 0.5f, 27.061f }, { 1.555f, -0.4f, 23.224f }, { 0.463f, 0.0f, 27.672f }, { -3.601f, 0.0f, 50.943f }, { -5.627f, 2.5f, 31.296f }, { 1.063f, 0.0f, 17.612f }, { -0.532f, 2.0f, 23.727f }, { 3.785f, 0.0f, 43.966f }, { -0.915f, 0.0f, 10.991f }, { -0.525f, 0.6f, 33.294f }, { -6.664f, -2.0f, 92.1f }, { -0.285f, 0.4f, 2.618f }, { -0.656f, -0.2f, 17.018f }, { -1.22f, -0.8f, 12.461f }, { 0.144f, 0.0f, -1.616f }, { 0.274f, -0.6f, -3.883f }, { 0.0f, 0.0f, 0.0f }, { -1.867f, 0.0f, 15.356f }, { -2.704f, 0.0f, 25.466f }, { -0.265f, 0.0f, 3.746f } };

extern D3DVECTOR g_pinPanelEye;

// Address: 0x0021BEAC
D3DVECTOR g_pinPanelEye = { -2.639f, -2.1f, 43.081f };

// Address: 0x0021BEB8
D3DVECTOR g_stageCameraAngles[23] = { { -68.714f, 0.0f, 0.0f }, { -68.22f, 0.0f, 0.0f }, { -92.444f, 16.804f, -93.235f }, { -68.776f, 0.0f, 0.0f }, { -57.541f, 0.0f, 0.0f }, { -53.591f, 0.0f, 10.481f }, { -69.016f, 0.0f, 0.0f }, { -101.646f, 7.811f, -88.099f }, { -24.62f, 0.0f, 0.0f }, { -54.679f, 0.0f, 0.0f }, { -52.701f, 0.0f, 0.0f }, { -69.505f, 0.0f, 0.0f }, { -66.539f, 0.0f, 0.0f }, { -47.069f, 0.0f, 0.0f }, { -29.262f, 0.0f, 0.0f }, { -75.048f, 0.0f, 0.0f }, { -68.714f, 0.0f, 0.0f }, { -63.776f, 0.0f, 0.0f }, { -83.848f, 0.0f, 0.0f }, { -63.973f, 0.0f, 0.0f }, { -60.71f, 0.0f, 0.0f }, { -63.578f, 0.0f, 0.0f }, { -64.666f, 0.0f, 0.0f } };

extern D3DVECTOR g_pinPanelAngles;

// Address: 0x0021BFCC
D3DVECTOR g_pinPanelAngles = { 14.139f, -11.173f, 0.0f };

// Address: 0x0021BFD8
int g_stagePathCounts[48] = { 0, 0x2d, 0x2d, 0, 0, 0, 0x2d, 0x32, 0, 0, 0x2d, 0x2d, 0x2d, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

// Address: 0x0021C098
int g_iStageIndexToId[24] = { 0x10000, 0x10001, 0x10002, 0x10003, 0x20000, 0x20001, 0x20002, 0x20003, 0x20004, 0x30000, 0x30001, 0x30002, 0x30003, 0x30004, 0x40000, 0x40001, 0x40002, 0x50000, 0x50001, 0x50002, 0x50003, 0x50004, 0, -1 };

// Address: 0x0021C0F8
int g_iJetGraffitiStageIds[13] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xc, 0xd };

// Address: 0x0021C12C
int g_iJetTechStageIds[13] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xc, 0xd };

// Address: 0x0021C160
int g_iJetDashStageIds[13] = { 1, 2, 6, 7, 0xa, 0xc, -1, -1, -1, -1, -1, -1, -1 };

// Address: 0x0021C194
int g_iJetFlagStageIds[13] = { 0, 3, 4, 5, 8, 9, 0xd, -1, -1, -1, -1, -1, -1 };

extern DWORD g_unusedStageCharIds[13];

// Address: 0x0021C1C8
DWORD g_unusedStageCharIds[13] = {
	0x13, 0x14, 0x10, 0x11, 0x16, 0xc, 0x12, 0xc,
	0x17, 0xd, 0x15, 0xf, 0xe
};

// Address: 0x0021C1FC
int g_iStageToCharIdArrayIndex[14] = { 0x13, 0x14, 0x10, 0x11, 0x16, 0xc, 0x12, 0xc, 0x17, 0xd, 0x15, -1, 0xf, 0xe };

// Address: 0x0021C234
UINT tagIdsPoisonJam[5] = { 0x18, 0x34, 0x4d, 0x5a, 0x7c };

// Address: 0x0021C248
UINT tagIdsImmortals[5] = { 0xd, 0x20, 0x41, 0x58, 0x75 };

// Address: 0x0021C25C
UINT tagIdsZeroBeat[5] = { 0x13, 0x2f, 0x4a, 0x59, 0x77 };

extern SpecialFlagRecord g_specialFlagRecords[23];

// Address: 0x0021C270
SpecialFlagRecord g_specialFlagRecords[23] = {
	{ 0x1c3, 0x1c8, 0, 0x1f3, 0xc0 },
	{ 0x1c4, 0x1c9, 1, 0x1f4, 0xc5 },
	{ 0x1c5, 0x1ca, 2, 0x1f5, 0xca },
	{ 0x1c6, 0x1cb, 3, 0x1f6, 0xcf },
	{ 0x1cc, 0x1d1, 4, 0x1f7, 0xd4 },
	{ 0x1cd, 0x1d2, 5, 0x1f8, 0xd9 },
	{ 0x1ce, 0x1d3, 6, 0x1f9, 0xde },
	{ 0x1cf, 0x1d4, 7, 0x1fa, 0xe3 },
	{ 0x1d0, 0x1d5, 8, 0x1fb, 0xe8 },
	{ 0x1d6, 0x1db, 9, 0x1fc, 0xed },
	{ 0x1d7, 0x1dc, 0xa, 0x1fd, 0xf2 },
	{ 0x1d8, 0x1dd, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1d9, 0x1de, 0xb, 0x1fe, 0xf7 },
	{ 0x1da, 0x1df, 0xc, 0x1ff, 0xfc },
	{ 0x1e0, 0x1e5, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1e1, 0x1e6, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1e2, 0x1e7, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1ea, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1eb, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1ec, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1ed, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1ee, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff },
	{ 0x1c2, 0x1c7, 0xffffffff, 0, 0 }
};

extern DWORD g_unusedSpecialFlags[4];

// Address: 0x0021C43C
DWORD g_unusedSpecialFlags[4] = {
	0xffffffff, 0xffffffff, 0xffffffff, 0
};

// Address: 0x0021C450
// Layout: stand-in (the characters written as numbers cast to ePLAYERCHARID where the enumerators would stand)
ePLAYERCHARID someCharIdArray[24] = {
	(ePLAYERCHARID)0,
	(ePLAYERCHARID)2,
	(ePLAYERCHARID)1,
	(ePLAYERCHARID)3,
	(ePLAYERCHARID)9,
	(ePLAYERCHARID)8,
	(ePLAYERCHARID)4,
	(ePLAYERCHARID)0xa,
	(ePLAYERCHARID)6,
	(ePLAYERCHARID)5,
	(ePLAYERCHARID)0x14,
	(ePLAYERCHARID)0x15,
	(ePLAYERCHARID)0xc,
	(ePLAYERCHARID)0x10,
	(ePLAYERCHARID)0xe,
	(ePLAYERCHARID)0xd,
	(ePLAYERCHARID)0xf,
	(ePLAYERCHARID)0xb,
	(ePLAYERCHARID)0x11,
	(ePLAYERCHARID)0x17,
	(ePLAYERCHARID)0x13,
	(ePLAYERCHARID)7,
	(ePLAYERCHARID)0x12,
	(ePLAYERCHARID)0x16
};

// Address: 0x0021C4B0
UINT charIdToIcon_MAYBE[24] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10, 0x11, 0x12, 0x22, 0x23, 0x27, 0x28, 0x29 };

// Address: 0x0021C510
// Layout: stand-in (the characters written as numbers cast to ePLAYERCHARID where the enumerators would stand)
ePLAYERCHARID someCharIdMapping[24] = {
	(ePLAYERCHARID)0,
	(ePLAYERCHARID)2,
	(ePLAYERCHARID)1,
	(ePLAYERCHARID)3,
	(ePLAYERCHARID)6,
	(ePLAYERCHARID)9,
	(ePLAYERCHARID)8,
	(ePLAYERCHARID)0x15,
	(ePLAYERCHARID)5,
	(ePLAYERCHARID)4,
	(ePLAYERCHARID)7,
	(ePLAYERCHARID)0x11,
	(ePLAYERCHARID)0xc,
	(ePLAYERCHARID)0xf,
	(ePLAYERCHARID)0xe,
	(ePLAYERCHARID)0x10,
	(ePLAYERCHARID)0xd,
	(ePLAYERCHARID)0x12,
	(ePLAYERCHARID)0x16,
	(ePLAYERCHARID)0x14,
	(ePLAYERCHARID)0xa,
	(ePLAYERCHARID)0xb,
	(ePLAYERCHARID)0x17,
	(ePLAYERCHARID)0x13
};

// Address: 0x0021C570
char * hasJoinedYou[5] = {
	"\201u%s\201v\203Q\203b\203g\201I",
	"\"%s\" has joined you!",
	"\"%s\" has joined you!",
	"\"%s\" has joined you!",
	"\"%s\" has joined you!"
};

// Address: 0x0021C584
char * g_testRunRankNamesJapanese[8] = {
	"\203[\203\223\203}\203C",
	"\203\202\201[\203^\201[",
	"\203G\203\223\203W\203\223",
	"\203^\201[\203{",
	"\203j\203g\203\215",
	"\203W\203F\203b\203g",
	"\203^\203C\203\200\203\211\203\223\203N",
	"\203X\203R\203A\203\211\203\223\203N"
};

// Address: 0x0021C5A4
char * g_testRunRankNamesEnglish[8] = {
	"PEDAL",
	"MOTOR",
	"ENGINE",
	"TURBO",
	"NITRO",
	"JET",
	"Time Rank",
	"Score Rank"
};

// Address: 0x0021C5C4
char * g_testRunRankNamesFrench[8] = {
	"Pedal(Fr)",
	"Motor(Fr)",
	"Engine(Fr)",
	"Turbo(Fr)",
	"Nitoro(Fr)",
	"Jet(Fr)",
	"Time Rank(Fr)",
	"Score Rank(Fr)"
};

// Address: 0x0021C5E4
char * g_testRunRankNamesGerman[8] = {
	"Pedal(Gr)",
	"Motor(Gr)",
	"Engine(Gr)",
	"Turbo(Gr)",
	"Nitoro(Gr)",
	"Jet(Gr)",
	"Time Rank(Gr)",
	"Score Rank(Gr)"
};

// Address: 0x0021C604
char * g_testRunRankNamesSpanish[8] = {
	"Pedal(Esp)",
	"Motor(Esp)",
	"Engine(Esp)",
	"Turbo(Esp)",
	"Nitoro(Esp)",
	"Jet(Esp)",
	"Time Rank(Esp)",
	"Score Rank(Esp)"
};

// Address: 0x0021C624
char ** g_lpszTestRunRankNames[5] = {
	g_testRunRankNamesJapanese,
	g_testRunRankNamesEnglish,
	g_testRunRankNamesFrench,
	g_testRunRankNamesGerman,
	g_testRunRankNamesSpanish
};


// Address: 0x0021C638
DWORD g_dwJetGraffitiScoresPerStage[6][13] = { { 0x11940, 0x11940, 0x11940, 0x23280, 0x189c0, 0x2a300, 0x11940, 0x1c200, 0x23280, 0x1c200, 0x1c200, 0x7080, 0x11940 }, { 0xd2f0, 0xd2f0, 0xd2f0, 0x1a5e0, 0x12750, 0x1fa40, 0xd2f0, 0x15180, 0x1a5e0, 0x15180, 0x15180, 0x5460, 0xd2f0 }, { 0x6270, 0x7e90, 0x7e90, 0xa8c0, 0x9ab0, 0x12750, 0x7e90, 0x8ca0, 0xc4e0, 0xa8c0, 0xa8c0, 0x2a30, 0x6270 }, { 0x5460, 0x6270, 0x6270, 0x9ab0, 0x7e90, 0xfd20, 0x6270, 0x7e90, 0xa8c0, 0x8ca0, 0x8ca0, 0x2328, 0x5460 }, { 0x4650, 0x4650, 0x4650, 0x8ca0, 0x6270, 0xa8c0, 0x4650, 0x7080, 0x8ca0, 0x7080, 0x7080, 0x1c20, 0x4650 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };

// Address: 0x0021C770
DWORD g_dwJetTechScoresPerStage[6][13] = { { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0x4e20, 0x2710, 0x4e20, 0x7530, 0x4e20, 0x4e20, 0x2710, 0x4e20, 0x2710, 0x4e20, 0x2710, 0x2710, 0x4e20 }, { 0x30d40, 0x186a0, 0x30d40, 0x493e0, 0x30d40, 0x30d40, 0x186a0, 0x30d40, 0x186a0, 0x30d40, 0x186a0, 0x186a0, 0x30d40 }, { 0x186a00, 0xc3500, 0x186a00, 0x249f00, 0x124f80, 0x186a00, 0xc3500, 0x124f80, 0xc3500, 0x186a00, 0xc3500, 0xc3500, 0x124f80 }, { 0x1b7740, 0xdbba0, 0x1b7740, 0x2932e0, 0x155cc0, 0x1b7740, 0xdbba0, 0x155cc0, 0xdbba0, 0x1b7740, 0xdbba0, 0xdbba0, 0x155cc0 }, { 0x1e8480, 0xf4240, 0x1e8480, 0x2dc6c0, 0x16e360, 0x1e8480, 0xf4240, 0x16e360, 0xf4240, 0x1e8480, 0xf4240, 0xf4240, 0x16e360 } };

// Address: 0x0021C8A8
DWORD g_dwJetDashScoresPerStage[6][6] = { { 0xa8c0, 0xa8c0, 0xb6d0, 0xa8c0, 0xa1b8, 0x9ab0 }, { 0x6270, 0x6270, 0x7080, 0x6270, 0x5b68, 0x5460 }, { 0x2364, 0x1f68, 0x3048, 0x26ac, 0x1824, 0x15cc }, { 0x1fe0, 0x1c5c, 0x2b5c, 0x22b0, 0x1590, 0x13b0 }, { 0x1c5c, 0x1914, 0x26ac, 0x1ef0, 0x1338, 0x1158 }, { 0, 0, 0, 0, 0, 0 } };

// Address: 0x0021C938
DWORD g_dwJetFlagScoresPerStage[6][7] = { { 0xfd20, 0x15f90, 0x12048, 0xe808, 0xe808, 0x13c68, 0xe100 }, { 0xb6d0, 0x11940, 0xd9f8, 0xa1b8, 0xa1b8, 0xf618, 0x9ab0 }, { 0x3390, 0xade8, 0x6090, 0x1b30, 0x189c, 0x80e8, 0x1338 }, { 0x2e68, 0x9c90, 0x56f4, 0x189c, 0x1644, 0x7404, 0x1158 }, { 0x2940, 0x8b38, 0x4d58, 0x15cc, 0x13b0, 0x6720, 0xf78 }, { 0, 0, 0, 0, 0, 0, 0 } };
