/* JSRF Decompilation: JSRF/GraffitiEditor.cpp
Object 0x001244E0-0x00124B1F: the graffiti editor action CGraffitiEditor (vtable 0x001DA2C0): its constructor,
destructor, the helpers from 0x001247F0 and the scalar deleting destructor 0x00124B00 (slot 0), with the tag
names, the default tags and the tag files the editor reads. DrawListDefault and Exec0Default are the next
object's (CGraffitiEditor).

Edge evidence. The constructor 0x001244E0 and destructor 0x00124700 share the handler 0x0018A1D8, a copy of
CGraffitiTagBoard's 0x0018A1B8, so the two are in an object of their own. The members of CGraffitiMenu ahead of
the constructor are another object (GraffitiTagEdit): their constants (0.2 and -0.05f, of InputTurn and InputMove)
lie in the image ahead of the strings of the tag names, which are data of this object and come out first in it,
and the vtable behind them.
*/

#include "GraffitiTagEdit.hpp"
#include "Language.hpp"

// Address: 0x001244E0
// Status: matching
// Allocates the work buffers, prepares the textures of the menu, reads the selected tags of the
// first player from the save data into the menu and keeps a copy of those of all four.
CGraffitiEditor::CGraffitiEditor(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->m_ActFlag = (eACTFLAG)(this->m_ActFlag | 0x20);
	this->state = 0;
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	g_tagBufferSS = (WORD *)operator new(0x8000);
	g_tagBufferS = (WORD *)operator new(0x8000);
	g_tagBufferM = (WORD *)operator new(0x40000);
	g_tagBufferL = (WORD *)operator new(0x40000);
	g_tagBufferXL = (WORD *)operator new(0x80000);
	menu->CreateTextures();
	menu->CreateSizeQuads();
	menu->CreateRowQuads();
	g_lpActMan->SetGlobal((eGLOBAL)0x1C8, 1);
	menu->tags[0].selected[0] = g_SaveData.GetSelectedTag(0, eTAGTYPE_SS, FALSE);
	menu->tags[0].selected[1] = g_SaveData.GetSelectedTag(0, eTAGTYPE_S, FALSE);
	menu->tags[0].selected[2] = g_SaveData.GetSelectedTag(0, eTAGTYPE_M, FALSE);
	menu->tags[0].selected[3] = g_SaveData.GetSelectedTag(0, eTAGTYPE_L, FALSE);
	menu->tags[0].selected[4] = g_SaveData.GetSelectedTag(0, eTAGTYPE_XL, FALSE);
	menu->tags[0].custom[0] = g_SaveData.GetCustomTagSelected(0, eTAGTYPE_SS, FALSE);
	menu->tags[0].custom[1] = g_SaveData.GetCustomTagSelected(0, eTAGTYPE_S, FALSE);
	menu->tags[0].custom[2] = g_SaveData.GetCustomTagSelected(0, eTAGTYPE_M, FALSE);
	menu->tags[0].custom[3] = g_SaveData.GetCustomTagSelected(0, eTAGTYPE_L, FALSE);
	menu->tags[0].custom[4] = g_SaveData.GetCustomTagSelected(0, eTAGTYPE_XL, FALSE);
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 5; j++) {
			this->tags[i].selected[j] = menu->tags[i].selected[j];
			this->tags[i].custom[j] = menu->tags[i].custom[j];
		}
	}
}

// Address: 0x00124700
// Status: matching
// Frees the work buffers and releases the textures of the menu.
CGraffitiEditor::~CGraffitiEditor() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (g_tagBufferSS != NULL) {
		operator delete(g_tagBufferSS);
		g_tagBufferSS = NULL;
	}
	if (g_tagBufferS != NULL) {
		operator delete(g_tagBufferS);
		g_tagBufferS = NULL;
	}
	if (g_tagBufferM != NULL) {
		operator delete(g_tagBufferM);
		g_tagBufferM = NULL;
	}
	if (g_tagBufferL != NULL) {
		operator delete(g_tagBufferL);
		g_tagBufferL = NULL;
	}
	if (g_tagBufferXL != NULL) {
		operator delete(g_tagBufferXL);
		g_tagBufferXL = NULL;
	}
	menu->FreeTextures();
	menu->ReleaseSizeQuads();
	menu->ReleaseRowQuads();
}

