/* The action manager (CActMan), which runs the main loop and owns the action tree, and the tree's root (CActRoot) */

#include <stddef.h>
#include <math.h>
#include "Action.hpp"
#include "../Core/TickRate.hpp"
#include "ActSequence.hpp"
#include "../Sound/CTrtSoundXbox.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
#include "CFadeManager.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Input/PadHost.hpp"
#include "../Sound/TrtSoundXbox.hpp"
#include "../../MUSASHI/Curves.hpp"
#include "../../MUSASHI/MMath.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CSysTagManager.hpp"
#include "../Mission/RacePathManager.hpp"
#include "../Hud/Timer.hpp"
#include "../Player/PlayerHelpers.hpp"
#include "../Mission/CGizaModel.hpp"
#include "../Menu/CPauseScreen.hpp"

// A channel of a colour of the graphics settings, 0 to 255
#define GSCHANNEL(x) ((UINT)GS(x))

// Address: 0x0022FCE0
// The first word of .bss, so one of the first objects defines it; this one has its class.
CActMan * g_lpActMan = NULL;

ULONGLONG __cdecl rdtsc();
UINT __cdecl getVblankCount();

struct SDrawFuncArgs {
	eACTFLAG flagFilterAny;
	int      arg1;
	int      arg2;
};
extern SDrawFuncArgs g_drawFuncArgs[14]; // the passes over the draw list, by the flag of the actions drawn in them

#include "../../MUSASHI/CGammaRamp.hpp"

#include "../../MUSASHI/CMGameGLFont.hpp"
void NetSettleAsk();                // Player/NetGhost.cpp: queries the floor under a player placed by a test

// Empty in this build
void DrawDebugExtras();

// The "Hold START to skip" prompt (host/start.cpp). Its text goes to the text renderer before the frame is drawn, its
// ring is drawn over the frame.
extern "C" float HostSkipPrompt(float * fill);
float HudWindowDx(int side);   // Hud/HudEdge.hpp: offset of the window's edge on that side from the 4:3 picture's
float HudDy(int end);
float HudClearOfTouch(float dx);
void drawText(float x, float y, float z, D3DCOLOR colour, float scaleX, float scaleY, char * str);
float TextStringWidth(float scaleFactor, char * text);
struct FlatVertex { float x, y, z, rhw; D3DCOLOR colour; };
static const float SKIP_X = 596.0f, SKIP_Y = 436.0f, SKIP_OUTER = 18.0f, SKIP_INNER = 14.0f;

static void SkipPromptText() {
	float fill;
	float alpha = HostSkipPrompt(&fill);
	if (alpha <= 0.0f) return;
	DWORD colour = ((DWORD)(alpha * 255.0f) << 24) | 0xFFFFFF;
	static char separator[] = "Hold START to skip";
	float right = HudClearOfTouch(HudWindowDx(1));   // from the window's right edge
	drawText(right + SKIP_X - SKIP_OUTER - 6.0f - TextStringWidth(0.6f, separator), SKIP_Y - 9.0f, 1.1f, colour, 0.6f, 0.6f, separator);
	drawText(right + SKIP_X - 12.0f, SKIP_Y - 5.0f, 1.1f, colour, 0.35f, 0.35f, "START");
}

// Notice that the free camera or photo mode was turned on or off (host/input.cpp)
extern "C" int HostFreeCam(void);
extern "C" int HostPhoto(void);
extern "C" int HostPhotoOffered(void);
extern "C" const char * HostButtonHint(int control);
extern "C" float HostFreeCamNotice(void);
static void FreeCamText() {
	float alpha = HostFreeCamNotice();
	if (alpha <= 0.0f) return;
	char text[64];
	int n = sprintf(text, HostPhoto() ? "Photo Mode" : HostFreeCam() ? "Free Camera On" : "Free Camera Off");
	if (HostFreeCam() && HostPhotoOffered()) sprintf(text + n, "    %s  %s", HostButtonHint(3), HostPhoto() ? "Unfreeze" : "Freeze");
	drawText(320.0f - TextStringWidth(0.6f, text) * 0.5f, 436.0f, 1.1f, ((DWORD)(alpha * 255.0f) << 24) | 0xFFFFFF, 0.6f, 0.6f, text);
}

// Online chat (host/online.cpp) at the bottom left: the line being typed, then past lines, newest lowest. While
// typing, past lines scroll by row with the wheel, the up and down keys or a finger.
extern "C" int HostNetChatLine(int line, char * text, int size, float * alpha);
extern "C" int HostNetChatUp(int * asked, int * fresh);   // rows scrolled up; rows asked for and lines said since the last call
extern "C" void HostNetChatGo(int up);
extern "C" int HostNetTyping(void);
extern "C" int HostChatPlace(float * left, float * foot);   // host/device.cpp: returns the rows that fit
extern "C" int HostNetChatName(int line, unsigned * colour);
extern "C" int HostNetCode(char * text, int size);
extern "C" int HostNetAnnounce(char * text, int size, float * alpha);
BOOL PauseSettingsOpen();   // Menu/PauseSettings.cpp
static const float NET_CHAT_WIDTH = 250.0f;   // of the 640-wide picture
static const float NET_CHAT_FOOT = 404.0f, NET_CHAT_ROW = 17.0f;

// A chat line wrapped at its spaces to the chat's width. Words wider than that are cut. FALSE if there's no such
// line.
struct NetChatRows {
	char  rows[8][256];
	int   starts[8];   // each row's offset in the line
	int   count;
	float alpha;
};
static BOOL NetChatWrap(int line, NetChatRows * c) {
	char text[256];
	int got = HostNetChatLine(line, text, sizeof text, &c->alpha);
	c->count = 0;
	if (!got) return FALSE;
	char * rest = text;
	while (*rest != 0 && c->count < 8) {
		int fit = (int)strlen(rest);
		for (;;) {
			char held = rest[fit];
			rest[fit] = 0;
			float width = TextStringWidth(0.5f, rest);
			rest[fit] = held;
			if (width <= NET_CHAT_WIDTH || fit <= 1) break;
			int space = fit - 1;
			while (space > 0 && rest[space] != ' ') space--;
			fit = space > 0 ? space : fit - 1;
		}
		c->starts[c->count] = (int)(rest - text);
		memcpy(c->rows[c->count], rest, fit);
		c->rows[c->count++][fit] = 0;
		rest += fit;
		while (*rest == ' ') rest++;
	}
	// The typed line's last character is its cursor. It's wrapped even while hidden (2), or the rows would jump as it
	// blinks.
	if (got == 2 && c->count > 0) {
		size_t last = strlen(c->rows[c->count - 1]);
		if (last > 0) c->rows[c->count - 1][last - 1] = 0;
	}
	return TRUE;
}

