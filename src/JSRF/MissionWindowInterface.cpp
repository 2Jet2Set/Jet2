/* JSRF Decompilation: JSRF/MissionWindowInterface.cpp
Functions 0x00106B90-0x00107480: the interface to the windows of the mission manager (the
actions 0x115E-0x1162, class CMissionWindow of the next object).

Evidence for the edges. The previous object (vtable 0x001D1FD8, PopupSprite) ends with the
jump table and the byte table of its draw (0x00106B74, 0x00106B80); 0x00106B90 starts a run of
plain functions (no vtable, no exception handler) that all begin with the same check of an
action id against the range 0x115E-0x1162 and call a method of that action with the other
arguments. The run ends with four mission script commands (0x00107260-0x00107480, the last with a jump
table at 0x00107484). The next object starts at 0x001077C0, the first method of the class they call
(the constructor of the window, whose vtable is 0x001D2020).

Most of them test the id first and then ask the action manager, a few ask first and then
test. The ids 0x115E-0x1162 are the windows of the four players and the shared one;
UpdatePlayerWindowSprite takes a player action (0x4C-0x4F), reads the id of its window from the word at 0x23C and
points the window at a point of g_pointRegistry.
*/

#include "MissionWindowInterface.hpp"
#include "CTalkEvent.hpp"   // PlayerCamera
#include "MessageWindowCalls.hpp"   // SetManagerObjects, ShowOverlay2Sub
#include "CPointRegistry.hpp"

// Address: 0x00106B90
// Status: matching
void __cdecl SetWindowPartFlags(UINT ActID, UINT mask, int on) {
	CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
	if (ActID >= 0x115E && ActID <= 0x1162 && window != NULL) {
		window->SetPartFlags(mask, on);
	}
}

// Address: 0x00106BD0
// Status: matching
void __cdecl SetWindowParts(UINT ActID, UINT mask, int make) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->SetParts(mask, make);
		}
	}
}

// Address: 0x00106C10
// Status: matching
// Sets (on != 0) or clears the state of the window, with the entry (below 0x17: the
// window itself, otherwise through SetWindowParts and bit 0x80000), and tells the window about
// the flags 0x20000000 and 0x10000000 of its word at 0x1700.
void __cdecl SetWindowEffectState(UINT ActID, UINT entry, int point, int on) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (on != 0) {
			if (entry < 0x17) {
				if (window == NULL) {
					return;
				}
				window->SetEffectPart(0, entry, point, on);
			} else {
				SetWindowParts(ActID, 0x80000, on);
			}
			if (window != NULL) {
				window->windowFlags |= 0x20000000;
				window->SetHudPartMask(8, 0x20000000, TRUE);
			}
		} else {
			if (window != NULL) {
				window->SetEffectPart(0, entry, point, 0);
				window->windowFlags &= ~0x20000000;
				window->SetHudPartMask(8, 0x20000000, FALSE);
				window->SetHudPartMask(8, 0x10000000, TRUE);
			}
			SetWindowParts(ActID, 0x80000, 0);
		}
	}
}

// Address: 0x00106D00
// Status: matching
void __cdecl SetWindowEffectPart(UINT ActID, int point, int on) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->SetEffectPart(1, 0, point, on);
		}
	}
}

// Address: 0x00106D40
// Status: matching
void __cdecl MakeWindowCounter(UINT ActID, int part, int count, int total, int extra_MAYBE) {
	CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
	if (ActID >= 0x115E && ActID <= 0x1162 && window != NULL) {
		window->MakeCounter(part, count, total, extra_MAYBE);
	}
}

// Address: 0x00106D90
// Status: matching
// Passes the figures of the mission (the block that CMission::FillMissionStats fills) to the window:
// mode 0 (when the window shows bit 0x8000 of its word at 0x16AC) the first two, mode 1 (bit
// 0x4000) the third and the sum of the fourth and the fifth.
void __cdecl SetWindowMissionFigures(UINT ActID, UINT mode) {
	MissionStats block;
	CMission * mission = (CMission *)g_lpActMan->GetAction(eACTID_MISSION);
	if (mission != NULL) {
		mission->FillMissionStats(&block);
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (ActID >= 0x115E && ActID <= 0x1162 && window != NULL) {
			switch (mode) {
			case 0:
				if (*(UINT *)((BYTE *)window + 0x16AC) & 0x8000) {
					window->MakeCounter(1, block.finishedTags, block.totalTags, 0);
				}
				break;
			case 1:
				if (*(UINT *)((BYTE *)window + 0x16AC) & 0x4000) {
					window->MakeCounter(1, block.extraCount_MAYBE + block.objectsDefeated, block.objectsTotal, 0);
				}
				break;
			}
		}
	}
}

