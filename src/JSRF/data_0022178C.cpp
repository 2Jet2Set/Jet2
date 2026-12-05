/* JSRF Decompilation: JSRF/data_0022178C.cpp
Data only: the score screen's labels by language (score, HP, spray can, item) and the table of them, which no
code reads. Their strings lie behind ResultGlyph's constant 24.0f in the image, where only another object's
data can lie (ResultGlyph's own would come out ahead of its initializer's constants).
*/
// Layout: stand-in (data in a file named by its address; which object defines it is not known)

#include <xtl.h>

// Address: 0x0022178C
char * g_scoreLabelsJapanese[4] = {
	"\203X\203R\203A", "\203^\203C\203\212\203\207\203N", "\203X\203v\203\214\201[\203J\203\223", "\203A\203C\203e\203\200"
};

// Address: 0x0022179C
char * g_scoreLabelsEnglish[4] = {
	"score", "HP", "spray can", "item"
};

// Address: 0x002217AC
char * g_scoreLabelsFrench[4] = {
	"score(Fr)", "HP(Fr)", "spray can(Fr)", "item(Fr)"
};

// Address: 0x002217BC
char * g_scoreLabelsGerman[4] = {
	"score(Gr)", "HP(Gr)", "spray can(Gr)", "item(Gr)"
};

// Address: 0x002217CC
char * g_scoreLabelsSpanish[4] = {
	"score(Esp)", "HP(Esp)", "spray can(Esp)", "item(Esp)"
};

// Address: 0x002217DC
char ** g_scoreLabels[5] = {
	g_scoreLabelsJapanese, g_scoreLabelsEnglish, g_scoreLabelsFrench, g_scoreLabelsGerman, g_scoreLabelsSpanish
};