static void NetChatText() {
	char text[256];
	float alpha;
	// Player and bot counts, only on the pause screen's map page. Drawn before the chat's side is forced, to stay
	// centred.
	CPauseScreen * pause = (CPauseScreen *)g_lpActMan->GetAction(eACTID_PAUSESCREEN);
	if (pause != NULL && pause->page == 0 && !PauseSettingsOpen() && HostNetCode(text, sizeof text)) {
		static char separator[] = "ONLINE:";
		float labelWidth = TextStringWidth(0.5f, separator), gap = 8.0f;
		float x = 320.0f - (labelWidth + gap + TextStringWidth(0.5f, text)) * 0.5f;
		drawText(x, 452.0f, 1.1f, 0xFFFFFFFF, 0.5f, 0.5f, separator);
		drawText(x + labelWidth + gap, 452.0f, 1.1f, 0xFFFFA000, 0.5f, 0.5f, text);
	}
	// Admin announcement (the server's `say`), large and centred with a drop shadow
	if (HostNetAnnounce(text, sizeof text, &alpha)) {
		const float SCALE = 1.0f, WIDTH = 520.0f, ROW = 34.0f;
		char rows[6][256];
		int count = 0;
		char * rest = text;
		while (*rest != 0 && count < 6) {
			int fit = (int)strlen(rest);
			for (;;) {
				char held = rest[fit];
				rest[fit] = 0;
				float width = TextStringWidth(SCALE, rest);
				rest[fit] = held;
				if (width <= WIDTH || fit <= 1) break;
				int space = fit - 1;
				while (space > 0 && rest[space] != ' ') space--;
				fit = space > 0 ? space : fit - 1;
			}
			memcpy(rows[count], rest, fit);
			rows[count++][fit] = 0;
			rest += fit;
			while (*rest == ' ') rest++;
		}
		DWORD solid = (DWORD)(alpha * 255.0f) << 24;
		float top = 160.0f - (float)(count - 1) * ROW * 0.5f;   // below the gauges in the top right corner
		for (int row = 0; row < count; row++) {
			float x = 320.0f - TextStringWidth(SCALE, rows[row]) * 0.5f, at = top + (float)row * ROW;
			drawText(x + 2.0f, at + 2.0f, 1.1f, solid, SCALE, SCALE, rows[row]);
			drawText(x, at, 1.1f, solid | 0xFFD020, SCALE, SCALE, rows[row]);
		}
	}
	float left = 24.0f, foot = HudDy(1) + NET_CHAT_FOOT;
	int fits = HostChatPlace(&left, &foot);
	left += HudWindowDx(-1);
	// Stop scrolling at the oldest row, and hold the rows being read when a new line arrives
	int asked, fresh, up = HostNetChatUp(&asked, &fresh), most = -1;
	NetChatRows c;
	if (!HostNetTyping()) up = 0;
	else if (up != 0 || asked != 0) {
		int rows = 0, under = NetChatWrap(0, &c) ? c.count : 0;
		for (int line = 1; NetChatWrap(line, &c); line++) {
			rows += c.count;
			if (up != 0 && line <= fresh) up += c.count;
		}
		most = rows + under - fits;
		up += asked;
		if (up > most) up = most;
		if (up < 0) up = 0;
	}
	if (HostNetTyping()) HostScreen("chat:open up=%d top=%d", up, up == most);   // flows wait for this
	HostNetChatGo(up);
	int row = 0, hidden = up;
	for (int line = 0; row < fits; line++) {
		if (!NetChatWrap(line, &c)) {
			if (line == 0) continue;
			break;
		}
		DWORD colour = ((DWORD)(c.alpha * 255.0f) << 24) | (line == 0 ? 0xFFA000 : 0xFFFFFF);
		// The speaker's name starts the line and has their own colour
		unsigned tint = 0;
		int named = line == 0 ? 0 : HostNetChatName(line, &tint);
		for (int i = c.count - 1; i >= 0 && row < fits; i--) {
			if (line != 0 && hidden > 0) {
				hidden--;
				continue;
			}
			float y = foot - NET_CHAT_ROW * (float)row++;
			int length = (int)strlen(c.rows[i]), own = named - c.starts[i];
			if (own > length) own = length;
			if (own <= 0) drawText(left, y, 1.1f, colour, 0.5f, 0.5f, c.rows[i]);
			else {
				char name[256];
				memcpy(name, c.rows[i], own);
				name[own] = 0;
				drawText(left, y, 1.1f, (colour & 0xFF000000) | (tint & 0xFFFFFF), 0.5f, 0.5f, name);
				if (own < length) drawText(left + TextStringWidth(0.5f, name), y, 1.1f, colour, 0.5f, 0.5f, c.rows[i] + own);
			}
		}
	}
}

// Each gang's share of the online world (Hud/GangWar.cpp)
void NetGangHud();
void SpeedText();
void NetRaceHud();   // Mission/NetRace.cpp
void MenuKeyHints();   // menu key hints for keyboard players (Menu/MenuKeys.cpp)

// Flat single-colour shapes over the frame. Call FlatShapes first. FlatArc draws part of a ring about (x, y), `from`
// and `to` running 0 to 1 clockwise from the top, or a disc if inner is 0. Both windings are drawn to avoid culling.
void FlatShapes() {
	for (UINT stage = 0; stage < 4; stage++) {
		if (g_texIndexPerStage[stage] != -1) {
			g_texIndexPerStage[stage] = -1;
			g_pMGameGLInterface->setTextureByIndex(stage, -1);
		}
	}
	if (g_alphaBlendEnabled != TRUE) {
		g_alphaBlendEnabled = TRUE;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	g_pMGameGLInterface->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE, sizeof(FlatVertex));
}

void FlatArc(float x, float y, float inner, float outer, float from, float to, D3DCOLOR colour) {
	FlatVertex v[2 * 64 + 2];
	int segments = (int)((to - from) * 64.0f + 0.999f);
	if (segments < 1) return;
	for (int side = 0; side < 2; side++) {
		for (int i = 0; i <= segments; i++) {
			float a = (from + (to - from) * i / segments) * 6.2831853f - 1.5707963f;
			float c = cosf(a), s = sinf(a);
			FlatVertex out = { x + c * outer, y + s * outer, 0.0f, 1.0f, colour };
			FlatVertex in = { x + c * inner, y + s * inner, 0.0f, 1.0f, colour };
			v[2 * i + side] = out;
			v[2 * i + 1 - side] = in;
		}
		g_pMGameGLInterface->DrawTriangleStrip(v, 2 * segments + 2);
	}
}

static void SkipPromptRing() {
	float fill;
	float alpha = HostSkipPrompt(&fill);
	if (alpha <= 0.0f) return;
	FlatShapes();
	DWORD a = (DWORD)(alpha * 255.0f);
	const float x = SKIP_X + HudClearOfTouch(HudWindowDx(1));   // from the window's right edge
	FlatArc(x, SKIP_Y, SKIP_INNER, SKIP_OUTER, 0.0f, 1.0f, ((a * 0x50 / 255) << 24) | 0x000000);
	FlatArc(x, SKIP_Y, SKIP_INNER, SKIP_OUTER, 0.0f, fill, (a << 24) | 0xFFFFFF);
}

// Address: 0x00012210
CActMan::CActMan(unsigned * instance, HWND window) {
	this->m_musashiWindow = window;
	this->m_musashiInstance = instance;

	g_lpMusashi = new CMusashi();
	this->m_InitState = g_lpMusashi->Init(m_musashiInstance, m_musashiWindow);
	InitInputs();

	this->m_lpCamRoot = 0x0;
	this->m_lplpCamPtr = &this->m_lpCamRoot;
	this->m_lpDrawRoot = 0x0;
	this->m_lplpDrawPtr = &this->m_lpDrawRoot;
	this->m_bUseFallbackBgColor = 0;
	this->m_BgColorFallback = 0;
	this->m_bCoveredPause = 0;
	this->m_bEvent = 0;
	this->m_bFreezeCam = 0;
	this->m_bUncoveredPause = 0;
	this->m_bCoveredPauseNextFrame = 0;
	this->m_bNoCoveredPauseNextFrame = 0;
	this->m_bEventNextFrame = 0;
	this->m_bNoEventNextFrame = 0;
	this->m_bFreezeCamNextFrame = 0;
	this->m_bNoFreezeCamNextFrame = 0;
	this->m_bUncoveredPauseNextFrame = 0;
	this->m_bNoUncoveredPauseNextFrame = 0;
	for (int i = 0; i < ACTID_CNT; i++) m_lpActTbl[i] = NULL;
	for (int i = 0; i < GLOBAL_CNT; i++) m_Globals[i] = 0;
	for (int i = 0; i < GLOBAL_CNT; i++) m_GlobalPointers[i] = NULL;
	this->m_bLogosStarted = 0;
	this->m_bFatal = 0;
	this->m_bDrawProfilingInfo = 0;
	this->m_bDrawShadows = 1;
	this->m_dwFrameCount = 0;
	this->m_dwAnimFrame = 0;
	this->m_DrawMode = eDRAWMODE_YES;
	this->unused_0x87C8 = 0;
	this->unused_0x87CC = 0;
	setVBlankCallback(NULL);
	this->m_dwVblankCount = 0;
	this->m_dwActCount = 0;
	this->unused_0x87D8 = 0;

	SeedRandom(0x416c);
	g_fRng.seed(0x416c);

	this->unused_0x14 = 0;
	this->m_renderTargetKey0 = g_textureSlots.CreateRenderTargetKey(512);
	this->m_renderTargetKey1 = g_textureSlots.CreateRenderTargetKey(128);
}