// Address: 0x001247F0
// Status: matching
// Every case has its own write and close; VC7 counts those uses of the handle before it merges the copies, so the handle
// takes esi.
// Writes the buffer of one of the five tag sizes to its file.
BOOL CGraffitiEditor::WriteTagFile(int size) {
	if (size <= 4 && size >= 0) {
		HANDLE file = CreateFile(g_tagFiles[size].path, GENERIC_WRITE, FILE_SHARE_WRITE, NULL, 4, 0x80, NULL);
		if (file != INVALID_HANDLE_VALUE) {
			DWORD written;
			switch (size) {
			case 0:
				if (WriteFile(file, g_tagBufferSS, g_tagBufferSizes[0], &written, NULL)) {
					CloseHandle(file);
					return TRUE;
				}
				break;
			case 1:
				if (WriteFile(file, g_tagBufferS, g_tagBufferSizes[1], &written, NULL)) {
					CloseHandle(file);
					return TRUE;
				}
				break;
			case 2:
				if (WriteFile(file, g_tagBufferM, g_tagBufferSizes[2], &written, NULL)) {
					CloseHandle(file);
					return TRUE;
				}
				break;
			case 3:
				if (WriteFile(file, g_tagBufferL, g_tagBufferSizes[3], &written, NULL)) {
					CloseHandle(file);
					return TRUE;
				}
				break;
			case 4:
				if (WriteFile(file, g_tagBufferXL, g_tagBufferSizes[4], &written, NULL)) {
					CloseHandle(file);
					return TRUE;
				}
				break;
			}
		}
	}
	return FALSE;
}

// Address: 0x001248C0
// Status: matching
// Shows the tags of the current size that the player has collected (list entries 0x19-0x34).
void CGraffitiEditor::ShowCollectedTags() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (menu->tagType != 5) {
		for (int i = 0; i < 28; i++) {
			if (g_SaveData.GetSoulCollectedByType((eTAGTYPE)menu->tagType, i) == TRUE) {
				menu->listShown[0x19 + i] = TRUE;
			}
		}
	}
}

// Address: 0x00124910
// Status: matching
// Shows the used parts of the current page of a custom tag (list entries 0x37-0x52).
void CGraffitiEditor::ShowUsedParts() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	int row = menu->page * 28;
	for (int i = 0; i < 28; i++) {
		if (menu->slotGood[row + i] != 0) {
			menu->listShown[0x37 + i] = TRUE;
		}
	}
}

// Address: 0x00124950
// Status: matching
// Draws the name of the selected tag.
void CGraffitiEditor::DrawTagName(float alpha) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	D3DCOLOR colour;
	if (alpha >= 1.0f) {
		colour = 0xFFFFFFFF;
	} else {
		colour = ((int)(alpha * 255.0f) << 24) | 0xFFFFFF;
	}
	switch ((UINT)g_Language.Get()) {
	case eLANGUAGE_JA:
		drawTextEx(240.0f, 172.0f, 1.0f, colour, 0.8f, 0.8f, tagNames_ja[menu->tagIndex]);
		break;
	case eLANGUAGE_EN:
	case eLANGUAGE_FR:
	case eLANGUAGE_DE:
	case eLANGUAGE_ES:
	case 5:
		drawTextEx(240.0f, 172.0f, 1.0f, colour, 0.9f, 0.8f, tagNames_en[menu->tagIndex]);
		break;
	}
}

// Address: 0x00124A00
// Status: matching
// Draws the message of the editor's state.
void CGraffitiEditor::DrawEditorMessage() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	int state = this->state;
	if (state == 0) {
		return;
	}
	D3DCOLOR colour;
	if (menu->alpha >= 1.0f) {
		colour = 0xFFFFFFFF;
	} else {
		colour = ((int)(menu->alpha * 255.0f) << 24) | 0xFFFFFF;
	}
	switch (state) {
	case 2:
	case 9:
	case 0x15:
		drawTextEx(48.0f, 378.0f, 1.0f, colour, 0.8f, 0.8f, g_pageCaptionRows[g_Language.Get()][menu->tagType]);
		break;
	case 3:
	case 10:
	case 11:
	case 12:
	case 0x12:
		drawTextEx(48.0f, 378.0f, 1.0f, colour, 0.8f, 0.8f, g_pageCaptionRows[g_Language.Get()][7]);
		break;
	case 4:
		drawTextEx(48.0f, 378.0f, 1.0f, colour, 0.8f, 0.8f, g_pageCaptionRows[g_Language.Get()][8]);
		break;
	}
}