// Address: 0x00106E50
// Status: matching
// Sets the text of the window by kind (0-3, each with its own words at 0x16C4-0x16E0) and
// tells it to redraw.
void __cdecl SetWindowValues_MAYBE(UINT ActID, UINT type, int first, int second, int third) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			switch (type) {
			case 0:
				*(int *)((BYTE *)window + 0x16DC) = first;
				*(int *)((BYTE *)window + 0x16E0) = second;
				break;
			case 1:
				*(int *)((BYTE *)window + 0x16C4) = first;
				break;
			case 2:
				*(int *)((BYTE *)window + 0x16CC) = first;
				*(int *)((BYTE *)window + 0x16D0) = second;
				*(int *)((BYTE *)window + 0x16D4) = third;
				break;
			case 3:
				*(int *)((BYTE *)window + 0x16C8) = first;
				break;
			}
			window->MakeFlaggedPart(type);
		}
	}
}

// Address: 0x00106F10
// Status: matching
void __cdecl Clear(UINT ActID, eCLEARTYPE Type) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->ShowClearScreen(Type);
		}
	}
}

// Address: 0x00106F40
// Status: matching
void __cdecl ShowWindowMenu(UINT ActID, int kind) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->ShowMenu(kind);
		}
	}
}

// Address: 0x00106F70
// Status: matching
int __cdecl IsWindowClearScreenGone(UINT ActID) {
	int result = 0;
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			result = window->IsClearScreenGone();
		}
		return result;
	}
	return 0;
}

// Address: 0x00106FB0
// Status: matching
int __cdecl MenuSelection_MAYBE(UINT textOverlayID_MAYBE) {
	int result = 0;
	if (textOverlayID_MAYBE >= 0x115E && textOverlayID_MAYBE <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)textOverlayID_MAYBE);
		if (window != NULL) {
			result = window->MenuClosedEntry();
		}
		return result;
	}
	return 0;
}

// Address: 0x00106FF0
// Status: matching
// Points the window of the player playerId (0x4C-0x4F) at the point key of g_pointRegistry:
// operation picks the call (0 with the point, 1 and 2 with a flag, 3 without).
void __cdecl UpdatePlayerWindowSprite(UINT playerId, UINT key, UINT operation) {
	if (playerId >= 0x4C && playerId <= 0x4F) {
		CActBase * player = g_lpActMan->GetAction((eACTID)playerId);
		if (player != NULL) {
			CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction(*(eACTID *)((BYTE *)player + 0x23C));
			if (window != NULL) {
				struct RegisteredPoint * point = g_pointRegistry.FindPoint(key);
				if (point != NULL) {
					switch (operation) {
					case 0:
						window->AddSprite(key, (int)point, FALSE);
						break;
					case 1:
						window->SetSpriteSpeed(key, TRUE, FALSE);
						break;
					case 2:
						window->SetSpriteSpeed(key, FALSE, FALSE);
						break;
					case 3:
						window->RemoveSprites(key, FALSE);
						break;
					}
				}
			}
		}
	}
}

// Address: 0x001070A0
// Status: matching
// The same four calls as UpdatePlayerWindowSprite, with a point given by the caller and the flag set.
void __cdecl UpdateWindowSprite(UINT ActID, UINT key, int point, UINT operation) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			switch (operation) {
			case 0:
				window->AddSprite(key, point, TRUE);
				break;
			case 1:
				window->SetSpriteSpeed(key, TRUE, TRUE);
				break;
			case 2:
				window->SetSpriteSpeed(key, FALSE, TRUE);
				break;
			case 3:
				window->RemoveSprites(key, TRUE);
				break;
			}
		}
	}
}

// Address: 0x00107130
// Status: matching
void __cdecl StartWindowCanAnimation(UINT ActID) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->StartCanAnimation();
		}
	}
}

// Address: 0x00107160
// Status: matching
void __cdecl UseCanPowerUp(UINT ActID, int count) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->UseCanPowerUp_overlay_MAYBE(count);
		}
	}
}

// Address: 0x00107190
// Status: matching
// A static member of PlayerCamera (PlayerHelpers calls it as such: it shows the
// can count); it does not use the camera.
void PlayerCamera::SetOverlaySprayCans(eACTID overlay, int cans) {
	if ((UINT)overlay >= 0x115E && (UINT)overlay <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction(overlay);
		if (window != NULL) {
			window->SetSprayCans(cans);
		}
	}
}

