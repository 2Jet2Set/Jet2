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
	this->count = menu->songCount;
	this->position.x = -32.0f;
	this->position.y = 24.0f;
	this->position.z = 1220.0f;
	this->state = STATE_NEW;
	this->unused_0x9C = 0;
	this->movable = TRUE;
	this->selected = menu->PageSelection(eROBOYPAGE_MUSIC);
	this->previous = this->selected;
	this->playing = this->selected;
	this->songSprite = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x40);
	if (this->songSprite != NULL) {
		SET_MODEL_FLAG(this->songSprite, eMODELFLAG_LIT, FALSE);
	}
	this->changeAnim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MOTION, 2);
	this->idleAnim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MOTION, 3);
	this->anim = this->idleAnim;
	this->frame = 0.0f;
	this->background = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x3F);
	if (this->background != NULL) {
		SET_MODEL_FLAG(this->background, eMODELFLAG_LIT, TRUE);
	}
	this->backgroundAnim = (Motion *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MOTION, 0);
	this->backgroundFrame = 0.0f;
	this->pageTitle = (CModel *)FileGet(eFILETYPE_GARAGE, 0, eGARAGEDATA_MODEL, 0x41);
	if (this->pageTitle != NULL) {
		SET_MODEL_FLAG(this->pageTitle, eMODELFLAG_LIT, TRUE);
		SET_MODEL_FLAG(this->pageTitle, eMODELFLAG_CULLED, FALSE);
	}
	this->amount = 0;
	this->step = 1.0f;
	this->flash = 0.5f;
}

// Address: 0x0011F7D0
// Draws the three sprites, the number (right aligned at 200), title and credit of the song under the cursor, and the
// title and credit of the song playing
void CGarageMusicPage::DrawListDefault(unsigned phase) {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	switch (phase) {
	case eDRAWPHASE_OPAQUE1:
	case eDRAWPHASE_SORTED2: {
		LightSettings light = *g_lightStack.currentPart;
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
		TranslateCoord(&this->position);
		if (this->background) {
			this->background->Draw(this->backgroundAnim, this->backgroundFrame);
		}
		if (this->pageTitle) {
			this->pageTitle->Draw(NULL, 0.0f);
		}
		if (this->songSprite) {
			this->songSprite->Draw(this->anim, this->frame);
		}
		PopMatrix();
		g_pMGameGLInterface->SetDepthBias(0.0f);
		g_lightStack.PopPart();
		number[0] = 0;
		if (this->selected != 0) wsprintf(number, "%d", menu->ItemId(eROBOYPAGE_MUSIC, this->selected) + 1);
		float numberWidth = TextStringWidth(1.0f, number);
		drawText(200.0f - numberWidth, 138.0f, 1.1f, 0xFFFFFFFF, 1.0f, 1.0f, number);
		drawText(58.0f, 178.0f, 1.1f, 0xFFFFFFFF, 0.6f, 0.6f, SongTitle(menu, this->selected, 0));
		drawText(58.0f, 264.0f, 1.1f, 0xFFFFFFFF, 0.6f, 0.6f, SongCredit(menu, this->selected));
		this->StripLineBreaks(SongTitle(menu, this->playing, 1), title);
		drawText(64.0f, 64.0f, 1.1f, 0xFFFFFFFF, 0.9f, 0.9f, title);
		this->StripLineBreaks(SongCredit(menu, this->playing), credit);
		drawText(90.0f, 93.0f, 1.1f, 0xFFFFFFFF, 0.9f, 0.9f, credit);
	}
	case eDRAWPHASE_DEPTH2:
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
	case STATE_NEW:
		this->state = STATE_FOLLOWS_CURSOR;
		this->selected = menu->PageSelection(eROBOYPAGE_MUSIC);
		this->previous = this->selected;
		this->frame = 0.0f;
		this->backgroundFrame = 0.0f;
	case STATE_FOLLOWS_CURSOR:
		this->selected = menu->PageSelection(eROBOYPAGE_MUSIC);
		if (this->selected != this->previous) {
			playSound(eSFXFILE_SYS, eSYSSOUND_CURSOR, NULL);
			this->previous = this->selected;
		}
		// the radio may be playing another song than the picked one
		if (int song = CurrentSong(); menu->ItemValue(5, this->playing) != song) {
			for (UINT i = 0; i < (UINT)this->count; i++)
				if (menu->ItemValue(5, i) == song) this->playing = i;
		}
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->idleAnim->frames - 1.0f) {
			this->frame = 0.0f;
		}
		break;
	case STATE_IDLE_ENDS:
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->idleAnim->frames - 1.0f) {
			this->frame = 0.0f;
			this->anim = this->changeAnim;
			FadeOutMusic(0x1E);
			this->state = STATE_CHANGES;
		}
		break;
	case STATE_CHANGES:
		this->frame = this->frame + 1.0f;
		if (this->frame >= (float)this->changeAnim->frames - 1.0f) {
			this->frame = 0.0f;
			this->anim = this->idleAnim;
			this->playing = this->selected;
			this->movable = TRUE;
			setMusicPicked(menu->ItemValue(eROBOYPAGE_MUSIC, this->selected));   // the online world's radio also continues from it
			this->state = STATE_FOLLOWS_CURSOR;
		}
		break;
	}
	if (this->backgroundAnim != NULL) {
		this->backgroundFrame = this->backgroundFrame + 1.0f;
		if (this->backgroundFrame >= (float)this->backgroundAnim->frames) {
			this->backgroundFrame = 0.0f;
		}
	}
}

// Address: 0x0011F6F0
// Copies the title without its "$n" line breaks. After a "$n" it reads past the end of source, a bug of the original.
void CGarageMusicPage::StripLineBreaks(char * source, char * dest) {
	int out = 0;
	int in = 0;
	while (*source != '\0') {
		if (source[in] == '$' && source[in + 1] == 'n') {
			in += 2;
		} else {
			dest[out] = source[in];
			out++;
			source++;
		}
	}
	dest[out] = '\0';
}

// Address: 0x0011F740
// Called by the menu after choosing a song. If the cursor can move and the song isn't already playing, plays a sound,
// locks the cursor and starts the change (state 2). A song the radio is playing just stays on.
void CGarageMusicPage::StartSongChange() {
	CRoboyMenuFull * menu = (CRoboyMenuFull *)g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	if (this->movable != 0) {
		this->selected = menu->PageSelection(eROBOYPAGE_MUSIC);
		int song = menu->ItemValue(5, this->selected);
		if (song == CurrentSong()) {
			setMusicPicked(song);
		} else {
			playSound(eSFXFILE_SYS, eSYSSOUND_OK, NULL);
			this->previous = this->selected;
			this->state = STATE_IDLE_ENDS;
			this->movable = FALSE;
		}
	}
}

// Address: 0x0011F7A0
// Whether the cursor can move to another song
BOOL CGarageMusicPage::IsMovable() {
	return this->movable;
}
