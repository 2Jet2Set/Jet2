/* Window at 0x110EE0-0x1118EF, vtable 0x1D2788. */
#ifndef PAUSEWINDOW_HPP
#define PAUSEWINDOW_HPP
#include "../Effect/EffectModel.hpp"

#include "../Mission/MissionStats.hpp"

struct CPauseWindow : CActBase {
    int confirmFlags;
    Progress * panelTop_MAYBE;
    Progress * panelBottom_MAYBE;
    Progress * extraSprite_MAYBE;
    Progress * counterIcon;
    Motion * counterAnim;
    float counterFrame;
    Progress * background;
    Progress * introSprite;
    Motion * introAnim;
    float introFrame;
    D3DVECTOR position;
    UINT state;                       // 0x7C
    UINT previousState;               // 0x80
    DWORD spare_MAYBE;
    int closed;                       // 0x88, output of the confirmation box
    int choice;                       // 0x8C
    eACTID childId;                    // 0x90
    UINT file;
    UINT variant;
    int extra_MAYBE;
    PauseOptions * settings;   // 0xA0, mission block's final pointer

    CPauseWindow(CActBase *, eACTID, eACTFLAG, int, int);
    virtual ~CPauseWindow();
    virtual void Exec0Default();
    virtual void DrawListDefault(unsigned pass);
    void Exec0Event() { Exec0Default(); }
    void Exec0CoveredPause() { Exec0Default(); }
    void DrawListEvent(unsigned pass) { DrawListDefault(pass); }
    void DrawListCoveredPause(unsigned pass) { DrawListDefault(pass); }
    void WaitForAPress();
    BOOL CheckReconnect();
};

// The next object's constructor is at 0x111DF0; its vtable at 0x1D27C8
// and 0x188-byte allocation establish its identity and size.
#include "../Mission/CMissionMap.hpp"
#endif
