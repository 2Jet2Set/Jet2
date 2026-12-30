/* The action that plays a talk event: loads its file, shows the lines with the speaker's name, plays the sound and
moves the player camera */

#include <string.h>
#include "CTalkEvent.hpp"
#include "../Event/CFadeManager.hpp"
#include "../Files/Files.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Hud/CMessageWindowManager.hpp"
#include "../Menu/ScreenBars.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../Core/TickRate.hpp"

void SampleCameraAnimSmooth(const CameraBlock * in, CameraAnim * anim, float frame, CameraBlock * out);   // CEventCamera.cpp

// How much of a frame PlaceCamera advances its animation: a tick's share, or a whole frame (Exec1Default)
static float s_cameraStep = 1.0f;

// Sound and parameter per text id, -1 for none
struct TalkCharacterSound {
	int sound;
	int param;
};

extern const TalkCharacterSound g_talkCharacterSounds[45];
extern const int g_talkWindows[6];

// Address: 0x0020C768
// Camera offsets per camera set
static TalkCameraSet g_talkCameraSets[4] = {
	{ { 0, 1, 2, 1 }, { -3.963399887084961f, 15.0f, 0.0f }, { 0.0f, 16.5f, -10.0f } },
	{ { 1, 0, 2, 1 }, { 0.0f, 15.0f, 0.0f }, { 0.0f, 16.5f, -3.0f } },
	{ { 0, 0, 2, 0 }, { 0.0f, 15.0f, 0.0f }, { 0.0f, 16.5f, 0.0f } },
	{ { 1, 1, 2, 0 }, { 0.0f, 15.0f, 0.0f }, { 0.0f, 16.5f, 0.0f } },
};

