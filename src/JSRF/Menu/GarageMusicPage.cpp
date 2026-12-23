/* CGarageMusicPage: the garage menu's music page */

#include "GarageMusicPage.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
#include "../Files/Files.hpp"
#include "../Effect/LightStack.hpp"
#include "../Sound/TrtSoundXbox.hpp"

// Title of a custom song (host/music.cpp), its file name, cut at 24 characters to fit the box. List items hold music
// numbers: 0x1E on for the game's songs, 0x100 on for custom ones.
extern "C" int HostCustomMusicTitle(int n, char * title, int size);
void setMusicPicked(int id);   // Sound/CTrtADXStreamManagerXbox.cpp

// Title of an item's song. slot picks the buffer: the song under the cursor or the one playing.
static char * SongTitle(CRoboyMenuFull * menu, int item, int slot) {
	static char titles[2][48];
	int value = menu->ItemValue(5, item);
	if (value == GARAGE_RADIO) return (char *)"SHUFFLE";
	if (value >= 0x100) {
		if (!HostCustomMusicTitle(value - 0x100, titles[slot], sizeof titles[0])) titles[slot][0] = 0;
		titles[slot][24] = 0;
		return titles[slot];
	}
	return g_songTitles[value - 0x1E];
}

static char * SongCredit(CRoboyMenuFull * menu, int item) {
	int value = menu->ItemValue(5, item);
	if (value == GARAGE_RADIO) return (char *)"";
	return value >= 0x100 ? (char *)"CUSTOM MUSIC" : g_songCredits[value - 0x1E];
}

static int CurrentSong() {
	return ((CTrtADXStreamManagerXbox *)g_lpActMan->GetAction(eACTID_ADXSTREAMMANAGER))->currentSongId;
}

// Address: 0x0011F3C0
CGarageMusicPage::CGarageMusicPage(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	this->count = menu->count;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = 0;
	this->timer_MAYBE = 0;
	this->movable = TRUE;
	this->selected = menu->PageSelection(5);
	this->previous = this->selected;
	this->playing = this->selected;
	this->songSprite = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x40);
	if (this->songSprite != NULL) {
		this->songSprite->flags &= ~1;
	}
	this->closing = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 2);
	this->opening = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 3);
	this->anim = this->opening;
	this->frame = 0.0f;
	this->animSprite_MAYBE = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x3F);
	if (this->animSprite_MAYBE != NULL) {
		this->animSprite_MAYBE->flags &= ~1;
		this->animSprite_MAYBE->flags |= 1;
	}
	this->animSpriteAnim_MAYBE = (Motion *)FileGet(eFILETYPE_GARAGE, 0, 3, 0);
	this->animSpriteFrame_MAYBE = 0.0f;
	this->staticSprite_MAYBE = (Progress *)FileGet(eFILETYPE_GARAGE, 0, 2, 0x41);
	if (this->staticSprite_MAYBE != NULL) {
		this->staticSprite_MAYBE->flags &= ~1;
		this->staticSprite_MAYBE->flags |= 1;
		this->staticSprite_MAYBE->flags &= ~8;
	}
	this->amount_MAYBE = 0;
	this->step_MAYBE = 1.0f;
	this->flash_MAYBE = 0.5f;
}

// Address: 0x0011F7D0
// Draws the three sprites, the number (right aligned at 200), title and credit of the song under the cursor, and the
// title and credit of the song playing
void CGarageMusicPage::DrawListDefault(unsigned phase) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (phase) {
	case 0:
	case 8: {
		LightSettings light = *g_lightStack.ptrIntoArray1;
		char credit[64];
		char title[64];
		char number[128];
		light.fogEnable = FALSE;
		light.lightColour = 0xFFFFFF;
		light.ambient = 0x644600;
		light.lightDirection1.x = 0.0f;
		light.lightDirection1.y = 0.0f;
		light.lightDirection1.z = 1.0f;
		g_lightStack.PushPart();
		g_lightStack.SetPart(&light);
		g_lightStack.ApplyPartLights(FALSE);
		g_pMGameGLInterface->SetDepthBias(-25.0f);
		PushIdentityMatrix();
		SetTranslateTransformedCoord(&this->position.x);
		if (this->animSprite_MAYBE) {
			this->animSprite_MAYBE->Draw(this->animSpriteAnim_MAYBE, this->animSpriteFrame_MAYBE);
		}
		if (this->staticSprite_MAYBE) {
			this->staticSprite_MAYBE->Draw(NULL, 0.0f);
		}
		if (this->songSprite) {
			this->songSprite->Draw(this->anim, this->frame);
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		g_lightStack.PopPart();
		number[0] = 0;
		if (this->selected != 0) wsprintf(number, "%d", menu->ItemId(5, this->selected) + 1);
		float numberWidth = TextStringWidth(1.0f, number);
		drawText(200.0f - numberWidth, 138.0f, 1.1f, 0xFFFFFFFF, 1.0f, 1.0f, number);
		drawText(58.0f, 178.0f, 1.1f, 0xFFFFFFFF, 0.6f, 0.6f, SongTitle(menu, this->selected, 0));
		drawText(58.0f, 264.0f, 1.1f, 0xFFFFFFFF, 0.6f, 0.6f, SongCredit(menu, this->selected));
		this->StripLineBreaks(SongTitle(menu, this->playing, 1), title);
		drawText(64.0f, 64.0f, 1.1f, 0xFFFFFFFF, 0.9f, 0.9f, title);
		this->StripLineBreaks(SongCredit(menu, this->playing), credit);
		drawText(90.0f, 93.0f, 1.1f, 0xFFFFFFFF, 0.9f, 0.9f, credit);
	}
	case 7:
		this->m_fZ = 1.0f;
		break;
	}
}