// Address: 0x00012390
CActMan::~CActMan() {
	g_textureSlots.ReleaseTexture(m_renderTargetKey0);
	g_textureSlots.ReleaseTexture(m_renderTargetKey1);

	if (m_lpActExecRoot) delete m_lpActExecRoot;
	if (g_lpMusashi) delete g_lpMusashi;
}

extern void HostGameEvent(const char * format, ...);   // host/log.cpp

// Address: 0x000123E0
void CActMan::ActionExec() {
	LARGE_INTEGER startTime;
	LARGE_INTEGER endTime;
	QueryPerformanceCounter(&startTime);

	// Between 60 Hz frames only tick-rate actions run. Keep what the others registered on the last frame (collisions,
	// tags, talk, points) and reset only the queries.
	if (!g_tick60) {
		TickRateResetQueries();
		NetSettleAsk();
		if (this->m_bCoveredPause) this->m_lpActExecRoot->recursiveExec0CoveredPause();
		else if (this->m_bEvent) this->m_lpActExecRoot->recursiveExec0Event();
		else if (this->m_bFreezeCam) this->m_lpActExecRoot->recursiveExec0FreezeCam();
		else if (this->m_bUncoveredPause) this->m_lpActExecRoot->recursiveExec0UncoveredPause();
		else this->m_lpActExecRoot->recursiveExec0Default();
		TickRateQueryObjects();
		if (this->m_bCoveredPause) this->m_lpActExecRoot->recursiveExec1CoveredPause();
		else if (this->m_bEvent) this->m_lpActExecRoot->recursiveExec1Event();
		else if (this->m_bFreezeCam) this->m_lpActExecRoot->recursiveExec1FreezeCam();
		else if (this->m_bUncoveredPause) this->m_lpActExecRoot->recursiveExec1UncoveredPause();
		else this->m_lpActExecRoot->recursiveExec1Default();
		QueryPerformanceCounter(&endTime);
		g_timer.calculateElapsedTime(&this->m_ExecPerfCount, startTime, endTime);
		return;
	}

	g_collisionManager.reset();
	NetSettleAsk();
	g_lpTagManager.ClearQueries();
	g_talkRegistry.ClearTriggers();
	g_pointRegistry.ClearQueries();
	this->m_bDrawDemoShadows = FALSE;

	// Phase 0
	if (this->m_bCoveredPause) this->m_lpActExecRoot->recursiveExec0CoveredPause();
	else if (this->m_bEvent) this->m_lpActExecRoot->recursiveExec0Event();
	else if (this->m_bFreezeCam) this->m_lpActExecRoot->recursiveExec0FreezeCam();
	else if (this->m_bUncoveredPause) this->m_lpActExecRoot->recursiveExec0UncoveredPause();
	else {
		g_PortalManager.TestMembers();
		g_TeleporterManager.TestMembers();
		g_PlaneRegionManager.TestMembers();
		g_BoxRegionManager.TestMembers();
		g_DeathWarpManager.TestMembers();
		g_routeSectionManager.TestMembers();
		g_ChallengeRegionManager.TestMembers();
		this->m_lpActExecRoot->recursiveExec0Default();
	}

	g_collisionManager.RunAllQueries();
	TickRateTraceHits();
	g_lpTagManager.RunQueries();
	g_talkRegistry.TestTriggers();
	g_pointRegistry.RunQueries();
	g_ExitNameRegionManager.TestMembers();
	g_RacePathManager.UpdateMembers();
	g_CameraRegionManager.TestMembers();

	// Phase 1
	if (this->m_bCoveredPause) this->m_lpActExecRoot->recursiveExec1CoveredPause();
	else if (this->m_bEvent) this->m_lpActExecRoot->recursiveExec1Event();
	else if (this->m_bFreezeCam) this->m_lpActExecRoot->recursiveExec1FreezeCam();
	else if (this->m_bUncoveredPause) this->m_lpActExecRoot->recursiveExec1UncoveredPause();
	else this->m_lpActExecRoot->recursiveExec1Default();

	QueryPerformanceCounter(&endTime);
	g_timer.calculateElapsedTime(&this->m_ExecPerfCount, startTime, endTime);
}

// These call the CActBase draw method for the current game state

static inline void setAlphaBlendOn() {
	SET_ALPHA_BLEND(TRUE);
}

// While a graphics setting is selected in the pause menu (Menu/PauseSettings.cpp), the game is drawn frozen behind it
// to preview the change
BOOL PauseSettingsSeeThrough();
static inline BOOL coveredFor(CActMan * lpMan, CActBase * lpAct) {
	if (!lpMan->m_bCoveredPause) return FALSE;
	return !PauseSettingsSeeThrough() ||
	       (lpAct && (lpAct->m_ActID == eACTID_PAUSESCREEN || lpAct->m_ActID == eACTID_ROBOYMENUFULL));
}

static inline void drawListByMode(CActMan * lpMan, CActBase * lpAct, unsigned phase) {
	     if (coveredFor(lpMan, lpAct)) lpAct->DrawListCoveredPause(phase);
	else if (lpMan->m_bEvent         ) lpAct->DrawListEvent(phase);
	else if (lpMan->m_bFreezeCam     ) lpAct->DrawListFreezeCam(phase);
	else if (lpMan->m_bUncoveredPause) lpAct->DrawListUncoveredPause(phase);
	else                               lpAct->DrawListDefault(phase);
}

static inline void sortDrawListInline(CActMan * lpMan) {
	lpMan->SortListByByte(0);
	lpMan->SortListByByte(8);
	lpMan->SortListByByte(16);
	lpMan->SortListByByte(24);
}

static inline void drawOneInline(CActMan * lpMan, CActBase * lpAct, unsigned phase) {
	drawListByMode(lpMan, lpAct, phase);
	if (lpMan->m_bDrawChildren) StoreMatrix(&lpMan->m_mParentMatrix);
}

static inline void drawLateTreeByMode(CActMan * lpMan, CActBase * lpAct) {
	if (!lpAct) return;

	     if (coveredFor(lpMan, lpAct)) lpAct->drawLateTreeCoveredPause();
	else if (lpMan->m_bEvent         ) lpAct->drawLateTreeEvent();
	else if (lpMan->m_bFreezeCam     ) lpAct->drawLateTreeFreezeCam();
	else if (lpMan->m_bUncoveredPause) lpAct->drawLateTreeUncoveredPause();
	else                               lpAct->drawLateTreeDefault();
}

static inline void drawEarlyTreeByMode(CActMan * lpMan, CActBase * lpAct) {
	if (!lpAct) return;

	     if (coveredFor(lpMan, lpAct)) lpAct->drawEarlyTreeCoveredPause();
	else if (lpMan->m_bEvent         ) lpAct->drawEarlyTreeEvent();
	else if (lpMan->m_bFreezeCam     ) lpAct->drawEarlyTreeFreezeCam();
	else if (lpMan->m_bUncoveredPause) lpAct->drawEarlyTreeUncoveredPause();
	else                               lpAct->drawEarlyTreeDefault();
}