// Names of the characters per language (Shift-JIS)
// Address: 0x0020C808
char * g_talkSpeakerNames[6][45] = {
	{
		"\203r\201[\203g", "\203K\203\200", "\203R\201[\203\223", "\203R\203\223\203{", "\203u\203M\203B",
		"\203K\203\211\203\200",
		"\203\212\203Y",
		"\203L\203\205\201[\203u",
		"\203\210\201[\203\210\201[",
		"\203\134\201[\203_",
		"\203N\203\211\203b\203`",
		"\203W\203\203\203Y",
		"\203|\203C\203Y\203\223\203W\203\203\203\200",
		"\203\211\203s\203b\203h\202X\202X",
		"\203C\203\202\201[\203^\203\213\203Y",
		"\203m\203C\203Y\203^\203\223\203N",
		"\203h\203D\201[\203\200\203\211\203C\203_\201[\203Y",
		"\203\211\203u\203V\203\207\203b\203J\201[\203Y",
		"\203|\203b\203c",
		"\202c\202i\202j",
		"\214x\212\257", "\203w\203\212", "\220\355\216\324", "\203p\203g\203J\201[", "\214x\225\224",
		"\203P\201[\203T\203c\203\215\203{",
		"\227\312\216Y\214^\203m\203C\203Y\203^\203\223\203N",
		"\203T\203C\220\355\223\254\210\365",
		"\203n\203\212\203A\201[",
		"\203t\203@\203C\203A\211\366\220l",
		"\203A\201[\203\200\211\366\220l",
		"\203P\201[\203T\203c\203\215\203{",
		"\217d\221\225\215b\227\361\216\324\226C",
		"\223\203\201i\203\211\203X\203{\203X\201j",
		"\203[\203\215\203r\201[\203g",
		"\203\215\203{\203B",
		"\215\202\210\263\220\374\203o\203\212\203P\201[\203h",
		"\214\354\221\227\216\324",
		"\203T\201[\203`\203\211\203C\203g",
		"\202m\202s\201|\202R\202O\202O\202O",
		"\203S\203E\203W",
		"\203A\203N\203\200",
		"\213\340\202\314\203T\203C\222\312\220M\212\257",
		"\213\340\202\314\203T\203C\201F\203e\201[\203v\203\214\203R\201[\203_\201[",
		"\212\347\202\360\225\134\216\246\202\265\202\310\202\242",
	},
	{
		"Beat", "Gum", "Corn", "Combo", "Boogie",
		"Garam", "Rhyth", "Cube", "Yo-yo", "Soda",
		"Clutch", "Jazz", "Poison Jam", "Rapid 99", "Immortals",
		"Noise Tank", "Doom Riders", "Love Shockers", "Pots", "\202c\202i\202j",
		"\214x\212\257", "\203w\203\212", "\220\355\216\324", "\203p\203g\203J\201[", "\214x\225\224",
		"\203P\201[\203T\203c\203\215\203{",
		"\227\312\216Y\214^\203m\203C\203Y\203^\203\223\203N",
		"\203T\203C\220\355\223\254\210\365",
		"\203n\203\212\203A\201[",
		"\203t\203@\203C\203A\211\366\220l",
		"\203A\201[\203\200\211\366\220l",
		"\203P\201[\203T\203c\203\215\203{",
		"\217d\221\225\215b\227\361\216\324\226C",
		"\223\203\201i\203\211\203X\203{\203X\201j",
		"Zero Beat",
		"Roboy",
		"\215\202\210\263\220\374\203o\203\212\203P\201[\203h",
		"\214\354\221\227\216\324",
		"\203T\201[\203`\203\211\203C\203g",
		"NT-3000",
		"Gouji",
		"A\245KU\245MU",
		"\213\340\202\314\203T\203C\222\312\220M\212\257",
		"\213\340\202\314\203T\203C\201F\203e\201[\203v\203\214\203R\201[\203_\201[",
		"\212\347\202\360\225\134\216\246\202\265\202\310\202\242",
	},
	{
		"Beat", "Gum", "Corn", "Combo", "Boogie",
		"Garam", "Rhyth", "Cube", "Yo-yo", "Soda",
		"Clutch", "Jazz", "Poison Jam", "Rapid 99", "Immortals",
		"Noise Tank", "Doom Riders", "Love Shockers", "Pots", "\202c\202i\202j",
		"\214x\212\257", "\203w\203\212", "\220\355\216\324", "\203p\203g\203J\201[", "\214x\225\224",
		"\203P\201[\203T\203c\203\215\203{",
		"\227\312\216Y\214^\203m\203C\203Y\203^\203\223\203N",
		"\203T\203C\220\355\223\254\210\365",
		"\203n\203\212\203A\201[",
		"\203t\203@\203C\203A\211\366\220l",
		"\203A\201[\203\200\211\366\220l",
		"\203P\201[\203T\203c\203\215\203{",
		"\217d\221\225\215b\227\361\216\324\226C",
		"\223\203\201i\203\211\203X\203{\203X\201j",
		"Zero Beat",
		"Roboy",
		"\215\202\210\263\220\374\203o\203\212\203P\201[\203h",
		"\214\354\221\227\216\324",
		"\203T\201[\203`\203\211\203C\203g",
		"NT-3000",
		"Gouji",
		"A\245KU\245MU",
		"\213\340\202\314\203T\203C\222\312\220M\212\257",
		"\213\340\202\314\203T\203C\201F\203e\201[\203v\203\214\203R\201[\203_\201[",
		"\212\347\202\360\225\134\216\246\202\265\202\310\202\242",
	},
	{
		"Beat", "Gum", "Corn", "Combo", "Boogie",
		"Garam", "Rhyth", "Cube", "Yo-yo", "Soda",
		"Clutch", "Jazz", "Poison Jam", "Rapid 99", "Immortals",
		"Noise Tank", "Doom Riders", "Love Shockers", "Pots", "\202c\202i\202j",
		"\214x\212\257", "\203w\203\212", "\220\355\216\324", "\203p\203g\203J\201[", "\214x\225\224",
		"\203P\201[\203T\203c\203\215\203{",
		"\227\312\216Y\214^\203m\203C\203Y\203^\203\223\203N",
		"\203T\203C\220\355\223\254\210\365",
		"\203n\203\212\203A\201[",
		"\203t\203@\203C\203A\211\366\220l",
		"\203A\201[\203\200\211\366\220l",
		"\203P\201[\203T\203c\203\215\203{",
		"\217d\221\225\215b\227\361\216\324\226C",
		"\223\203\201i\203\211\203X\203{\203X\201j",
		"Zero Beat",
		"Roboy",
		"\215\202\210\263\220\374\203o\203\212\203P\201[\203h",
		"\214\354\221\227\216\324",
		"\203T\201[\203`\203\211\203C\203g",
		"NT-3000",
		"Gouji",
		"A\245KU\245MU",
		"\213\340\202\314\203T\203C\222\312\220M\212\257",
		"\213\340\202\314\203T\203C\201F\203e\201[\203v\203\214\203R\201[\203_\201[",
		"\212\347\202\360\225\134\216\246\202\265\202\310\202\242",
	},
	{
		"Beat", "Gum", "Corn", "Combo", "Boogie",
		"Garam", "Rhyth", "Cube", "Yo-yo", "Soda",
		"Clutch", "Jazz", "Poison Jam", "Rapid 99", "Immortals",
		"Noise Tank", "Doom Riders", "Love Shockers", "Pots", "\202c\202i\202j",
		"\214x\212\257", "\203w\203\212", "\220\355\216\324", "\203p\203g\203J\201[", "\214x\225\224",
		"\203P\201[\203T\203c\203\215\203{",
		"\227\312\216Y\214^\203m\203C\203Y\203^\203\223\203N",
		"\203T\203C\220\355\223\254\210\365",
		"\203n\203\212\203A\201[",
		"\203t\203@\203C\203A\211\366\220l",
		"\203A\201[\203\200\211\366\220l",
		"\203P\201[\203T\203c\203\215\203{",
		"\217d\221\225\215b\227\361\216\324\226C",
		"\223\203\201i\203\211\203X\203{\203X\201j",
		"Zero Beat",
		"Roboy",
		"\215\202\210\263\220\374\203o\203\212\203P\201[\203h",
		"\214\354\221\227\216\324",
		"\203T\201[\203`\203\211\203C\203g",
		"NT-3000",
		"Gouji",
		"A\245KU\245MU",
		"\213\340\202\314\203T\203C\222\312\220M\212\257",
		"\213\340\202\314\203T\203C\201F\203e\201[\203v\203\214\203R\201[\203_\201[",
		"\212\347\202\360\225\134\216\246\202\265\202\310\202\242",
	},
	{
		"Beat", "Gum", "Corn", "Combo", "Boogie",
		"Garam", "Rhyth", "Cube", "Yo-yo", "Soda",
		"Clutch", "Jazz", "Poison Jam", "Rapid 99", "Immortals",
		"Noise Tank", "Doom Riders", "Love Shockers", "Pots", "\202c\202i\202j",
		"\214x\212\257", "\203w\203\212", "\220\355\216\324", "\203p\203g\203J\201[", "\214x\225\224",
		"\203P\201[\203T\203c\203\215\203{",
		"\227\312\216Y\214^\203m\203C\203Y\203^\203\223\203N",
		"\203T\203C\220\355\223\254\210\365",
		"\203n\203\212\203A\201[",
		"\203t\203@\203C\203A\211\366\220l",
		"\203A\201[\203\200\211\366\220l",
		"\203P\201[\203T\203c\203\215\203{",
		"\217d\221\225\215b\227\361\216\324\226C",
		"\223\203\201i\203\211\203X\203{\203X\201j",
		"Zero Beat",
		"Roboy",
		"\215\202\210\263\220\374\203o\203\212\203P\201[\203h",
		"\214\354\221\227\216\324",
		"\203T\201[\203`\203\211\203C\203g",
		"NT-3000",
		"Gouji",
		"A\245KU\245MU",
		"\213\340\202\314\203T\203C\222\312\220M\212\257",
		"\213\340\202\314\203T\203C\201F\203e\201[\203v\203\214\203R\201[\203_\201[",
		"\212\347\202\360\225\134\216\246\202\265\202\310\202\242",
	},
};