// Address: 0x0011F530
CGarageMusicPage::~CGarageMusicPage() {
}

// Address: 0x0011F540
// States: 0 reads the song under the cursor, 1 follows the cursor and loops the opening animation, 2
// (StartSongChange) finishes that animation, 3 plays the closing one, then sets the new song and returns to 1
void CGarageMusicPage::Exec0Default() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (this->state) {
	case 0:
		this->state = 1;
		this->selected = menu->PageSelection(5);
		this->previous = this->selected;
		this->frame = 0.0f;
		this->animSpriteFrame_MAYBE = 0.0f;
	case 1:
		this->selected = menu->PageSelection(5);
		if (this->selected != this->previous) {
			playSound(eSFXFILE_SYS, 3, NULL);
			this->previous = this->selected;
		}
		// the radio may be playing another song than the picked one
		if (int song = CurrentSong(); menu->ItemValue(5, this->playing) != song) {
			for (UINT i = 0; i < (UINT)this->count; i++)
				if (menu->ItemValue(5, i) == song) this->playing = i;
		}
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->opening->frames - 1.0f) {
			this->frame = 0.0f;
		}
		break;
	case 2:
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->opening->frames - 1.0f) {
			this->frame = 0.0f;
			this->anim = this->closing;
			FadeOutMusic(0x1E);
			this->state = 3;
		}
		break;
	case 3:
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->closing->frames - 1.0f) {
			this->frame = 0.0f;
			this->anim = this->opening;
			this->playing = this->selected;
			this->movable = TRUE;
			setMusicPicked(menu->ItemValue(5, this->selected));   // the online world's radio also continues from it
			this->state = 1;
		}
		break;
	}
	if (this->animSpriteAnim_MAYBE != NULL) {
		this->animSpriteFrame_MAYBE = this->animSpriteFrame_MAYBE + 1.0f;
		if (this->animSpriteFrame_MAYBE >= (float)this->animSpriteAnim_MAYBE->frames) {
			this->animSpriteFrame_MAYBE = 0.0f;
		}
	}
}

// Address: 0x0011F6F0
// Copies the title without its "$n" line breaks. After a "$n" it reads past the end of source, a bug of the original.
void CGarageMusicPage::StripLineBreaks(char * source, char * dest) {
	int out = 0;
	int in = 0;
	if (*source != '\0') {
		do {
			if (source[in] == '$' && source[in + 1] == 'n') {
				in += 2;
			} else {
				dest[out] = source[in];
				out++;
				source++;
			}
		} while (*source != '\0');
	}
	dest[out] = '\0';
}

// Address: 0x0011F740
// Called by the menu after choosing a song. If the cursor can move and the song isn't already playing, plays a sound,
// locks the cursor and starts the change (state 2). A song the radio is playing just stays on.
void CGarageMusicPage::StartSongChange() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	if (this->movable != 0) {
		this->selected = menu->PageSelection(5);
		int song = menu->ItemValue(5, this->selected);
		if (song == CurrentSong()) {
			setMusicPicked(song);
		} else {
			playSound(eSFXFILE_SYS, 0, NULL);
			this->previous = this->selected;
			this->state = 2;
			this->movable = FALSE;
		}
	}
}

// Address: 0x0011F7A0
// Whether the cursor can move to another song
BOOL CGarageMusicPage::IsMovable() {
	return this->movable;
}

extern char * g_songTitles[30];

extern char * g_songCredits[30];