static inline void drawManyByMode(
	CActMan * lpMan,
	eACTFLAG  flagFilterAny1,
	int       drawArg1,
	int       drawArg2,
	eACTFLAG  flagFilterAll,
	unsigned  otherBitfieldFilterAny,
	eACTFLAG  flagFilterNone,
	eACTFLAG  flagFilterAny2
) {
	CActBase * head = lpMan->m_lpDrawRoot;
	if (!head) return;

	     if (coveredFor(lpMan, NULL)) head->drawManyCoveredPause  (flagFilterAny1, drawArg1, drawArg2, flagFilterAll, otherBitfieldFilterAny, flagFilterNone, flagFilterAny2);
	else if (lpMan->m_bEvent         ) head->drawManyEvent         (flagFilterAny1, drawArg1, drawArg2, flagFilterAll, otherBitfieldFilterAny, flagFilterNone, flagFilterAny2);
	else if (lpMan->m_bFreezeCam     ) head->drawManyFreezeCam     (flagFilterAny1, drawArg1, drawArg2, flagFilterAll, otherBitfieldFilterAny, flagFilterNone, flagFilterAny2);
	else if (lpMan->m_bUncoveredPause) head->drawManyUncoveredPause(flagFilterAny1, drawArg1, drawArg2, flagFilterAll, otherBitfieldFilterAny, flagFilterNone, flagFilterAny2);
	else                               head->drawManyDefault       (flagFilterAny1, drawArg1, drawArg2, flagFilterAll, otherBitfieldFilterAny, flagFilterNone, flagFilterAny2);
}

// Address: 0x00012580
void CActMan::drawOne(CActBase * lpAct, unsigned phase) {
	drawOneInline(this, lpAct, phase);
}

// Address: 0x00012C10
void CActMan::Init() {
	m_lpActExecRoot = NULL;
	if (m_InitState >= 0) {
		m_lpActExecRoot = new CActRoot(NULL, eACTID_NOTINDEXED, eACTFLAG_NONE);
	}
}

// Address: 0x00012C80
// Runs the 14 draw passes of g_drawFuncArgs over the draw list for the current camera. Passes with flag bits 0xC000 are
// stencil passes (probably shadows), drawn unlit with arg1 and then arg2. They need m_bDrawDemoShadows once
// the demo initializer exists, m_bDrawShadows before that. With bTranslated, each pass is drawn
// again under the camera's m_vPortalOffset.
void CActMan::drawAllPasses(eACTFLAG flagFilterAll, BOOL bTranslated) {
	this->m_lpDrawSortRoot  = NULL;
	this->m_lplpDrawSortPtr = &g_lpActMan->m_lpDrawSortRoot;

	for (UINT i = 0; i < 14; i++) {
		SET_SPECULAR(FALSE);
		if (g_drawFuncArgs[i].flagFilterAny &
		    (eACTFLAG_BLENDED1 | eACTFLAG_SORTED1 | eACTFLAG_AFTERSORTED1 |
		     eACTFLAG_BLENDED2 | eACTFLAG_SORTED2 | eACTFLAG_AFTERSORTED2 |
		     eACTFLAG_BLENDED3 | eACTFLAG_SORTED3 | eACTFLAG_AFTERSORTED3)) {
			setAlphaBlendOn();
		} else {
			SET_ALPHA_BLEND(FALSE);
		}

		if (g_drawFuncArgs[i].flagFilterAny & (eACTFLAG_SHADOW1 | eACTFLAG_SHADOW2)) {
			CActBase * lpPlayDemo = g_lpActMan->m_lpActTbl[eACTID_PLAYDEMO];
			// with ?: or if and else this compiles differently
			if (!((lpPlayDemo == NULL && this->m_bDrawShadows) ||
			      (lpPlayDemo != NULL && this->m_bDrawDemoShadows))) continue;
			SET_LIGHTING(FALSE);
			if (g_lightBasePtr == NULL) continue;

			if (g_drawFuncArgs[i].flagFilterAny & eACTFLAG_SHADOW1)
				g_pMGameGLInterface->SetShadowColour(g_lightBasePtr->shadowColour1);
			else
				g_pMGameGLInterface->SetShadowColour(g_lightBasePtr->shadowColour2);
			if (g_pMGameGLInterface->setReverseCull(TRUE) < 0) continue;
			g_pMGameGLInterface->SetStencilIncrementState();

			if (bTranslated) {
				this->drawOnePass(g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg1, -1,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_CAMERA, eACTFLAG_NONE);
				PushMatrix();
				TranslateCoord(&this->m_pCurrentDraw->m_vPortalOffset);
				this->drawOnePass(g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg1, -1,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_CAMERA, eACTFLAG_CAMERA);
				PopMatrix();
			} else {
				this->drawOnePass(g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg1, -1,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_NONE, eACTFLAG_NONE);
			}

			if (g_pMGameGLInterface->SetStencilDecrementState() < 0) continue;

			if (bTranslated) {
				this->drawOnePass(g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg2, -1,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_CAMERA, eACTFLAG_NONE);
				PushMatrix();
				TranslateCoord(&this->m_pCurrentDraw->m_vPortalOffset);
				this->drawOnePass(g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg2, -1,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_CAMERA, eACTFLAG_CAMERA);
				PopMatrix();
			} else {
				this->drawOnePass(g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg2, -1,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_NONE, eACTFLAG_NONE);
			}

			SET_TEXTURE(0, -1);
			SET_TEXTURE(1, -1);

			if (g_drawFuncArgs[i].flagFilterAny & eACTFLAG_SHADOW1) {
				if (g_lightBasePtr->shadowColour1 == g_lightBasePtr->shadowColour2 &&
				           g_lightBasePtr->shadowSpecular1 == g_lightBasePtr->shadowSpecular2) {
					// One colour for both kinds of shadow: nothing is darkened yet (the quad is empty).
					// What layer 2 draws clears the stencil under it, and the second shadow pass
					// darkens the rest with its own.
					RECT all;
					all.left   = -1;
					all.right  = -1;
					all.top    = -1;
					all.bottom = -1;
					g_pMGameGLInterface->DrawScreenQuad(&all);
					g_pMGameGLInterface->setStencilEnable(TRUE);
					g_pMGameGLInterface->setStencilSettings(D3DSTENCILOP_ZERO, D3DCMP_ALWAYS, 1);
				} else {
					g_pMGameGLInterface->DrawScreenQuad(NULL);
					g_pMGameGLInterface->clear(D3DCLEAR_STENCIL);
				}
			} else {
				g_pMGameGLInterface->DrawScreenQuad(NULL);
				g_pMGameGLInterface->setStencilEnable(FALSE);
				g_pMGameGLInterface->setStencilSettings(D3DSTENCILOP_KEEP, D3DCMP_NEVER, 1);
			}
		} else {
			SET_LIGHTING(TRUE);
			setAlphaBlendOn();
			if (bTranslated) {
				drawManyByMode(this, g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg1, g_drawFuncArgs[i].arg2,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_NONE, eACTFLAG_NONE);
				PushMatrix();
				TranslateCoord(&this->m_pCurrentDraw->m_vPortalOffset);
				drawManyByMode(this, g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg1, g_drawFuncArgs[i].arg2,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_NOPORTALCOPY, eACTFLAG_NONE);
				PopMatrix();
			} else {
				this->drawOnePass(g_drawFuncArgs[i].flagFilterAny, g_drawFuncArgs[i].arg1, g_drawFuncArgs[i].arg2,
					flagFilterAll, this->m_pCurrentDraw->m_dwDrawChildMask, eACTFLAG_NONE, eACTFLAG_NONE);
			}
		}
	}
}

