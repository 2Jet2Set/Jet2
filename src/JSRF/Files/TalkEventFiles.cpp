/* JSRF Decompilation: JSRF/Files/TalkEventFiles.cpp
The talk event files of FileManager (init, check, get, read and free) and the table of talk event files.
The table's strings open its .rdata in the image, behind the stage object readers' paths and ahead of
the talk event path, as an object's own data comes out ahead of its functions' constants.
*/
#include <string.h>
#include "../Effect/EffectView.hpp"
#include "Language.hpp"

// Address: 0x001EEB68
SomeTalkEventMapping talkEventMapping[301] = {
	{ 0, "TE000.bin", 0 },
	{ 1, "TE001.bin", 0 },
	{ 2, "TE002.bin", 0 },
	{ 3, "TE003.bin", 0 },
	{ 4, "TE004.bin", 0 },
	{ 5, "TE005.bin", 0 },
	{ 6, "TE006.bin", 0 },
	{ 7, "TE007.bin", 0 },
	{ 8, "TE008.bin", 0 },
	{ 9, "TE009.bin", 0 },
	{ 0xa, "TE010.bin", 0 },
	{ 0xb, "TE011.bin", 0 },
	{ 0xc, "TE012.bin", 0 },
	{ 0xd, "TE013.bin", 0 },
	{ 0xe, "TE014.bin", 0 },
	{ 0xf, "TE015.bin", 0 },
	{ 0x10, "TE016.bin", 0 },
	{ 0x11, "TE017.bin", 0 },
	{ 0x12, "TE018.bin", 0 },
	{ 0x13, "TE019.bin", 0 },
	{ 0x14, "TE020.bin", 0 },
	{ 0x15, "TE021.bin", 0 },
	{ 0x16, "TE022.bin", 0 },
	{ 0x17, "TE023.bin", 0 },
	{ 0x18, "TE024.bin", 0 },
	{ 0x19, "TE025.bin", 0 },
	{ 0x1a, "TE026.bin", 0 },
	{ 0x1b, "TE027.bin", 0 },
	{ 0x1c, "TE028.bin", 0 },
	{ 0x1d, "TE029.bin", 0 },
	{ 0x1e, "TE030.bin", 0 },
	{ 0x1f, "TE031.bin", 0 },
	{ 0x20, "TE032.bin", 0 },
	{ 0x21, "TE033.bin", 0 },
	{ 0x22, "TE034.bin", 0 },
	{ 0x23, "TE035.bin", 0 },
	{ 0x24, "TE036.bin", 0 },
	{ 0x25, "TE037.bin", 0 },
	{ 0x26, "TE038.bin", 0 },
	{ 0x27, "TE039.bin", 0 },
	{ 0x28, "TE040.bin", 0 },
	{ 0x29, "TE041.bin", 0 },
	{ 0x2a, "TE042.bin", 0 },
	{ 0x2b, "TE043.bin", 0 },
	{ 0x2c, "TE044.bin", 0 },
	{ 0x2d, "TE045.bin", 0 },
	{ 0x2e, "TE046.bin", 0 },
	{ 0x2f, "TE047.bin", 0 },
	{ 0x30, "TE048.bin", 0 },
	{ 0x31, "TE049.bin", 0 },
	{ 0x32, "TE050.bin", 0 },
	{ 0x33, "TE051.bin", 0 },
	{ 0x34, "TE052.bin", 0 },
	{ 0x35, "TE053.bin", 0 },
	{ 0x36, "TE054.bin", 0 },
	{ 0x37, "TE055.bin", 0 },
	{ 0x38, "TE056.bin", 0 },
	{ 0x39, "TE057.bin", 0 },
	{ 0x3a, "TE058.bin", 0 },
	{ 0x3b, "TE059.bin", 0 },
	{ 0x3c, "TE060.bin", 0 },
	{ 0x3d, "TE061.bin", 0 },
	{ 0x3e, "TE062.bin", 0 },
	{ 0x3f, "TE063.bin", 0 },
	{ 0x40, "TE064.bin", 0 },
	{ 0x41, "TE065.bin", 0 },
	{ 0x42, "TE066.bin", 0 },
	{ 0x43, "TE067.bin", 0 },
	{ 0x44, "TE068.bin", 0 },
	{ 0x45, "TE069.bin", 0 },
	{ 0x46, "TE070.bin", 0 },
	{ 0x47, "TE071.bin", 0 },
	{ 0x48, "TE072.bin", 0 },
	{ 0x49, "TE073.bin", 0 },
	{ 0x4a, "TE074.bin", 0 },
	{ 0x4b, "TE075.bin", 0 },
	{ 0x4c, "TE076.bin", 0 },
	{ 0x4d, "TE077.bin", 0 },
	{ 0x4e, "TE078.bin", 0 },
	{ 0x4f, "TE079.bin", 0 },
	{ 0x50, "TE080.bin", 0 },
	{ 0x51, "TE081.bin", 0 },
	{ 0x52, "TE082.bin", 0 },
	{ 0x53, "TE083.bin", 0 },
	{ 0x54, "TE084.bin", 0 },
	{ 0x55, "TE085.bin", 0 },
	{ 0x56, "TE086.bin", 0 },
	{ 0x57, "TE087.bin", 0 },
	{ 0x58, "TE088.bin", 0 },
	{ 0x59, "TE089.bin", 0 },
	{ 0x5a, "TE090.bin", 0 },
	{ 0x5b, "TE091.bin", 0 },
	{ 0x5c, "TE092.bin", 0 },
	{ 0x5d, "TE093.bin", 0 },
	{ 0x5e, "TE094.bin", 0 },
	{ 0x5f, "TE095.bin", 0 },
	{ 0x60, "TE096.bin", 0 },
	{ 0x61, "TE097.bin", 0 },
	{ 0x62, "TE098.bin", 0 },
	{ 0x63, "TE099.bin", 0 },
	{ 0x64, "TE100.bin", 0 },
	{ 0x65, "TE101.bin", 0 },
	{ 0x66, "TE102.bin", 0 },
	{ 0x67, "TE103.bin", 0 },
	{ 0x68, "TE104.bin", 0 },
	{ 0x69, "TE105.bin", 0 },
	{ 0x6a, "TE106.bin", 0 },
	{ 0x6b, "TE107.bin", 0 },
	{ 0x6c, "TE108.bin", 0 },
	{ 0x6d, "TE109.bin", 0 },
	{ 0x6e, "TE110.bin", 0 },
	{ 0x6f, "TE111.bin", 0 },
	{ 0x70, "TE112.bin", 0 },
	{ 0x71, "TE113.bin", 0 },
	{ 0x72, "TE114.bin", 0 },
	{ 0x73, "TE115.bin", 0 },
	{ 0x74, "TE116.bin", 0 },
	{ 0x75, "TE117.bin", 0 },
	{ 0x76, "TE118.bin", 0 },
	{ 0x77, "TE119.bin", 0 },
	{ 0x78, "TE120.bin", 0 },
	{ 0x79, "TE121.bin", 0 },
	{ 0x7a, "TE122.bin", 0 },
	{ 0x7b, "TE123.bin", 0 },
	{ 0x7c, "TE124.bin", 0 },
	{ 0x7d, "TE125.bin", 0 },
	{ 0x7e, "TE126.bin", 0 },
	{ 0x7f, "TE127.bin", 0 },
	{ 0x80, "TE128.bin", 0 },
	{ 0x81, "TE129.bin", 0 },
	{ 0x82, "TE130.bin", 0 },
	{ 0x83, "TE131.bin", 0 },
	{ 0x84, "TE132.bin", 0 },
	{ 0x85, "TE133.bin", 0 },
	{ 0x86, "TE134.bin", 0 },
	{ 0x87, "TE135.bin", 0 },
	{ 0x88, "TE136.bin", 0 },
	{ 0x89, "TE137.bin", 0 },
	{ 0x8a, "TE138.bin", 0 },
	{ 0x8b, "TE139.bin", 0 },
	{ 0x8c, "TE140.bin", 0 },
	{ 0x8d, "TE141.bin", 0 },
	{ 0x8e, "TE142.bin", 0 },
	{ 0x8f, "TE143.bin", 0 },
	{ 0x90, "TE144.bin", 0 },
	{ 0x91, "TE145.bin", 0 },
	{ 0x92, "TE146.bin", 0 },
	{ 0x93, "TE147.bin", 0 },
	{ 0x94, "TE148.bin", 0 },
	{ 0x95, "TE149.bin", 0 },
	{ 0x96, "TE150.bin", 0 },
	{ 0x97, "TE151.bin", 0 },
	{ 0x98, "TE152.bin", 0 },
	{ 0x99, "TE153.bin", 0 },
	{ 0x9a, "TE154.bin", 0 },
	{ 0x9b, "TE155.bin", 0 },
	{ 0x9c, "TE156.bin", 0 },
	{ 0x9d, "TE157.bin", 0 },
	{ 0x9e, "TE158.bin", 0 },
	{ 0x9f, "TE159.bin", 0 },
	{ 0xa0, "TE160.bin", 0 },
	{ 0xa1, "TE161.bin", 0 },
	{ 0xa2, "TE162.bin", 0 },
	{ 0xa3, "TE163.bin", 0 },
	{ 0xa4, "TE164.bin", 0 },
	{ 0xa5, "TE165.bin", 0 },
	{ 0xa6, "TE166.bin", 0 },
	{ 0xa7, "TE167.bin", 0 },
	{ 0xa8, "TE168.bin", 0 },
	{ 0xa9, "TE169.bin", 0 },
	{ 0xaa, "TE170.bin", 0 },
	{ 0xab, "TE171.bin", 0 },
	{ 0xac, "TE172.bin", 0 },
	{ 0xad, "TE173.bin", 0 },
	{ 0xae, "TE174.bin", 0 },
	{ 0xaf, "TE175.bin", 0 },
	{ 0xb0, "TE176.bin", 0 },
	{ 0xb1, "TE177.bin", 0 },
	{ 0xb2, "TE178.bin", 0 },
	{ 0xb3, "TE179.bin", 0 },
	{ 0xb4, "TE180.bin", 0 },
	{ 0xb5, "TE181.bin", 0 },
	{ 0xb6, "TE182.bin", 0 },
	{ 0xb7, "TE183.bin", 0 },
	{ 0xb8, "TE184.bin", 0 },
	{ 0xb9, "TE185.bin", 0 },
	{ 0xba, "TE186.bin", 0 },
	{ 0xbb, "TE187.bin", 0 },
	{ 0xbc, "TE188.bin", 0 },
	{ 0xbd, "TE189.bin", 0 },
	{ 0xbe, "TE190.bin", 0 },
	{ 0xbf, "TE191.bin", 0 },
	{ 0xc0, "TE192.bin", 0 },
	{ 0xc1, "TE193.bin", 0 },
	{ 0xc2, "TE194.bin", 0 },
	{ 0xc3, "TE195.bin", 0 },
	{ 0xc4, "TE196.bin", 0 },
	{ 0xc5, "TE197.bin", 0 },
	{ 0xc6, "TE198.bin", 0 },
	{ 0xc7, "TE199.bin", 0 },
	{ 0xc8, "TE200.bin", 0 },
	{ 0xc9, "TE201.bin", 0 },
	{ 0xca, "TE202.bin", 0 },
	{ 0xcb, "TE203.bin", 0 },
	{ 0xcc, "TE204.bin", 0 },
	{ 0xcd, "TE205.bin", 0 },
	{ 0xce, "TE206.bin", 0 },
	{ 0xcf, "TE207.bin", 0 },
	{ 0xd0, "TE208.bin", 0 },
	{ 0xd1, "TE209.bin", 0 },
	{ 0xd2, "TE210.bin", 0 },
	{ 0xd3, "TE211.bin", 0 },
	{ 0xd4, "TE212.bin", 0 },
	{ 0xd5, "TE213.bin", 0 },
	{ 0xd6, "TE214.bin", 0 },
	{ 0xd7, "TE215.bin", 0 },
	{ 0xd8, "TE216.bin", 0 },
	{ 0xd9, "TE217.bin", 0 },
	{ 0xda, "TE218.bin", 0 },
	{ 0xdb, "TE219.bin", 0 },
	{ 0xdc, "TE220.bin", 0 },
	{ 0xdd, "TE221.bin", 0 },
	{ 0xde, "TE222.bin", 0 },
	{ 0xdf, "TE223.bin", 0 },
	{ 0xe0, "TE224.bin", 0 },
	{ 0xe1, "TE225.bin", 0 },
	{ 0xe2, "TE226.bin", 0 },
	{ 0xe3, "TE227.bin", 0 },
	{ 0xe4, "TE228.bin", 0 },
	{ 0xe5, "TE229.bin", 0 },
	{ 0xe6, "TE230.bin", 0 },
	{ 0xe7, "TE231.bin", 0 },
	{ 0xe8, "TE232.bin", 0 },
	{ 0xe9, "TE233.bin", 0 },
	{ 0xea, "TE234.bin", 0 },
	{ 0xeb, "TE235.bin", 0 },
	{ 0xec, "TE236.bin", 0 },
	{ 0xed, "TE237.bin", 0 },
	{ 0xee, "TE238.bin", 0 },
	{ 0xef, "TE239.bin", 0 },
	{ 0xf0, "TE240.bin", 0 },
	{ 0xf1, "TE241.bin", 0 },
	{ 0xf2, "TE242.bin", 0 },
	{ 0xf3, "TE243.bin", 0 },
	{ 0xf4, "TE244.bin", 0 },
	{ 0xf5, "TE245.bin", 0 },
	{ 0xf6, "TE246.bin", 0 },
	{ 0xf7, "TE247.bin", 0 },
	{ 0xf8, "TE248.bin", 0 },
	{ 0xf9, "TE249.bin", 0 },
	{ 0xfa, "TE250.bin", 0 },
	{ 0xfb, "TE251.bin", 0 },
	{ 0xfc, "TE252.bin", 0 },
	{ 0xfd, "TE253.bin", 0 },
	{ 0xfe, "TE254.bin", 0 },
	{ 0xff, "TE255.bin", 0 },
	{ 0x100, "TE256.bin", 0 },
	{ 0x101, "TE257.bin", 0 },
	{ 0x102, "TE258.bin", 0 },
	{ 0x103, "TE259.bin", 0 },
	{ 0x104, "TE260.bin", 0 },
	{ 0x105, "TE261.bin", 0 },
	{ 0x106, "TE262.bin", 0 },
	{ 0x107, "TE263.bin", 0 },
	{ 0x108, "TE264.bin", 0 },
	{ 0x109, "TE265.bin", 0 },
	{ 0x10a, "TE266.bin", 0 },
	{ 0x10b, "TE267.bin", 0 },
	{ 0x10c, "TE268.bin", 0 },
	{ 0x10d, "TE269.bin", 0 },
	{ 0x10e, "TE270.bin", 0 },
	{ 0x10f, "TE271.bin", 0 },
	{ 0x110, "TE272.bin", 0 },
	{ 0x111, "TE273.bin", 0 },
	{ 0x112, "TE274.bin", 0 },
	{ 0x113, "TE275.bin", 0 },
	{ 0x114, "TE276.bin", 0 },
	{ 0x115, "TE277.bin", 0 },
	{ 0x116, "TE278.bin", 0 },
	{ 0x117, "TE279.bin", 0 },
	{ 0x118, "TE280.bin", 0 },
	{ 0x119, "TE281.bin", 0 },
	{ 0x11a, "TE282.bin", 0 },
	{ 0x11b, "TE283.bin", 0 },
	{ 0x11c, "TE284.bin", 0 },
	{ 0x11d, "TE285.bin", 0 },
	{ 0x11e, "TE286.bin", 0 },
	{ 0x11f, "TE287.bin", 0 },
	{ 0x120, "TE288.bin", 0 },
	{ 0x121, "TE289.bin", 0 },
	{ 0x122, "TE290.bin", 0 },
	{ 0x123, "TE291.bin", 0 },
	{ 0x124, "TE292.bin", 0 },
	{ 0x125, "TE293.bin", 0 },
	{ 0x126, "TE294.bin", 0 },
	{ 0x127, "TE295.bin", 0 },
	{ 0x128, "TE296.bin", 0 },
	{ 0x129, "TE297.bin", 0 },
	{ 0x12a, "TE298.bin", 0 },
	{ 0x12b, "TE299.bin", 0 },
	{ -1, 0, 0 }
};