// Address: 0x00124B00
// Status: matching
// CGraffitiEditor::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00226F40
char * tagNames_ja[140] = {
	"\203J\203C\203e\203\223\203K\203g\203}\203b\203^\203g\203L",
	"\203V\203\203\203J\203V\203\203\203J\203u\203V\203\205\201[",
	"\203w\203C\203Y",
	"\203j\203\205\201[\203X\203e\203C\203\213\203X\203v\203\211\203b\203V\203\205",
	"\203Z\203C\203M\203\212\201[\203_\201[\203J\203\200",
	"\203t\203N\203\215\203E",
	"\203\\\203\214\203n\203V\203}\203b\203e\203I\203C\203e\203N\203_\203T\203C",
	"\203G\203X\203I",
	"\203A\201[\203\213",
	"\203^\203O\203C\203\223\203O",
	"\203\206\203j\203R\201[\203\223",
	"\203X\203N\203\212\201[\203~\203\223",
	"\203n\203\223\203j\203\203\203A\203\223\203O\203\212\201[",
	"\203R\203\214\203J\203\211\203_\203\223\203_\203\223\203f\203J\203N\203i\203\213",
	"\203o\203C\203I\203\214\203b\203g",
	"\203T\203\201\203L\203o",
	"\203h\203\223\203T\203u\203\215\201[\203`\203\207",
	"\203N\203\212\201[\203\223\203X\203^\203C\203\213",
	"\203L\203\205\201[\203u\203{\201[\203\223",
	"\203[\203\215\203r\201[\203g",
	"\203^\203C\203\210\203E\203g\203s\203G\203\215\203m\203~\203N\203X\203`\203\203\201[",
	"\203G\203X\203G\203C\203`",
	"\203X\203s\203\223",
	"\203G\203X\203g\203W\201[\203g\203s\201[\203m\203g\203D\203\212\201[",
	"\203|\203C\203Y\203\223\203W\203\203\203\200",
	"\203o\203@\201[\203\200",
	"\203f\203B\203{\201[\203e\203b\203h\203g\203D\201[\203\206\201[",
	"\203O\203\211\203C\203\223\203h\203R\201[\203\223",
	"\203w\203C\203Y",
	"\203\201\203\211\203\201\203\211\203{\203\204\203{\201[\203\204",
	"\203\217\203C\203\213\203h\203~\203X\203e\203B",
	"\203V\203\205\203\212\203\223\203v\203Z\203C\203W\203\223",
	"\203M\203W\203\223\203J\203T\203\214\203^\203c\203m\203m\203X\203}\203L",
	"\203\215\203b\203N\203V\203`\203\203\203E\203\217\203\210\203\223",
	"\203t\201[\203\213\203}\201[\203N",
	"\203\214\203b\203h\203}\203X\203^\201[\203h",
	"\203\217\203C\203G\203\200",
	"\203`\203\207\203\223\203}\203Q\203b\203e\203h\203E\203\210",
	"\203E\203V\203m\203A\203^\203}\203m\203z\203l",
	"\203V\203\205\203~\203n\203K\201[\203f\203j\203\223\203O",
	"\203g\203\223\203r\203j\203A\203u\203\211\203A\203Q",
	"\203\\\203\214\203n\203`\203\207\203b\203g\203C\203J\203\223\203i",
	"\203V\203m\203r\203m\203I\203L\203e",
	"\203J\203\223\203Z\203\223\203\212\203\207\203N\203c\203\210\203V\203I\201[\203s\201[\203G\203k",
	"\203\204\203L\203u\203^",
	"\203L\203\205\201[\203o\203\223\203I\203\204\203W",
	"\203E\203F\203\213\203C\203b\203c\203I\201[\203o\201[",
	"\203[\203\215\203r\201[\203g",
	"\203E\203B\203O\203^\203O",
	"\203\211\203b\203L\201[\203n\203j\203G\203\213",
	"\203\212\203G\203\212\203G\203h\203\215\203b\203v",
	"\203`\203\207\203E\203S\203E\203L\203\223\203X\201[\203p\201[\203Y\203m\203E",
	"\203|\203C\203Y\203\223\203W\203\203\203\200",
	"\203L\203P\203\223\203h\203X\203p\201[\203G\203X\203L\203\205\203E",
	"\203E\203Q\203D\203V\203\205\203\213\201[\203\200",
	"\203}\203C\203\210\203}\203C\203\210\203m\203f\203L\203S\203g",
	"\203\\\203R\203`\203\207\203b\203g\203h\203C\203e\201[",
	"\203w\203C\203Y",
	"\203K\203E\203K\203E\203S\203u\203b",
	"\203S\201[\203\213\203h\203M\203\207\203L\203\223\203t\203B\203b\203V\203\205",
	"\203|\203\223\203v\203A\203E\203g",
	"\203r\201[\203r\201[\203X\203^\201[",
	"\203E\203c\203N\203V\203C\203{\203f\203B\203\211\203C\203\223",
	"\203z\203m\203I\203m\203A\203t\203\215\203o\203\223\203`\203\207\201[",
	"\203w\203C\203Y",
	"\203O\203\213\203O\203\213\203V\203\205\203r\203r\201[\203\223",
	"\203w\203C\203Y",
	"\203j\203\203\203\223\203R\203g\203C\203b\203V\203\207\203j\203s\203J\203s\203J",
	"\203A\203b\203g\203\223\203_",
	"\203t\203\212\203_\203V\203w",
	"\203e\203b\203N",
	"\203`\203\205\203E\203V\203\203\203V\203}\203V\203\207",
	"\203e\203\223\203^\203J\203N\203E\203}\203R\203G\203\213\203A\203L",
	"\203X\203\211\203C\203\200\203{\203C\203X",
	"\203[\203\215\203r\201[\203g",
	"\203W\203\203\203}\203V\203i\203C\203f\203I\203l\203K\203C",
	"\203\206\201[\203A\201[\203\213\203G\203X",
	"\203|\203C\203Y\203\223\203W\203\203\203\200",
	"\203f\203B\201[\203t\203@\203\223",
	"\203x\203F\203C\203B\203u\203D\201[\203}\203@\201[\201[\203\223",
	"\203\215\203b\203N\203_\203}\203V\203C\203A\203t\203\214\203\213\203O\203\211\203t\203e\203B",
	"\203A\203J\203S\203m\203^\203}\203V\203C\203q\203\203\203N\203}\203f",
	"\203o\203u\203\213\203\214\203^\201[\203Y",
	"\203\201\203C\203h",
	"\203R\203X\203\202\203\222\203J\203\223\203W\203\213",
	"\203J\203W\203\205\201[\203n\223\361\203p\201[\203Z\203\223\203g\203f\203}\203\223\203^\203\223",
	"\203\212\201[\203[\203\223\203g\203i\203K\203\201",
	"\203W\203\203\203X\203g\203\211\203C\203N\203U\203b\203g",
	"\203A\203\214\203g\203A\203\214\203\222\203n\203i\203\214\203i\203C\203\210\203E\203j",
	"\203[\203\215\203r\201[\203g",
	"\203|\203C\203Y\203\223\203W\203\203\203\200",
	"\203V\203l\203V\203l\203_\203\223",
	"\203u\203\214\203C\203Y",
	"\203`\203\207\203b\203g\203\\\203R\203}\203f\203C\203b\203e\203L\203}\203X",
	"\203C\203J\203C\203w\203m\203A\203i",
	"\203`\203J\203Z\203J\203C",
	"\203R\203\217\203C\203R\203\217\203C",
	"\203h\203R\203j\203f\203\202\203J\203N\203\210",
	"\203\\\203j\203b\203N\203G\203\223\203J\203N\203R\203E\203Q\203L",
	"\203J\203\211\203T\203\217\203Q\203\223\203J\203C",
	"\203o\203\223\203r\203B\201[\203N\203\211\203V\203\205\203T\203\223\203_\201[\203n\203i\203R",
	"\203\201\203j\203n\203c\203J\203i\203C\203K\203i\203j\203J\203c\203\210\203\\\203E",
	"\203n\203`\203\205\203E\203\213\203C\203P\203C\203W\203\223\203\213\203C",
	"\203c\203I\201[\203O",
	"\203m\201[\203N\203\212\203A\203A\203E\203g",
	"\203R\203\223\203v\203\214\203b\203N\203X\203u\203\211\203b\203N",
	"\203C\203\223\203h",
	"\203`\201[\203Y",
	"\203t\203@\203b\203g\203r\201[\203c",
	"\203Z\203\213",
	"\203_\201[\203E\203B\203\223",
	"\203p\203\217\201[\203A\203b\203v",
	"\203X\203y\201[\203X\203\215\201[\203h\203X\203^\201[",
	"\203`\203\203\203C\203i\203V\203\223\203h\203\215\201[\203\200",
	"\203w\203C\203Y",
	"\203A\203\223\203h\203\215\203\201\203_",
	"\203`\203\213\203`\203\213\203s\201[\203X\203t\203\213",
	"\203S\203b\203c\203C\203A\203S\203K\203G\203\214\203K\203\223\203g",
	"\203g\201[\203L\203\207\201[\203f\203\223\203g\201[",
	"\203[\203\215\203r\201[\203g",
	"\203M\203U\203M\203U\203m\203_\203\223\203y\203\223",
	"\203|\203R\203|\203R\203V\203^\203J\203\223\203W\203f",
	"\203C\201[\203u\203\213",
	"\203n\203W\203}\203\213\203g\203L\203m\203A\203c\203T",
	"\203|\203C\203Y\203\223\203W\203\203\203\200",
	"\203G\203N\203^",
	"\203R\203Y",
	"\203V\203[\203\223\203m\203`\203J\203\211\203\222\203q\203\207\203E\203Q\203\223",
	"\203g\203\211\203\223\203X\203y\203A\203\214\203\223\203c",
	"\203E\203\213\203g\203\211\203{\203b\203N\203X",
	"\203\201\203K\203\215",
	"\203\211\203u\203D\203\223\203u\203D\203\223",
	"\203_\203C\203X\203P\203C",
	"\203\211\203b\203h",
	"\203Z\203C\203\213\203c\201[",
	"\203e\203B\201[\203G\203t\203A\203C\203G\203C\203`",
	"\203`\203\213\203`\203\213\203s\201[\203X\203t\203\213",
	"\203w\203\212\203E\203\200",
	"\203X\201[\203p\201[\203\202\203^\201[\203h",
	"\203C\203^\203N\203e\203\202\203K\203}\203\223"
};