// Address: 0x000125E0
void CActMan::drawOnePass(
	eACTFLAG flagFilterAny1,
	int      drawArg1,
	int      drawArg2,
	eACTFLAG flagFilterAll,
	unsigned otherBitfieldFilterAny,
	eACTFLAG flagFilterNone,
	eACTFLAG flagFilterAny2
) {
	eACTFLAG filterNone;
	eACTFLAG filterAny2;

	if (flagFilterNone) {
		if (flagFilterAny2) {
			filterNone = eACTFLAG_NOPORTALCOPY;
			filterAny2 = eACTFLAG_NONE;
		} else {
			filterNone = eACTFLAG_NONE;
			filterAny2 = eACTFLAG_NONE;
		}
	} else {
		filterNone = eACTFLAG_NONE;
		filterAny2 = eACTFLAG_PORTALCOPY;
	}

	drawManyByMode(this, flagFilterAny1, drawArg1, drawArg2, flagFilterAll, otherBitfieldFilterAny, filterNone, filterAny2);
}

// Address: 0x00012680
void CActMan::drawLateTree(CActBase * lpAct) {
	drawLateTreeByMode(this, lpAct);
}

// Address: 0x000126D0
void CActMan::setCoveredPauseNextFrame(BOOL bVal) {
	if (bVal) m_bCoveredPauseNextFrame = TRUE;
	else      m_bNoCoveredPauseNextFrame = TRUE;
}

// Address: 0x000126F0
void CActMan::setEventNextFrame(BOOL bVal) {
	if (bVal) m_bEventNextFrame = TRUE;
	else      m_bNoEventNextFrame = TRUE;
}

// Address: 0x00012710
void CActMan::setFreezeCamNextFrame(BOOL bVal) {
	if (bVal) m_bFreezeCamNextFrame = TRUE;
	else      m_bNoFreezeCamNextFrame = TRUE;
}

// Address: 0x00012730
void CActMan::setUncoveredPauseNextFrame(BOOL bVal) {
	if (bVal) m_bUncoveredPauseNextFrame = TRUE;
	else      m_bNoUncoveredPauseNextFrame = TRUE;
}

// Address: 0x00012750
void CActMan::DrawChildren() {
	this->m_bDrawChildren = TRUE;
}

// Address: 0x00012760
void CActMan::DrawSkip() {
	this->m_bSkipDraw = TRUE;
}

// Address: 0x00012770
void CActMan::Fatal() {
	m_bFatal = TRUE;
	FadeOutMusic(0);
	StopAllSounds();
	
	HANDLE hFile = CreateFile(
		"Z:\\Media\\Cache\\JSRF_FATAL.ERR",
		GENERIC_WRITE,
		0,
		NULL,
		CREATE_ALWAYS,
		FILE_FLAG_NO_BUFFERING,
		NULL
	);

	if (hFile != INVALID_HANDLE_VALUE) {
		CloseHandle(hFile);
	}
}

// Address: 0x000127B0
void CActMan::SetDrawMode(eDRAWMODE Mode) {
	this->m_DrawMode = Mode;
}

// Address: 0x000127C0
void CActMan::SetGlobal(eGLOBAL Index, DWORD dwVal) {
	// Log every change of a global (host/log.cpp)
	if (this->m_Globals[Index] != dwVal) HostGameEvent("global %x: %lx -> %lx", (unsigned)Index, (unsigned long)this->m_Globals[Index], (unsigned long)dwVal);
	this->m_Globals[Index] = dwVal;
	if (dwVal == 0) this->m_GlobalPointers[Index] = NULL;
}

// Address: 0x000127E0
DWORD CActMan::GetGlobal(eGLOBAL Index) {
	return this->m_Globals[Index];
}

// Stores a pointer global whole. GetGlobal sees its low 32 bits, enough for a zero test.
void CActMan::SetGlobalPointer(eGLOBAL Index, void * p) {
	this->m_GlobalPointers[Index] = p;
	this->m_Globals[Index] = (DWORD)(size_t)p;
}

void * CActMan::GetGlobalPointer(eGLOBAL Index) {
	return this->m_GlobalPointers[Index];
}

// Address: 0x000127F0
void CActMan::InsertDrawList(CActBase * lpAct) {
	if (lpAct->m_ActFlag & eACTFLAG_CAMERACHILD) {
		lpAct->m_lpDrawNext = NULL;
		lpAct->m_lplpDrawBeforePtr = NULL;
		lpAct->m_lplplpDrawLastPtr = NULL;
		return;
	}

	// These links are 32-bit pointers on x64 (tools/x64rewrite.py)
	CDrawBase * __ptr32 * __ptr32 * lplplpDrawPtr = (lpAct->m_ActFlag & eACTFLAG_CAMERA) ?
		&m_lplpCamPtr : (CDrawBase * __ptr32 * __ptr32 *)&m_lplpDrawPtr;

	lpAct->m_lplpDrawBeforePtr = (CActBase * __ptr32 *)*lplplpDrawPtr;
	**lplplpDrawPtr = (CDrawBase*)lpAct;
	*lplplpDrawPtr = (CDrawBase * __ptr32 *)&lpAct->m_lpDrawNext;
	lpAct->m_lpDrawNext = NULL;
	lpAct->m_lplplpDrawLastPtr = (CActBase * __ptr32 * __ptr32 *)lplplpDrawPtr;
}

// Address: 0x00012840
void CActMan::DeleteDrawList(CActBase * lpAct) {
	if (!lpAct->m_lplplpDrawLastPtr) return;
	*lpAct->m_lplpDrawBeforePtr = lpAct->m_lpDrawNext;

	if (lpAct->m_lpDrawNext) {
		lpAct->m_lpDrawNext->m_lplpDrawBeforePtr = lpAct->m_lplpDrawBeforePtr;
		return;
	}

	*lpAct->m_lplplpDrawLastPtr = lpAct->m_lplpDrawBeforePtr;
}

// Address: 0x00012870
void CActMan::RegisterAction(eACTID ActID, CActBase * lpAct) {
	if (0 <= ActID && ActID < eACTID_CNT) {
		HostGameEvent("action %x made", (unsigned)ActID);   // host/log.cpp
		this->m_lpActTbl[ActID] = lpAct;
	}
}

// Address: 0x00012890
void CActMan::FreeActID(eACTID ActID) {
	if (0 <= ActID && this->m_lpActTbl[ActID] != NULL) {
		HostGameEvent("action %x gone", (unsigned)ActID);
		this->m_lpActTbl[ActID] = NULL;
	}
}

// Address: 0x000128C0
CActBase * CActMan::GetAction(eACTID ActID) {
	return 0 <= ActID ? this->m_lpActTbl[ActID] : NULL;
}

// Address: 0x000128E0
int CActMan::GetFreeActionID(eACTID Min, eACTID Max) {
	if (Min <= Max) do
		if (this->m_lpActTbl[Min] == NULL) return Min;
		else                               Min = eACTID(Min + 1);
	while (Min <= Max);

	return -1;
}

// Address: 0x00012910
BOOL CActMan::ActionIDAvail(eACTID ActID) {
	return this->m_lpActTbl[ActID] == NULL;
}

// Address: 0x00012930
void CActMan::SwapActID(eACTID ActID1, eACTID ActID2) {
	CActBase * tmp           = this->m_lpActTbl[ActID1];
	this->m_lpActTbl[ActID1] = this->m_lpActTbl[ActID2];
	this->m_lpActTbl[ActID2] = tmp;

	if (this->m_lpActTbl[ActID1] != NULL) this->m_lpActTbl[ActID1]->m_ActID = ActID1;
	if (this->m_lpActTbl[ActID2] != NULL) this->m_lpActTbl[ActID2]->m_ActID = ActID2;
}