// Address: 0x001CC198
extern const TalkCharacterSound g_talkCharacterSounds[45] = {
	{ 11, 0 },
	{ 12, 0 },
	{ 13, 0 },
	{ 14, 0 },
	{ 15, 0 },
	{ 16, 0 },
	{ 17, 0 },
	{ 18, 0 },
	{ 19, 0 },
	{ 20, 0 },
	{ 21, 0 },
	{ 22, 0 },
	{ 23, 0 },
	{ 24, 0 },
	{ 25, 0 },
	{ 26, 0 },
	{ 28, 0 },
	{ 27, 0 },
	{ 31, 0 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ 29, 0 },
	{ 30, 0 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
	{ 32, 0 },
	{ 33, 0 },
	{ -1, -1 },
	{ -1, -1 },
	{ -1, -1 },
};

// Address: 0x001CC300
// Speaker per speaker index of a line, for GetWindowState
extern const int g_talkWindows[6] = { 0, 1, 2, 3, 4, 5 };

// Address: 0x0006D9A0
// Takes the event id and, with a camera mode, builds the camera matrices from matrix
CTalkEvent::CTalkEvent(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT eventId, int mode, D3DMATRIX * matrix, int * responses) :
	CActBase(lpParent, ActID, ActFlag) {
	memset(&this->unused_0x44, 0, sizeof(CTalkEvent) - sizeof(CActBase));
	this->eventId = eventId;
	this->mappingIndex = getTalkEventMappingIndex(eventId);
	this->startWait = 30;
	this->endWait = 30;
	this->responses = responses;
	this->line = -1;
	this->active = 1;
	this->mode = mode;
	if (mode >= 0) {
		this->BuildCameraMatrices(matrix);
	}
	StopAllSounds();
}

// Address: 0x0006CEE0
// Stops the talk text and the voices it used
CTalkEvent::~CTalkEvent() {
	SetBarsTarget(CScreenBars::PLACE_OFF);
	for (int i = 0; i < 6; i++) {
		if (this->windowOpen[i]) {
			EndWindow(g_talkWindows[i]);
		}
	}
	if (this->lineStrings != NULL) {
		delete[] this->lineStrings;
	}
}

// Address: 0x0006CF80
// Takes the line data and camera animations from the loaded file
void CTalkEvent::LoadEventFile() {
	TalkEventNode * file = (TalkEventNode *)FileGet(eFILETYPE_TALKEVENT, this->eventId, 0, 0);
	this->file = file;
	this->count = file->lineCounts[file->language];
	if (this->count != 0) {
		this->lineStrings = new char *[this->count];
		for (UINT i = 0; i < this->count; i++) {
			this->lineStrings[i] = file->texts[i];
		}
	}
	if (file->lineCharacters[file->language] != NULL) {
		this->lineCharacters = file->lineCharacters[0];
	}
	for (int k = 0; k < 4; k++) {
		this->anims[k] = file->anims[k];
		this->frameCounts[k] = (float)file->anims[k]->frames;
		this->animInputs[k] = file->animInputs[k];
	}
	this->roll = file->roll;
}

// Address: 0x0006D0E0
// Waits startWait frames, then shows the next line with its speaker's name and voice whenever the speaker is done
// (state 0). While one talks (state 1 or 3) without a camera, counts down the parts. Returns TRUE when there are no
// more lines.
BOOL CTalkEvent::AdvanceLine() {
	TalkEventNode * file = this->file;
	if (this->lineCharacters == NULL) {
		return TRUE;
	}
	if (this->startWait != 0) {
		this->startWait--;
		return FALSE;
	}
	int line = this->line;
	if (line < 0) {
		line = 0;
	}
	if (line >= (int)file->lineCounts[file->language]) {
		line = file->lineCounts[file->language] - 1;
	}
	int speaker = g_talkWindows[file->lineStyles[file->language][line]];
	switch (GetWindowState(speaker)) {
	case eWINDOWSTATE_NONE: {
		this->line++;
		if (this->line >= (int)this->count) {
			return TRUE;
		}
		this->part = 0;
		int next = g_talkWindows[file->lineStyles[file->language][this->line]];
		// a defect: this takes the flag of the line before; no talk event uses box 4, so it does not show
		if (next == eMESSAGEWINDOW_BOTTOM && file->secondBoxFlags[file->language][line] != 0) {
			next = eMESSAGEWINDOW_BOTTOMCENTRED;
		}
		if (!(this->file->flags & TalkEventNode::FLAG_NO_SPEAKER_NAME) && this->mode >= 0) {
			if (this->lineCharacters[this->line] != eSPEAKER_NOFACE) {
				char buffer[256];
				strcpy(buffer, "$n");
				strcat(buffer, g_talkSpeakerNames[this->file->language][this->lineCharacters[this->line]]);
				strcat(buffer, "$r$e$r");
				ShowTextMessage(eMESSAGEWINDOW_BOTTOMCENTRED, this->lineCharacters[this->line], 0, buffer, 0);
				int i;
				for (i = 0; i < 6; i++) {
					if (g_talkWindows[i] == eMESSAGEWINDOW_BOTTOMCENTRED) {
						break;
					}
				}
				if (i < 6) {
					this->windowOpen[i] = TRUE;
				}
			}
		}
		ShowMessageWithResponses(next, this->lineCharacters[this->line], file->charDelay, this->lineStrings[this->line], this->mode >= 0, this->responses);
		int j;
		for (j = 0; j < 6; j++) {
			if (g_talkWindows[j] == next) {
				break;
			}
		}
		if (j < 6) {
			this->windowOpen[j] = TRUE;
		}
		break;
	}
	case eWINDOWSTATE_WAITS:
	case eWINDOWSTATE_WAITSLAST:
		if (this->mode < 0) {
			if (this->delay == 0) {
				this->delay = this->file->pageFrames[this->file->language][this->line][this->part];
			}
			if (--this->delay <= 0) {
				TurnPage(speaker);
				this->part++;
				return FALSE;
			}
		}
		break;
	}
	return FALSE;
}

// Address: 0x0006D370
// Builds the two camera matrices, one at the player and one at the matrix's position, both facing along the line
// between them
void CTalkEvent::BuildCameraMatrices(D3DMATRIX * matrix) {
	CPlayer * player = (CPlayer *)g_lpActMan->GetAction(eACTID_PLAYER_MIN);
	D3DVECTOR target;
	PushMatrix();
	LoadMatrix(matrix);
	GetTranslate(&target);
	PopMatrix();
	D3DVECTOR position = player->position;
	D3DVECTOR delta;
	delta.x = position.x - target.x;
	delta.y = 0.0f;
	delta.z = position.z - target.z;
	vNormalized(&delta, &delta);
	int angle = ACos(-delta.z);
	if (-delta.x < 0.0f) {
		angle = -angle;
	}
	PushIdentityMatrix();
	TranslateCoord(&position);
	RotateY(angle);
	StoreMatrix(&this->matrices[0]);
	PopMatrix();
	PushIdentityMatrix();
	TranslateCoord(&target);
	RotateY(angle);
	StoreMatrix(&this->matrices[1]);
	PopMatrix();
	this->targetOffset = g_talkCameraSets[this->cameraSet].targetOffset;
	this->positionOffset = g_talkCameraSets[this->cameraSet].positionOffset;
	this->unused_0xBC = 0;
}

// Address: 0x0006D4C0
// Places the player camera from the mode's animation and the given matrix, advances the animation and sets the camera
// roll
void CTalkEvent::PlaceCamera(int matrixIndex) {
	float roll = 0.0f;
	PlayerCamera * camera = (PlayerCamera *)g_lpActMan->GetAction(eACTID_PLAYERCAMERA_MIN);
	PushMatrix();
	int k;
	if (this->mode <= 1) {
		k = matrixIndex + this->mode * 2;
	} else {
		k = matrixIndex + this->mode * 2 - 6;
		if (this->mode < 3) {
			k = matrixIndex;
		}
	}
	CameraBlock block;
	SampleCameraAnimSmooth(this->animInputs[k], this->anims[k], this->frame, &block);
	D3DVECTOR position;
	position.x = block.position.x + this->positionOffset.x;
	position.y = block.position.y;
	if (this->mode <= 1 || this->mode >= 3) {
		position.y = block.position.y + this->positionOffset.y;
	}
	position.z = block.position.z + this->positionOffset.z;
	LoadMatrix(&this->matrices[matrixIndex]);
	TransformVertex(&position, &position);
	camera->finalEye = position;
	camera->pos = position;
	camera->cameraPosition = position;
	camera->lastCameraPosition = position;
	// y first: the other way round it compiles differently
	position.y = 0.0f;
	position.x = this->targetOffset.x;
	if (this->mode <= 1 || this->mode >= 3) {
		position.y = this->targetOffset.y;
	}
	position.z = this->targetOffset.z;
	LoadMatrix(&this->matrices[1]);
	TransformVertex(&position, &position);
	camera->finalTarget = position;
	camera->target = position;
	camera->cameraTarget = position;
	camera->lastCameraTarget = position;
	PopMatrix();
	// the random roll is drawn once a 60 Hz frame and kept for the ticks between
	BOOL keepRoll = FALSE;
	switch (this->roll) {
	case 1:
		roll = 30.0f;
		break;
	case 2:
		roll = -30.0f;
		break;
	case 3:
		if (!g_frame) {
			keepRoll = TRUE;
			break;
		}
		roll = 30.0f;
		if (g_fRng.get() < 0.5f) {
			roll = -30.0f;
		}
		break;
	}
	if (!keepRoll) {
		int angle = DEG(roll);
		camera->finalRoll = angle;
		camera->roll = angle;
		camera->cameraRoll = angle;
		camera->lastCameraRoll = angle;
	}
	this->frame += 1.0f * s_cameraStep;
	float last = (float)this->anims[k]->frames - 1.0f;
	if (this->frame > last) {
		this->frame = last;
	}
	camera->finalFov = block.fov;
	camera->cameraFov = block.fov;
	camera->lastCameraFov = block.fov;
}

// Address: 0x0006D770
// State 0 waits for the event file, 2 and 3 start the voices and the event sound, 4 runs the lines. The camera set
// switches when the speaker starts (camera modes 0 and 1) or at once (3 and up). endWait frames after the last line,
// fades out and deletes itself. All of this counts 60 Hz frames. Exec1Default places the camera every tick.
void CTalkEvent::Exec0Default() {
	TICK_EVERY(this);
	if (!g_frame) {
		return;
	}
	switch (this->state) {
	case STATE_LOADS:
		if (FileCheck(eFILETYPE_TALKEVENT, this->eventId)) {
			this->LoadEventFile();
			this->state++;
		}
		break;
	case STATE_LOADED:
		this->state = STATE_STOPS_SOUNDS;
		break;
	case STATE_STOPS_SOUNDS:
		StopAllSounds();
		this->state++;
		break;
	case STATE_FIRST_SOUND:
		if (this->lineCharacters != NULL && g_talkCharacterSounds[*this->lineCharacters].sound >= 0) {
			playSound(g_talkCharacterSounds[*this->lineCharacters].sound, g_talkCharacterSounds[*this->lineCharacters].param, NULL);
		}
		this->state++;
		break;
	case STATE_TALKS: {
		BOOL done = this->AdvanceLine();
		int speaker = g_talkWindows[this->file->lineStyles[this->file->language][0]];
		if (this->mode <= 1) {
			// the first two modes change the camera once the speaker has talked; from mode 3 on it is set,
			// and its motion starts over, on every frame
			int talking = GetWindowState(speaker);
			if (talking == eWINDOWSTATE_WAITS || talking == eWINDOWSTATE_WAITSLAST) {
				this->speakerStarted = TRUE;
			}
			if (this->cameraSet == 0 && this->speakerStarted && talking == eWINDOWSTATE_WRITES) {
				this->cameraSet = 1;
				this->frame = 0.0f;
				this->targetOffset = g_talkCameraSets[1].targetOffset;
				this->positionOffset = g_talkCameraSets[1].positionOffset;
				g_lpActMan->SetGlobal(eGLOBAL_HIDETALKINGPLAYER, 1);
			}
		} else if (this->mode >= 3) {
			this->cameraSet = 1;
			this->frame = 0.0f;
			this->targetOffset = g_talkCameraSets[1].targetOffset;
			this->positionOffset = g_talkCameraSets[1].positionOffset;
		}
		if (done && GetWindowState(speaker) == eWINDOWSTATE_NONE && --this->endWait <= 0) {
			SetFadeEndColour(0, 1.0f / 60.0f);
			DELETE_ACTION(this);
		}
		break;
	}
	}
}

// Address: 0x0006D970
// Places the camera every tick, with the tick's share of the animation (two frames of keys per frame in state 4, one
// before it). From camera mode 3 on, Exec0Default resets the animation every frame, so place the camera on the 60 Hz
// frames only.
void CTalkEvent::Exec1Default() {
	if (this->mode != -1) {
		if (this->file == NULL) {
			return;   // before the first 60 Hz frame, which loads the file
		}
		s_cameraStep = g_step;
		if (this->state == 4 && this->mode >= 3) {
			if (!g_frame) {
				return;
			}
			s_cameraStep = 1.0f;
		}
		if (this->state == STATE_TALKS) {
			this->PlaceCamera(this->cameraSet);
		}
		this->PlaceCamera(this->cameraSet);
		s_cameraStep = 1.0f;
	}
}

inline void CTalkEvent::Exec0Event() {
	this->Exec0Default();
}

inline void CTalkEvent::Exec1Event() {
	this->Exec1Default();
}