// Address: 0x00227170
char * tagNames_en[140] = {
	"When spinning stops...",
	"Shake Shake",
	"Haze",
	"Newstailsblush",
	"Heroine GUM",
	"owl",
	"Please leave it",
	"SO",
	"R",
	"Taggin'",
	"Unicorn",
	"Screamin'",
	"Evil Anger",
	"Getting Bigger and Bigger",
	"Violet",
	"Shirk bite",
	"Donzaburocho",
	"Clean Style",
	"Caboom ",
	"Zero Beat",
	"Mixture of clown and sun",
	"SH ",
	"Spin",
	"Estgeetbeenotry",
	"Poison Jam",
	"Balm",
	"Devoted to you",
	"Grind Corn",
	"Haze",
	"Small Flamin' Fire ",
	"Wild Mysty",
	"Shrimpy Alien ",
	"Personified Coiled Dragon  ",
	"I'm gonna lock you up, baby!",
	"Fool Mark",
	"Red Masterd",
	"YM",
	"How do you like the Samurai Hair?  ",
	"Cow's Head bone",
	"My hobby is gardening",
	"A piece of Fried Bean Curd",
	"That's not good...",
	"Silent Laws",
	"Easily Infected OPN",
	"Burnt Pig",
	"Cuban guy",
	"Well, it's over",
	"Zero Beat",
	"Wig Tag",
	"Lucky Honeyel",
	"Rie Rie Drop",
	"Super Metalic Brain ",
	"Poison Jam",
	"Super Dangerous Level",
	"Ugesh Room",
	"Every Nite Affair",
	"Can you screw over, please? ",
	"Haze",
	"GawlGawlGobb",
	"Golden Gold Fish",
	"Pump Out",
	"BB Star",
	"Gorgeous bodyline ",
	"Flamin' Afro-Hair Boss",
	"Haze",
	"Spinnin'",
	"Haze",
	"Shiny Kitty Cat ",
	"Oh, it is flying!",
	"Back to the beginning",
	"Tech",
	"Wanna get an injection? ",
	"High Up in the Autum Sky ",
	"Slime Voice",
	"Zero Beat",
	"Please leave me alone",
	"URS",
	"Poison Jam",
	"D-Fan",
	"BaayBoooomMaaaan ",
	"Graffiti with full of rock souls ",
	"One's soul never changes ",
	"Bubble Letters ",
	"Free 3DWildStyle M4DE graffiti",
	"I can feel the cosmic world. ",
	"Full with 2% fruit concentrated",
	"Long Slicked-back hair",
	"Just like that",
	"Don't put those two apart",
	"Zero Beat",
	"Poison Jam",
	"Die Die Bomb ",
	"Blaze",
	"Will be right back ",
	"Ikaihe no Ana ",
	"Underground World ",
	"Scary!",
	"Draw free ",
	"Sonic",
	"Karasawa Genkai",
	"Banbi Crash Thunder Hanako",
	"Small, but looks tough",
	"Reptiles-like Human Spicies ",
	"Zwerg",
	"No Clear Out",
	"Complex Black ",
	"Indo",
	"Cheez",
	"Fat Beats ",
	"Cell ",
	"Darwin ",
	"Powered Up",
	"Space Road Star",
	"China Syndrome",
	"Haze",
	"Andromeda",
	"Tiltil Peaceful",
	"Tough yet elegant looking jaw",
	"Tokyo Traditions",
	"Zero Beat",
	"Bumpy Surface",
	"Make it look like bubbly kind",
	"Evil ",
	"Burining Hot feeling ",
	"Poison Jam",
	"Ecta",
	"Coz",
	"Express the Natural Power",
	"trans parents",
	"Ultra Box",
	"Megaro",
	"Loven Boom ",
	"DiceK",
	"Rad",
	"Sail2",
	"TFIH",
	"Tiltil Peaceful",
	"Helium",
	"Super Motored ",
	"Painkiller"
};

