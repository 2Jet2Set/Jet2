/* JSRF Decompilation: JSRF/data_0022178C.cpp
Data only: the score screen's labels by language (score, HP, spray can, item) and the table of them, which no
code reads. Their strings lie behind ResultGlyph's constant 24.0f in the image, where only another object's
data can lie (ResultGlyph's own would come out ahead of its initializer's constants).
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)

#include <xtl.h>

// Address: 0x0022178C
// Layout: stand-in (strings held in a DWORD table through casts)
DWORD g_scoreLabelsJapanese[4] = {
	(DWORD)"\203X\203R\203A", (DWORD)"\203^\203C\203\212\203\207\203N", (DWORD)"\203X\203v\203\214\201[\203J\203\223", (DWORD)"\203A\203C\203e\203\200"
};

// Address: 0x0022179C
// Layout: stand-in (strings held in a DWORD table through casts)
DWORD g_scoreLabelsEnglish[4] = {
	(DWORD)"score", (DWORD)"HP", (DWORD)"spray can", (DWORD)"item"
};

// Address: 0x002217AC
// Layout: stand-in (strings held in a DWORD table through casts)
DWORD g_scoreLabelsFrench[4] = {
	(DWORD)"score(Fr)", (DWORD)"HP(Fr)", (DWORD)"spray can(Fr)", (DWORD)"item(Fr)"
};

// Address: 0x002217BC
// Layout: stand-in (strings held in a DWORD table through casts)
DWORD g_scoreLabelsGerman[4] = {
	(DWORD)"score(Gr)", (DWORD)"HP(Gr)", (DWORD)"spray can(Gr)", (DWORD)"item(Gr)"
};

// Address: 0x002217CC
// Layout: stand-in (strings held in a DWORD table through casts)
DWORD g_scoreLabelsSpanish[4] = {
	(DWORD)"score(Esp)", (DWORD)"HP(Esp)", (DWORD)"spray can(Esp)", (DWORD)"item(Esp)"
};

// Address: 0x002217DC
// Layout: stand-in (a table of string tables typed DWORD *)
DWORD * g_scoreLabels[5] = {
	g_scoreLabelsJapanese, g_scoreLabelsEnglish, g_scoreLabelsFrench, g_scoreLabelsGerman, g_scoreLabelsSpanish
};
