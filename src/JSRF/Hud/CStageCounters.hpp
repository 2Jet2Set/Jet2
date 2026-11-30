/* A panel of the 0x1167 object (CPauseScreen): the stage counters (vtable 0x001D2AA8, 0x1A0 bytes,
MissionMap). */
#ifndef CSTAGECOUNTERS_HPP
#define CSTAGECOUNTERS_HPP

#include "../Event/Action.hpp"


// Panel of the 0x1167 object: the stage counters (vtable 0x1D2AA8, 0x1A0 bytes)
struct CStageCounters : CActBase {
    Progress * panelTop_MAYBE;
    Progress * panelBottom_MAYBE;
    Progress * pageSprite0;
    Progress * pageSprite1;
    Progress * spareSprite1_MAYBE;
    Progress * spareSprite2_MAYBE;
    Progress * counterIcon;
    Motion * animation1;    // 0x60
    float frame1;                   // 0x64
    Progress * background;
    Progress * introSprite;      // FileGet(eFILETYPE_MISC, 0, 1, 0x10) for kinds 4 and 0xC
    Motion * introAnim;    // 0x70
    float introFrame;                   // 0x74
    Progress * bonusSprite_MAYBE;
    Motion * animation2;    // 0x7C
    float frame2;                   // 0x80
    D3DVECTOR position;             // 0x84
    BYTE pad_0x90[0x190 - 0x90];
    int count1_MAYBE;
    int count2_MAYBE;
    int page;                       // 0x198
    float timer;                    // 0x19C

    CStageCounters(CActBase *, eACTID, eACTFLAG);
    virtual ~CStageCounters();
    virtual void Exec0CoveredPause();
    virtual void DrawListCoveredPause(unsigned pass);
    void Exec0Event() { Exec0Default(); }
    void Exec0FreezeCam() { Exec0Default(); }
};

#endif
