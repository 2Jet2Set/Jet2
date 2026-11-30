/* Result counter object 0x0010FD30-0x0011070F, vtable 0x001D2580. */
#ifndef CRESULTCOUNTERS_HPP
#define CRESULTCOUNTERS_HPP
#include "../Menu/CharacterGridMenu.hpp"
struct CounterRow {
    int character;              // +0x00, player character id
    int value;                  // +0x04, score or tags
    int state;                  // +0x08
    UINT counter;               // +0x0C, frames within a digit step
    int digitCount;             // +0x10, nonblank trailing digits
    int digit;                  // +0x14, digit being stopped
    int current;                // +0x18, spinning digit
    int cycles;                 // +0x1C
    float slide;                // +0x20
    int digits[2];              // +0x24, final digits
    int shown[2];               // +0x2C
    int next[2];                // +0x34
    DWORD pad_0x3C[2];
};
struct CResultCounters : CActBase {
    CQuadBatch * quad;          // 0x44
    UINT saved;                 // 0x48
    UINT layout_MAYBE;
    UINT kind;                  // 0x50, 0 score, 1 tags
    int count;                  // 0x54
    BYTE pad_0x58[0x98-0x58];
    int index;                  // 0x98
    CounterRow rows[4];     // 0x9C, 0x44 bytes each
    MenuVertex vertices[4]; // 0x1AC
    int texIndex;               // 0x20C
    UINT state;                 // 0x210
    UINT counter;               // 0x214
    CResultCounters(CActBase *, eACTID, eACTFLAG, UINT, UINT);
    virtual ~CResultCounters();
    virtual void Exec0Default();
    virtual void DrawListDefault(unsigned phase);
    void ResetRows();
    void StepRow(int row);
    void FinishRows();
    int IsFinished();
    void Exec0Event() { Exec0Default(); }
    void DrawListEvent(unsigned arg) { DrawListDefault(arg); }
};
#endif
