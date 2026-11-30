/* A panel of the 0x1167 object (CPauseScreen): the pins (vtable 0x001D2AE8, 0x210 bytes, MissionMap). */
#ifndef CPINPANEL_HPP
#define CPINPANEL_HPP

#include "../Event/Action.hpp"


// Panel of the 0x1167 object: the pins (vtable 0x1D2AE8, 0x210 bytes). Its Exec0Default
// has the body of CPauseMap's (0x113CD0, the linker kept that copy).
struct CPinPanel : CDrawBase {
    Progress * panels[23];    // 0x98, SPRNORM 0xA7-0xBD, for the ones the owner flags
    Progress * marks[23];     // 0xF4, SPRNORM 0xBE-0xD4
    float progress;                 // 0x150
    float speed;                    // 0x154, 1 or -1: the fade goes 0 to 1.5 and back
    BYTE pad_0x158[0x1D8 - 0x158];
    D3DVECTOR eye;                  // 0x1D8, from g_pinPanelEye
    int angles[3];                  // 0x1E4, from g_pinPanelAngles in 16-bit angles
    D3DVECTOR target;               // 0x1F0, from g_pinPanelTarget
    D3DVECTOR offset;               // 0x1FC, (-32, 24, 42)
    int spare1_MAYBE;
    int spare2_MAYBE;

    CPinPanel(CActBase *, eACTID, eACTFLAG);
    virtual ~CPinPanel();
    virtual void Exec0Default();
    virtual void Exec0CoveredPause();
    virtual void DrawListCoveredPause(unsigned pass);
    void Exec0Event() { Exec0Default(); }
    void Exec0FreezeCam() { Exec0Default(); }
};

#endif