// Address: 0x002273A0
DWORD g_saveBlockSizes_MAYBE[6] = {
	0x80, 0x80, 0x200, 0x200, 0x400, 0
};

// Address: 0x002273B8
int g_defaultTags[5] = { 0, 0x1c, 0x38, 0x54, 0x70 };

// Address: 0x002273CC
DWORD g_saveVersion_MAYBE[1] = { 1 };

// Address: 0x002273D0
DWORD g_saveFileEntries_MAYBE[15] = {
	0x1d, 0x39, 0x55, 0x71, 2, 0x1e,
	0x3a, 0x56, 0x72, 3, 0x1f, 0x3b,
	0x57, 0x73, (DWORD)"\\save.dat"
};

// Address: 0x0022740C
DWORD g_tagBufferSizes[5] = {
	0x8000, 0x8000, 0x40000, 0x40000, 0x80000
};

// Address: 0x00227420
GraffitiTagFile g_tagFiles[5] = {
	{ "Z:\\Media\\Mark\\DEFAULT\\GRF_S_SS.1P", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
	{ "Z:\\Media\\Mark\\DEFAULT\\GRF_S__S.1P", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
	{ "Z:\\Media\\Mark\\DEFAULT\\GRF_S__M.1P", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
	{ "Z:\\Media\\Mark\\DEFAULT\\GRF_S__L.1P", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
	{ "Z:\\Media\\Mark\\DEFAULT\\GRF_S_XL.1P", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } }
};

// Address: 0x00258F74
WORD * g_tagBufferSS = 0;

// Address: 0x00258F78
WORD * g_tagBufferS = 0;

// Address: 0x00258F7C
WORD * g_tagBufferM = 0;

// Address: 0x00258F80
WORD * g_tagBufferL = 0;

// Address: 0x00258F84
WORD * g_tagBufferXL = 0;