// Address: 0x001071C0
// Status: matching
void __cdecl MakeWindowThrowOrFall(UINT ActID, int type, int modelKind, float throwAngle) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->MakeThrowOrFall(type, modelKind, throwAngle);
		}
	}
}

// Address: 0x00107200
// Status: matching
void __cdecl FadeWindowPictures(UINT ActID, int direction) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			window->FadePictures(direction);
		}
	}
}

// Address: 0x00107230
// Status: matching
// Without a window (id out of range, or no action) the answer is 1.
BOOL __cdecl IsWindowPictureFadeDone(UINT ActID) {
	if (ActID >= 0x115E && ActID <= 0x1162) {
		CMissionWindow * window = (CMissionWindow *)g_lpActMan->GetAction((eACTID)ActID);
		if (window != NULL) {
			return window->IsPictureFadeDone();
		}
	}
	return TRUE;
}

// Declared here: the headers of these redefine types of the others
void SetFadeEndColour(DWORD packed, float fSpeed);
void __cdecl CloseBars(float frames);
void __cdecl OpenBars(float frames);

// Address: 0x00107260
// Status: matching
// The command arguments of the mission scripts (args[0] picks the player 0-3, args[1] the
// overlay, 0-2): the camera of the player (the word at 0x8D8 of the player) holds the id of its
// window at 0x23C.
void showOverlay1(CmdArg * args) {
	CActBase * player = g_lpActMan->GetAction((eACTID)(args[0].i + 0xC));
	if (player != NULL) {
		CActBase * camera = g_lpActMan->GetAction(*(eACTID *)((BYTE *)player + 0x8D8));
		if (camera != NULL && (UINT)args[1].i <= 2) {
			MakeWindowCounter(*(UINT *)((BYTE *)camera + 0x23C), 0, args[1].i, 0, -1);
		}
	}
}

// Address: 0x001072B0
// Status: matching
// Only the overlay 0 of the player: sets (flag) or clears the 0x80000 bit of its window.
void __cdecl SetPlayerOverlayFlag(CmdArg * args, int flag) {
	CActBase * player = g_lpActMan->GetAction((eACTID)(args[0].i + 0xC));
	if (player != NULL) {
		CActBase * camera = g_lpActMan->GetAction(*(eACTID *)((BYTE *)player + 0x8D8));
		if (camera != NULL && args[1].i == 0) {
			if (flag != 0) {
				SetWindowParts(*(UINT *)((BYTE *)camera + 0x23C), 0x80000, 1);
				return;
			}
			SetWindowParts(*(UINT *)((BYTE *)camera + 0x23C), 0x80000, 0);
		}
	}
}

// Address: 0x00107320
// Status: matching
void showOverlay2(CmdArg * lpArg) {
	ShowOverlay2Sub((eOVERLAY2)lpArg->i, 0, 0, -1);
}

// Address: 0x00107340
// Status: matching
// The fade and window effects of the mission scripts. Type 0 is the one with the float (the
// argument in args[1] as unsigned), 1 fades to black or clear, 2-10 pass a bit mask of the
// effect to SetManagerObjects.
void __cdecl ScriptFade(CmdArg * args, int flag) {
	switch (args[0].i) {
	case 0:
		if (flag != 0) {
			OpenBars((float)(UINT)args[1].i);
			return;
		}
		CloseBars((float)(UINT)args[1].i);
		return;
	case 1:
		if (flag != 0) {
			SetFadeEndColour(0xFF000000, 0.016666668f);
			return;
		}
		SetFadeEndColour(0, 0.016666668f);
		return;
	case 2:
		SetManagerObjects(0x4000000, 0, flag);
		return;
	case 3:
		SetManagerObjects(0x2000000, 0, flag);
		return;
	case 4:
		SetManagerObjects(0x1000000, 0, flag);
		return;
	case 5:
		SetManagerObjects(0x800000, 0, flag);
		return;
	case 6:
		SetManagerObjects(0x400000, 0, flag);
		return;
	case 7:
		SetManagerObjects(0x200000, 0, flag);
		return;
	case 8:
		SetManagerObjects(0x100000, 0, flag);
		return;
	case 9:
		SetManagerObjects(0x80000, 0, flag);
		return;
	case 10:
		SetManagerObjects(2, 0, flag);
		return;
	}
}