// Address: 0x00038460
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Finds or creates the talk event with the id in the list; a new one is
// marked for reading, a known one is ready.
BOOL FileManager::initTalkEvent(UINT id) {
	TalkEventView * self = (TalkEventView *)this;
	TalkEventNode * previous = NULL;
	TalkEventNode ** link = &self->events;
	while (*link != NULL) {
		TalkEventNode * event = *link;
		if (event->id == id) goto found;
		link = &event->next;
		previous = event;
	}
	*link = (TalkEventNode *)operator new(sizeof(TalkEventNode));
	memset(*link, 0, sizeof(TalkEventNode));
	(*link)->id = -1;
	if (previous != NULL) {
		previous->next = *link;
		(*link)->prev = previous;
	}
found:
	self->talkEventId = id;
	if ((*link)->id != id) {
		(*link)->unread_MAYBE = 1;
		(*link)->id = id;
		self->talkEventId = id;
		self->language = g_Language.Get();
		self->loadStep_MAYBE = 0;
		self->state = 0;
		return TRUE;
	}
	self->state = 9;
	return TRUE;
}

// Address: 0x00038530
// Status: matching
// Builds a talk event from the contents of its file: a header, then the
// tables of each part of the talk for the five languages (the numbers of
// every part and line), then the texts of the language wanted. The texts of a
// line end with "$r"; the texts of the languages in front of the wanted one
// are skipped. The header word at +8 is stored in charBytes_MAYBE twice (the second
// store is the computed value).
// The original passes the file in eax (a static function of the object that a
// function of it calls).
// Source forms the bytes depend on: the header is read with *filePos++ and the section
// counts by a 5-step loop (unrolled by VC7); the 2-or-4 value is an if/else (VC7 turns it
// into sete/lea only after dead-store elimination, so the first store stays); `end` is
// declared once before the line loop, which carries it in a stack slot.
static void parseTalkEvent_LTCG(UINT * fileBuf, TalkEventNode * talkEvent, eLANGUAGE lang) {
	UINT * filePos = fileBuf;
	UINT i;
	UINT j;
	UINT k;
	talkEvent->language = lang;
	talkEvent->headerWord0_MAYBE = *filePos++;
	talkEvent->headerWord1_MAYBE = *filePos++;
	talkEvent->charBytes_MAYBE = *filePos++;
	if (lang == eLANGUAGE_JA) {
		talkEvent->charBytes_MAYBE = 4;
	} else {
		talkEvent->charBytes_MAYBE = 2;
	}
	talkEvent->flags = *filePos++;
	for (i = 0; i < 5; i++) {
		talkEvent->sectionCount[i] = *filePos++;
	}
	for (i = 0; i < 5; i++) {
		if (talkEvent->sectionCount[i] > 0) {
			talkEvent->lineCounts[i] = (UINT *)operator new(talkEvent->sectionCount[i] * 4);
			for (j = 0; j < talkEvent->sectionCount[i]; j++) {
				talkEvent->lineCounts[i][j] = *filePos++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (talkEvent->sectionCount[i] > 0) {
			talkEvent->lineValuesA_MAYBE[i] = (UINT *)operator new(talkEvent->sectionCount[i] * 4);
			for (j = 0; j < talkEvent->sectionCount[i]; j++) {
				talkEvent->lineValuesA_MAYBE[i][j] = *filePos++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (talkEvent->sectionCount[i] > 0) {
			talkEvent->lineValuesB_MAYBE[i] = (UINT *)operator new(talkEvent->sectionCount[i] * 4);
			for (j = 0; j < talkEvent->sectionCount[i]; j++) {
				talkEvent->lineValuesB_MAYBE[i][j] = *filePos++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (talkEvent->sectionCount[i] > 0) {
			talkEvent->lineValuesC_MAYBE[i] = (UINT *)operator new(talkEvent->sectionCount[i] * 4);
			for (j = 0; j < talkEvent->sectionCount[i]; j++) {
				talkEvent->lineValuesC_MAYBE[i][j] = *filePos++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (talkEvent->sectionCount[i] > 0) {
			talkEvent->lineValuesD_MAYBE[i] = (UINT *)operator new(talkEvent->sectionCount[i] * 4);
			for (j = 0; j < talkEvent->sectionCount[i]; j++) {
				talkEvent->lineValuesD_MAYBE[i][j] = *filePos++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (talkEvent->sectionCount[i] > 0) {
			talkEvent->delays[i] = (UINT **)operator new(talkEvent->sectionCount[i] * 4);
			for (j = 0; j < talkEvent->sectionCount[i]; j++) {
				talkEvent->delays[i][j] = (UINT *)operator new(talkEvent->lineCounts[i][j] * 4);
				for (k = 0; k < talkEvent->lineCounts[i][j]; k++) {
					talkEvent->delays[i][j][k] = *filePos++;
				}
			}
		}
	}
	char * text = (char *)filePos;
	for (i = 0; i < (UINT)lang; i++) {
		for (j = 0; j < talkEvent->sectionCount[i]; j++) {
			for (k = 0; k < talkEvent->lineCounts[i][j]; k++) {
				while (!(text[0] == '$' && text[1] == 'r')) text++;
				text += 2;
			}
		}
	}
	char * end = text;
	talkEvent->lines = (char **)operator new(talkEvent->sectionCount[lang] * 4);
	for (i = 0; i < talkEvent->sectionCount[lang]; i++) {
		k = 0;
		for (;;) {
			if (end[0] == '$' && end[1] == 'r') {
				end += 2;
				k++;
				if (k >= talkEvent->lineCounts[lang][i]) break;
			}
			end++;
		}
		UINT size = end - text + 1;
		talkEvent->lines[i] = (char *)operator new(size);
		memcpy(talkEvent->lines[i], text, size);
		talkEvent->lines[i][size - 1] = '\0';
		text = end;
	}
}

// Address: 0x00038860
// Status: matching
UINT getTalkEventMappingIndex(UINT id) {
	UINT index = 0;
	while (talkEventMapping[index].id != -1) {
		if (id == (UINT)talkEventMapping[index].id) return index;
		index++;
	}
	return 0;
}

// Address: 0x00038890
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this, a head pointer local that only renumbers temporaries, and the camera file walked at raw byte offsets)
// Reads the text of a talk event (D:\Media\Event\TalkEvent\<file>), then the
// camera animations (TalkCam.bin). States 5 to 8 do nothing.
BOOL FileManager::readTalkEvent() {
	TalkEventView * self = (TalkEventView *)this;
	char path[260];
	// The head pointer local only renumbers VC7's temporaries: without it the animation
	// read of state 4 takes the base/index order [edi+eax] instead of [eax+edi].
	TalkEventNode ** head = &self->events;
	TalkEventNode ** link = head;
	for (TalkEventNode * event = *link; event != NULL && event->id != self->talkEventId; event = *link) {
		link = &event->next;
	}
	switch (self->state) {
	case 0: {
		char * filename = talkEventMapping[getTalkEventMappingIndex(self->talkEventId)].filename;
		if (filename == NULL) goto done;
		strcpy(path, "D:\\Media\\Event\\TalkEvent\\");
		strcat(path, filename);
		if (this->BeginReadFromPath(path, &self->eventFileBuf)) {
			self->state = 1;
		}
		break;
	}
	case 1:
		if (this->CacheHeldFile()) {
			parseTalkEvent_LTCG((UINT *)self->eventFileBuf, *link, (eLANGUAGE)self->language);
			VirtualFree(self->eventFileBuf, 0, MEM_RELEASE);
			self->eventFileBuf = NULL;
			goto done;
		}
		break;
	case 2:
		self->loadFrame_MAYBE = 0;
		self->loadStep_MAYBE = 2;
		self->state = 3;
		return FALSE;
	case 3:
		if (this->BeginReadFromPath("D:\\Media\\Event\\TalkEvent\\TalkCam.bin", &(*link)->camFile)) {
			self->state = 4;
			return FALSE;
		}
		break;
	case 4:
		if (this->CacheHeldFile()) {
			BYTE * block = (BYTE *)(*link)->camFile + 0x10;
			for (int i = 0; i < 4; i++) {
				BYTE * cursor = block;
				block += 0x20;
				(*link)->anims[i] = block + 0x18;
				RelocateCameraMotion((*link)->anims[i]);
				BYTE * input = (BYTE *)(*link)->camFile + *(UINT *)(block + 4) + *(UINT *)cursor;
				(*link)->animInputs[i] = input + 0x18;
				block = (BYTE *)(*link)->camFile + *(UINT *)(input + 4) + *(UINT *)cursor;
			}
			self->state = 9;
			return FALSE;
		}
		break;
	case 9:
		(*link)->mappingValue_MAYBE = talkEventMapping[getTalkEventMappingIndex(self->talkEventId)].field2_0x8;
		(*link)->unread_MAYBE = 0;
		return TRUE;
	}
	return FALSE;
done:
	self->state = 2;
	return FALSE;
}

// Address: 0x00038B10
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Whether the talk event has been read (dereferences the event even when
// there is none).
BOOL FileManager::checkTalkEvent(UINT id) {
	TalkEventView * self = (TalkEventView *)this;
	TalkEventNode ** link = &self->events;
	for (TalkEventNode * event = *link; event != NULL && event->id != (int)id; event = *link) {
		link = &event->next;
	}
	return (*link)->unread_MAYBE == 0;
}

// Address: 0x00038B50
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// The talk event with the id (NULL when skipResult_MAYBE is set).
void * FileManager::getTalkEvent(UINT id, BOOL skipResult_MAYBE, DWORD z) {
	TalkEventView * self = (TalkEventView *)this;
	TalkEventNode ** link = &self->events;
	for (TalkEventNode * event = *link; event != NULL && event->id != (int)id; event = *link) {
		link = &event->next;
	}
	if (skipResult_MAYBE != 0) {
		return NULL;
	}
	return *link;
}

// Address: 0x00038B90
// Status: matching
// Quality: stand-in (the manager's members reached through a view struct cast over this)
// Frees a talk event and its tables and takes it out of the list.
void FileManager::freeTalkEvent(UINT id) {
	TalkEventView * self = (TalkEventView *)this;
	TalkEventNode ** link = &self->events;
	for (TalkEventNode * found = *link; found != NULL && found->id != (int)id; found = *link) {
		link = &found->next;
	}
	TalkEventNode * event = *link;
	if (event == NULL) {
		return;
	}
	if (event->camFile != NULL) {
		VirtualFree(event->camFile, 0, MEM_RELEASE);
		event->camFile = NULL;
	}
	if (event->lines != NULL) {
		UINT i;
		for (i = 0; i < event->sectionCount[event->language]; i++) {
			if (event->lines[i] != NULL) {
				operator delete(event->lines[i]);
			}
		}
		operator delete(event->lines);
	}
	UINT i;
	for (i = 0; i < 5; i++) {
		if (event->delays[i] != NULL) {
			for (UINT j = 0; j < event->sectionCount[i]; j++) {
				if (event->delays[i][j] != NULL) {
					operator delete(event->delays[i][j]);
				}
			}
			operator delete(event->delays[i]);
		}
	}
	for (i = 0; i < 5; i++) {
		if (event->lineValuesD_MAYBE[i] != NULL) {
			operator delete(event->lineValuesD_MAYBE[i]);
		}
	}
	for (i = 0; i < 5; i++) {
		if (event->lineValuesC_MAYBE[i] != NULL) {
			operator delete(event->lineValuesC_MAYBE[i]);
		}
	}
	for (i = 0; i < 5; i++) {
		if (event->lineValuesB_MAYBE[i] != NULL) {
			operator delete(event->lineValuesB_MAYBE[i]);
		}
	}
	for (i = 0; i < 5; i++) {
		if (event->lineValuesA_MAYBE[i] != NULL) {
			operator delete(event->lineValuesA_MAYBE[i]);
		}
	}
	for (i = 0; i < 5; i++) {
		if (event->lineCounts[i] != NULL) {
			operator delete(event->lineCounts[i]);
		}
	}
	if (event->next != NULL) {
		event->next->prev = event->prev;
	}
	if (event->prev != NULL) {
		event->prev->next = event->next;
	}
	TalkEventNode * head = self->events;
	if (head->next != NULL) {
		if (event == head) {
			TalkEventNode * next = event->next;
			operator delete(event);
			self->events = next;
			return;
		}
	}
	if (head->next == NULL && event == head) {
		operator delete(event);
		self->events = NULL;
		return;
	}
	operator delete(event);
}
