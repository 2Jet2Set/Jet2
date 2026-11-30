/* A panel of the 0x1167 object (CPauseScreen): the soul counters (vtable 0x001D2A00, 0x1B8 bytes,
MissionMap). */
#ifndef CSOULCOUNTERS_HPP
#define CSOULCOUNTERS_HPP

#include "../Event/Action.hpp"


// Panel of the 0x1167 object: the soul counters (vtable 0x1D2A00, 0x1B8 bytes)
struct CSoulCounters : CActBase {
    Progress * panelTop_MAYBE;
    Progress * panelBottom_MAYBE;
    Progress * pageSprite3;
    Progress * pageSprite0;
    Progress * spareSprite1_MAYBE;
    Progress * pageSprite1;
    Progress * pageSprite2;
    Progress * spareSprite2_MAYBE;
    Progress * extraSprite_MAYBE;
    Progress * heldSoulsSprite;      // FileGet 0x9C, kept enabled
    Progress * soulCountSprite;
    Progress * counterIcon;
    Motion * animation1;    // 0x74
    float frame1;                   // 0x78
    Progress * background;
    Progress * extraLeft_MAYBE;
    Progress * extraRight_MAYBE;
    Motion * animation2;    // 0x88
    float frame2;                   // 0x8C
    Progress * bonusSprite_MAYBE;
    Motion * animation3;    // 0x94
    float frame3;                   // 0x98
    D3DVECTOR position;             // 0x9C
    BYTE pad_0xA8[0x1A8 - 0xA8];
    int count1_MAYBE;
    int count2_MAYBE;
    int page;                       // 0x1B0
    float timer;                    // 0x1B4

    CSoulCounters(CActBase *, eACTID, eACTFLAG);
    virtual ~CSoulCounters();
    virtual void Exec0CoveredPause();
    virtual void DrawListCoveredPause(unsigned pass);
    // The Event and FreezeCam execute slots call Exec0Default, which this panel leaves empty
    void Exec0Event() { Exec0Default(); }
    void Exec0FreezeCam() { Exec0Default(); }
};

#endif
