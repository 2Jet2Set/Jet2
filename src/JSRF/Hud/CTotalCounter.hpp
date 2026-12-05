/* Object 0x00110710-0x00110EDF: the seven-digit total result counter. */
#ifndef CTOTALCOUNTER_HPP
#define CTOTALCOUNTER_HPP
#include "../Menu/CharacterGridMenu.hpp"
struct CTotalCounter : CActBase {
    CQuadBatch * quad;       // 0x44
    UINT saved;              // 0x48
    int digits[7];           // 0x4C, target digits
    int shown[7];            // 0x68, current digits
    int next[7];             // 0x84, next digits (-1 when unchanged)
    BYTE pad_0xA0[0xBC-0xA0];
    int current;             // 0xBC, spinning digit
    MenuVertex vertices[4]; // 0xC0
    DWORD unused_0x120;
    int texIndex;            // 0x124
    UINT state;              // 0x128
    UINT counter;            // 0x12C
    float slide;             // 0x130
    DWORD * doneFlag_MAYBE;       // constructor argument 7, first dword cleared
    UINT kind_MAYBE;          // constructor argument 4
    UINT column_MAYBE;          // constructor argument 6
    float xOffset;           // 0x140, 140 when argument 6 is 1
    UINT value;              // 0x144, constructor argument 5
    int digit;               // 0x148, current stopping digit
    int cycles;              // 0x14C
    int digitCount;          // 0x150
    BYTE pad_0x154[0x164-0x154];
    CTotalCounter(CActBase *,eACTID,eACTFLAG,UINT,UINT,UINT,DWORD *);
    virtual ~CTotalCounter();
    virtual void Exec0Default();
    virtual void DrawListDefault(unsigned);
    void Exec0Event() { Exec0Default(); }
    void DrawListEvent(unsigned arg) { DrawListDefault(arg); }
};
#endif