// Address: 0x00012980
void CActMan::ClearScreen() {
	g_pMGameGLInterface->setClearColour(this->m_BgColor);
	g_pMGameGLInterface->setViewport(NULL);
	g_pMGameGLInterface->clear(0xFFFFFFFF);
}

// Address: 0x000129B0
void CActMan::EnableDemoShadows() {
	this->m_bDrawDemoShadows = TRUE;
}

// Address: 0x000129C0
void CActMan::SetLogosStarted(BOOL bVal) {
	this->m_bLogosStarted = bVal;
}

// Address: 0x000129D0
void CActMan::initSortDrawList() {
	this->m_lpDrawSortRoot  = NULL;
	this->m_lplpDrawSortPtr = &g_lpActMan->m_lpDrawSortRoot;
}

// Address: 0x000129F0
CActBase * CActMan::getSortList() {
	return this->m_lpDrawSortRoot;
}

// Address: 0x00012A00
void CActMan::InsertDrawSortList(CActBase * lpAct) {
	lpAct->m_lpZSort         = NULL;
	*this->m_lplpDrawSortPtr = lpAct;
	this->m_lplpDrawSortPtr  = &lpAct->m_lpZSort;
}

// Address: 0x000131A0
void CActMan::sortDrawList() {
	sortDrawListInline(this);
}

// Address: 0x00012A20
// One pass of the radix sort behind sortDrawList, on one byte of m_dwZSort. Chains the bins from 255 down to 0.
void CActMan::SortListByByte(DWORD dwSortKeyBitOffset) {
	// Each empty bin's tail pointer starts at its root
	for (int i = 0; i < 256; i++) {
		this->m_lpDrawSortBinRoots[i]  = NULL;
		this->m_lplpDrawSortBinPtrs[i] = &this->m_lpDrawSortBinRoots[i];
	}

	// Keep each bin in list order
	CActBase * lpAct = this->m_lpDrawSortRoot;
	while (lpAct != NULL) {
		unsigned uBin = (lpAct->m_dwZSort >> dwSortKeyBitOffset) & 0xff;
		*this->m_lplpDrawSortBinPtrs[uBin] = lpAct;
		CActBase * __ptr32 * lplpNext = &lpAct->m_lpZSort;
		lpAct = *lplpNext;
		*lplpNext = NULL;
		this->m_lplpDrawSortBinPtrs[uBin] = lplpNext;
	}

	this->m_lpDrawSortRoot  = NULL;
	this->m_lplpDrawSortPtr = &this->m_lpDrawSortRoot;
	for (int i = 255; i >= 0; i--) {
		if (this->m_lpDrawSortBinRoots[i] != NULL) {
			*this->m_lplpDrawSortPtr = this->m_lpDrawSortBinRoots[i];
			this->m_lplpDrawSortPtr  = this->m_lplpDrawSortBinPtrs[i];
		}
	}
}

// Address: 0x00012AC0
void CActMan::SetFallbackBgColor(D3DCOLOR Color, BOOL bUseFallback) {
	this->m_bUseFallbackBgColor = bUseFallback;
	this->m_BgColorFallback     = Color;
}

// Address: 0x00012AE0
CActRoot::CActRoot(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	initFileManager(this);
	new CActSequence(this, eACTID_ACTSEQUENCE, eACTFLAG_NONE);
	new CTrtSoundXbox(this, eACTID_SOUNDMANAGER, eACTFLAG_NONE);
	new CTrtADXStreamManagerXbox(this, eACTID_ADXSTREAMMANAGER, eACTFLAG_NONE);
	new CFadeManager(NULL, eACTID_FADEMANAGER, eACTFLAG_CAMERA);
}

// Address: 0x00012BE0
CActRoot::~CActRoot() {
}

// Address: 0x000131F0
// Draws the camera list in four phases, then the plain draw list:
// 1. eACTFLAG_DRAWFIRST cameras. If any drew children, the back buffer is restored and cleared.
// 2. The other cameras with phase argument 0x13
// 3. The same cameras with phase argument 0x14
// 4. eACTFLAG_DRAWLAST cameras, sorted by m_dwZSort, without fog
extern "C" void HostEndScene(void);   // host/device.cpp

void CActMan::drawCameras() {
	BOOL bDrewFirst = FALSE;
	CDrawBase * lpCam;

	this->m_pCurrentDraw = this->m_lpCamRoot;
	if (this->m_lpCamRoot != NULL) {
		while (this->m_pCurrentDraw != NULL) {
			if (this->m_pCurrentDraw->m_ActFlag & eACTFLAG_DRAWFIRST) {
				this->m_CurrentDrawActID     = this->m_pCurrentDraw->m_ActID;
				this->m_CurrentDrawViewIndex = this->m_pCurrentDraw->m_ViewIndex;
				IdentityMatrix();
				setAlphaBlendOn();
				this->m_bDrawChildren = FALSE;
				drawOneInline(this, this->m_pCurrentDraw, eDRAWPHASE_CAMERA);
				if (this->m_bDrawChildren) {
					bDrewFirst = TRUE;
					if (g_pMGameGLInterface->BeginScene() >= 0) {
						this->drawAllPasses(eACTFLAG_REFLECTED, FALSE);
						setAlphaBlendOn();
						drawEarlyTreeByMode(this, this->m_pCurrentDraw->m_lpChild);
						setAlphaBlendOn();
						this->m_bDrawChildren = FALSE;
						this->drawOne(this->m_pCurrentDraw, eDRAWPHASE_AFTERCAMERA);
						if (this->m_bDrawChildren) this->drawLateTree(this->m_pCurrentDraw->m_lpChild);
						g_pMGameGLInterface->EndScene();
					}
				}
			}
			this->m_pCurrentDraw = (CDrawBase *)this->m_pCurrentDraw->m_lpDrawNext;
		}

		// Back to the back buffer after a camera drew to its own target
		if (bDrewFirst) {
			SET_RENDER_TARGET(-1);
			g_pMGameGLInterface->setClearColour(this->m_BgColor);
			g_pMGameGLInterface->setViewport(NULL);
			g_pMGameGLInterface->clear(0xffffffff);
		}
	}

	this->m_pCurrentDraw = this->m_lpCamRoot;
	while (this->m_pCurrentDraw != NULL) {
		this->m_CurrentDrawActID     = this->m_pCurrentDraw->m_ActID;
		this->m_CurrentDrawViewIndex = this->m_pCurrentDraw->m_ViewIndex;
		IdentityMatrix();
		if (!(this->m_pCurrentDraw->m_ActFlag & (eACTFLAG_DRAWFIRST | eACTFLAG_DRAWLAST))) {
			setAlphaBlendOn();
			this->m_bDrawChildren = FALSE;
			drawOneInline(this, this->m_pCurrentDraw, eDRAWPHASE_CAMERA);
			if (this->m_bDrawChildren &&
			    g_pMGameGLInterface->BeginScene() >= 0) {
				eACTFLAG flags = this->m_pCurrentDraw->m_ActFlag;
				if (!(flags & eACTFLAG_NODRAWLIST)) {
					if (flags & eACTFLAG_CAMERAPORTALCOPY) this->drawAllPasses(eACTFLAG_NONE, TRUE);
					else                  this->drawAllPasses(eACTFLAG_NONE, FALSE);
				}
				setAlphaBlendOn();
				drawEarlyTreeByMode(this, this->m_pCurrentDraw->m_lpChild);
				g_pMGameGLInterface->EndScene();
			}
		}
		this->m_pCurrentDraw = (CDrawBase *)this->m_pCurrentDraw->m_lpDrawNext;
	}
	SET_RENDER_TARGET(-1);

	if (g_pMGameGLInterface->BeginScene() < 0) return;

	this->m_pCurrentDraw = this->m_lpCamRoot;
	while (this->m_pCurrentDraw != NULL) {
		this->m_CurrentDrawActID     = this->m_pCurrentDraw->m_ActID;
		this->m_CurrentDrawViewIndex = this->m_pCurrentDraw->m_ViewIndex;
		if (!(this->m_pCurrentDraw->m_ActFlag & (eACTFLAG_DRAWFIRST | eACTFLAG_DRAWLAST))) {
			this->m_bDrawChildren = FALSE;
			drawOneInline(this, this->m_pCurrentDraw, eDRAWPHASE_AFTERCAMERA);
			if (this->m_bDrawChildren) drawLateTreeByMode(this, this->m_pCurrentDraw->m_lpChild);
		}
		this->m_pCurrentDraw = (CDrawBase *)this->m_pCurrentDraw->m_lpDrawNext;
	}

	// Sort the cameras kept out of phases 2 and 3 by m_dwZSort
	this->m_pCurrentDraw    = this->m_lpCamRoot;
	this->m_lpDrawSortRoot  = NULL;
	this->m_lplpDrawSortPtr = &g_lpActMan->m_lpDrawSortRoot;
	UINT nSorted = 0;
	while (this->m_pCurrentDraw != NULL) {
		lpCam = this->m_pCurrentDraw;
		if (lpCam->m_ActFlag & eACTFLAG_DRAWLAST) {
			CActMan * lpMan = g_lpActMan;
			lpCam->m_lpZSort         = NULL;
			*lpMan->m_lplpDrawSortPtr = lpCam;
			nSorted++;
			lpMan->m_lplpDrawSortPtr  = &lpCam->m_lpZSort;
		}
		this->m_pCurrentDraw = (CDrawBase *)this->m_pCurrentDraw->m_lpDrawNext;
	}
	sortDrawListInline(g_lpActMan);

	// End of the scene for the render scale and HDR (host/device.cpp). Overlays follow.
	HostEndScene();

	// Phase 4: the sorted cameras, with fog off
	if (nSorted > 0) {
		g_pMGameGLInterface->clear(D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL);
		BOOL bFog = g_fogEnable;
		SET_FOG(FALSE);
		this->m_pCurrentDraw = (CDrawBase *)g_lpActMan->m_lpDrawSortRoot;
		while (this->m_pCurrentDraw != NULL) {
			this->m_CurrentDrawActID     = this->m_pCurrentDraw->m_ActID;
			this->m_CurrentDrawViewIndex = this->m_pCurrentDraw->m_ViewIndex;
			IdentityMatrix();
			setAlphaBlendOn();
			this->m_bDrawChildren = FALSE;
			drawOneInline(this, this->m_pCurrentDraw, eDRAWPHASE_CAMERA);
			if (this->m_bDrawChildren) {
				if (!(this->m_pCurrentDraw->m_ActFlag & eACTFLAG_NODRAWLIST))
					this->drawAllPasses(eACTFLAG_NONE, FALSE);
				setAlphaBlendOn();
				this->m_bDrawChildren = FALSE;
				this->drawOne(this->m_pCurrentDraw, eDRAWPHASE_AFTERCAMERA);
				if (this->m_bDrawChildren) this->drawLateTree(this->m_pCurrentDraw->m_lpChild);
			}
			this->m_pCurrentDraw = (CDrawBase *)this->m_pCurrentDraw->m_lpZSort;
		}
		SET_FOG(bFog);
	}

	if (this->m_lpDrawRoot != NULL) {
		setAlphaBlendOn();
		this->drawOnePass(eACTFLAG_DRAWAFTERCAMERAS, 0, 0, eACTFLAG_NONE, 1, eACTFLAG_NONE, eACTFLAG_NONE);
	}
	g_pMGameGLInterface->EndScene();
}

// Address: 0x00013930
// Draws one frame and records its performance counters
void CActMan::draw() {
	LARGE_INTEGER start;
	LARGE_INTEGER end;
	QueryPerformanceCounter(&start);

	g_pMGameGLInterface->setRenderTargetFromArray(-1);
	g_texIndex = -1;
	g_pMGameGLInterface->setClearColour(this->m_BgColor);
	g_pMGameGLInterface->setViewport(NULL);
	g_pMGameGLInterface->clear(0xffffffff);

	for (UINT stage = 0; stage < 4; stage++) {
		g_texIndexPerStage[stage] = -1;
		g_pMGameGLInterface->setTextureByIndex(stage, -1);
	}
	g_pMGameGLInterface->setAlphaBlendEnabled(FALSE);
	g_alphaBlendEnabled = FALSE;
	g_pMGameGLInterface->setSpecularEnable(FALSE);
	g_specularEnable = FALSE;
	g_pMGameGLInterface->setTexCoordIndex(0, 0);
	g_pMGameGLInterface->setTexCoordIndex(1, 1);
	g_pMGameGLInterface->setTexCoordIndex(2, 2);
	g_pMGameGLInterface->setTexCoordIndex(3, 3);

	if (!this->m_bSkipDraw) {
		SkipPromptText();
		FreeCamText();
		NetChatText();
		NetGangHud();
		SpeedText();
		NetRaceHud();
		MenuKeyHints();
		this->drawCameras();
		SkipPromptRing();
	}

	g_pMGameGLInterface->getPerfCounters(&this->m_PerfCounters);
	QueryPerformanceCounter(&end);
	g_timer.calculateElapsedTime(&this->m_DrawPerfCount, start, end);
}

extern "C" int HostSkipDraw(void);   // host/device.cpp
extern "C" void HostNetTick(void);   // host/input.cpp: in a network session, waits for every player's pad
void NetGhostsTick();                // Player/NetGhost.cpp: the other online players
void NetGraffitiTick();              // Graffiti/NetGraffiti.cpp: their graffiti
void SnowTick();                     // Stage/Snow.cpp
void PhotoTick();                    // Event/PlayerCameraModes.cpp
extern "C" void HostPhotoStop(int stop);
BOOL PauseAllSounds(int paused);

// Address: 0x00013A80
void CActMan::RunFrame() {
	TickRateBegin();
	// Apply the state changes requested last frame. Each one zeroes the start button, or the same press would be seen
	// again. Only on 60 Hz frames: the first tick registers the stage, objects and triggers for the new state before
	// anything moves. Changed on another tick, players would have no ground until the next frame.
	if (g_tick60) {
		if (m_bCoveredPauseNextFrame)     { DisarmButtons(); m_bCoveredPause   = TRUE;  }
		if (m_bNoCoveredPauseNextFrame)   { DisarmButtons(); m_bCoveredPause   = FALSE; }
		if (m_bEventNextFrame)            { DisarmButtons(); m_bEvent          = TRUE;  }
		if (m_bNoEventNextFrame)          { DisarmButtons(); m_bEvent          = FALSE; }
		if (m_bFreezeCamNextFrame)        { DisarmButtons(); m_bFreezeCam      = TRUE;  }
		if (m_bNoFreezeCamNextFrame)      { DisarmButtons(); m_bFreezeCam      = FALSE; }
		if (m_bUncoveredPauseNextFrame)   { DisarmButtons(); m_bUncoveredPause = TRUE;  }
		if (m_bNoUncoveredPauseNextFrame) { DisarmButtons(); m_bUncoveredPause = FALSE; }
		m_bCoveredPauseNextFrame     = FALSE;
		m_bNoCoveredPauseNextFrame   = FALSE;
		m_bEventNextFrame            = FALSE;
		m_bNoEventNextFrame          = FALSE;
		m_bFreezeCamNextFrame        = FALSE;
		m_bNoFreezeCamNextFrame      = FALSE;
		m_bUncoveredPauseNextFrame   = FALSE;
		m_bNoUncoveredPauseNextFrame = FALSE;
	}

	HostNetTick();
	NetGhostsTick();
	NetGraffitiTick();
	readInput();
	TickRateInputRead();
	// Skip drawing on ticks the GPU can't keep up with, to hold the game's speed. DrawSkip hides every tick of its 60
	// Hz frame (the mission uses it while moving the players and the camera).
	static BOOL s_hidden;
	BOOL skip = HostSkipDraw() ? TRUE : FALSE;
	if (g_tick60) s_hidden = FALSE;
	this->m_bSkipDraw = FALSE;
	// Photo mode stops the game for whole 60 Hz frames, so what the last one registered stays
	static BOOL s_stopped;
	if (g_tick60 && HostPhoto() != s_stopped) {
		if (this->m_bCoveredPause || this->m_bEvent || this->m_bFreezeCam || this->m_bUncoveredPause) HostPhotoStop(FALSE);
		if (HostPhoto() != s_stopped) PauseAllSounds(s_stopped = HostPhoto());
	}
	if (s_stopped) PhotoTick();
	else {
		this->ActionExec();
		SnowTick();
	}
	if (this->m_bSkipDraw) s_hidden = TRUE;
	this->m_bSkipDraw = skip || s_hidden;
	TickRateDraw(!this->m_bSkipDraw && this->m_DrawMode == eDRAWMODE_YES);
	if (s_stopped) g_draw60 = FALSE, g_drawStep = g_tickStep = 0.0f;   // nothing advances while drawing either
	TickRateInputFrameEnd();

	if (this->m_DrawMode == eDRAWMODE_YES) {
		rdtsc();

		this->m_Color        = ((GSCHANNEL(COLOR_R) << 8 | GSCHANNEL(COLOR_G)) << 8) | GSCHANNEL(COLOR_B);
		this->m_AmbientColor = ((GSCHANNEL(AMBIENT_R) << 8 | GSCHANNEL(AMBIENT_G)) << 8) | GSCHANNEL(AMBIENT_B);
		this->m_ShadowColor  = (((GSCHANNEL(SHADOWCOLOR_A) << 8 | GSCHANNEL(SHADOWCOLOR_R)) << 8 | GSCHANNEL(SHADOWCOLOR_G)) << 8) | GSCHANNEL(SHADOWCOLOR_B);
		if (!this->m_bUseFallbackBgColor) {
			this->m_BgColor = ((GSCHANNEL(BGCOLOR_R) << 8 | GSCHANNEL(BGCOLOR_G)) << 8) | GSCHANNEL(BGCOLOR_B);
		} else {
			this->m_BgColor = this->m_BgColorFallback;
		}

		CLightingAction * lighting = (CLightingAction *)this->m_lpActTbl[eACTID_LIGHTINGACTION];
		if (lighting) {
			lighting->setAmbientColour(this->m_AmbientColor);
			lighting->setColour(this->m_Color);
		}

		g_gammaRamp->setGammaRampChannel(GS(G_CONTRAST_R), GS(G_LUMINANCE_R), CHANNEL_R);
		g_gammaRamp->setGammaRampChannel(GS(G_CONTRAST_G), GS(G_LUMINANCE_G), CHANNEL_G);
		g_gammaRamp->setGammaRampChannel(GS(G_CONTRAST_B), GS(G_LUMINANCE_B), CHANNEL_B);
		g_gammaRamp->commitGammaRamp();

		g_pMGameGLInterface->setMipMapLODBias(0, GS(MIPMAPLOD_BIAS));
		g_pMGameGLInterface->setMipMapLODBias(1, GS(MIPMAPLOD_BIAS));

		this->draw();

		if (this->m_bDrawProfilingInfo) {
			SET_RENDER_TARGET(-1);
			if (g_pMGameGLInterface->BeginScene() >= 0) {
				SET_TEXTURE_OP(0, eTEXTUREOP_MODULATECOLOUR);
				SET_TEXTURE(0, -1);
				SET_TEXTURE(1, -1);
				g_lpTimesNewRoman->drawFormat(50, 300,   "Object=%d", g_objectCount);
				g_objectCount = 0;
				g_lpTimesNewRoman->drawFormat(50, 320, "Fps=%d", this->m_PerfCounters.fps);
				g_lpTimesNewRoman->drawFormat(50, 340, "Tps=%d", this->m_PerfCounters.trianglesPerSecond);
				g_lpTimesNewRoman->drawFormat(50, 360, "Tpf=%d", this->m_PerfCounters.frameTriangleCnt);
				g_lpTimesNewRoman->drawFormat(50, 380, "Exec =%dus", this->m_ExecPerfCount.QuadPart);
				g_lpTimesNewRoman->drawFormat(50, 400,   "Draw =%dus", this->m_DrawPerfCount.QuadPart);
				SET_TEXTURE_OP(0, eTEXTUREOP_MODULATE);
				DrawDebugExtras();
				g_pMGameGLInterface->EndScene();
			}
		}
		if (!this->m_bSkipDraw) g_pMGameGLInterface->swapDefault();
	} else if (this->m_DrawMode == eDRAWMODE_WAITVBLANK) {
		while (!this->m_bSkipDraw && getVblankCount() == this->m_dwVblankCount) {}
		this->m_DrawMode = eDRAWMODE_YES;
		if (!this->m_bSkipDraw) g_pMGameGLInterface->swapDefault();
	}

	if (g_tick60 && !s_stopped) {
		this->m_dwFrameCount++;
		this->m_dwAnimFrame++;
	}
}

// Address: 0x00013F80
int CActMan::RunMainLoop() {
	if (this->m_InitState >= 0) while (true) {
		if (!this->m_bFatal) this->RunFrame();
		else {
			readInput();
			Sleep(16);
		}
	} else return -1;
}

// Address: 0x001EB880
SDrawFuncArgs g_drawFuncArgs[14] = {
	{ eACTFLAG_OPAQUE1, eDRAWPHASE_OPAQUE1, -1 },
	{ eACTFLAG_BLENDED1, eDRAWPHASE_BLENDED1, -1 },
	{ eACTFLAG_SORTED1, eDRAWPHASE_DEPTH1, eDRAWPHASE_SORTED1 },
	{ eACTFLAG_AFTERSORTED1, eDRAWPHASE_AFTERSORTED1, -1 },
	{ eACTFLAG_SHADOW1, eDRAWPHASE_SHADOWINCR1, eDRAWPHASE_SHADOWDECR1 },
	{ eACTFLAG_OPAQUE2, eDRAWPHASE_OPAQUE2, -1 },
	{ eACTFLAG_BLENDED2, eDRAWPHASE_BLENDED2, -1 },
	{ eACTFLAG_SORTED2, eDRAWPHASE_DEPTH2, eDRAWPHASE_SORTED2 },
	{ eACTFLAG_AFTERSORTED2, eDRAWPHASE_AFTERSORTED2, -1 },
	{ eACTFLAG_SHADOW2, eDRAWPHASE_SHADOWINCR2, eDRAWPHASE_SHADOWDECR2 },
	{ eACTFLAG_OPAQUE3, eDRAWPHASE_OPAQUE3, -1 },
	{ eACTFLAG_BLENDED3, eDRAWPHASE_BLENDED3, -1 },
	{ eACTFLAG_SORTED3, eDRAWPHASE_DEPTH3, eDRAWPHASE_SORTED3 },
	{ eACTFLAG_AFTERSORTED3, eDRAWPHASE_AFTERSORTED3, -1 }
};
