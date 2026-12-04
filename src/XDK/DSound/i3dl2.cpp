// CompileFlags: /O1giy /GF /Gz /Gy
/* Copyright (C) 2000 Microsoft Corporation. All Rights Reserved.
   DirectSound I3DL2 listener ;
   definitions are checked against the 4134 XBE. The staged i3dl2.obj uses
   COMDAT code contributions; /Gy preserves that structure. */
#include "fold_i3dl2.h"
#include "segments.h"
#include "dsapi.h"
// Layout: stand-in (the SDK's and the hardware header's constants are defined by hand in this file)
#define RVB_MAXSMALLSIZE 2.5f
#define RVB_BASESIZE 0.8f
#define RVB_HW_SHORTREVERBS 4
#define RVB_HW_LONGREVERBS 2
#define RVB_HW_REFLECTIONS 4
#define I3DL2_DSP_INIT
// Original callers discard this alignment expression, so it does not alter delays.
#define ALIGN_COUNT(a,b) (((a)/(b))*(b))
#define NUMELMS(a) (sizeof(a)/sizeof((a)[0]))
typedef const _DSI3DL2LISTENER &REFDSI3DL2LISTENER;
struct DSFX_I3DL2REVERB_STATE {
 DWORD dwScratchOffset, dwScratchLength, dwYMemoryOffset, dwYMemoryLength, dwFlags;
 DWORD dwInMixbinPtrs[2], dwOutMixbinPtrs[35];
};
struct DSFX_I3DL2REVERB_DELAYLINE { DWORD dwBase, dwLength; };
struct DSFX_I3DL2REVERB_IIR { DWORD dwDelay, dwCoefficients[2]; };
struct DSFX_I3DL2REVERB_PARAMS {
 DSFX_I3DL2REVERB_STATE State;
 DSFX_I3DL2REVERB_DELAYLINE DelayLines[14];
 DWORD dwReflectionsInputDelay[5], dwShortReverbInputDelay, dwLongReverbInputDelay[8];
 DWORD dwReflectionsFeedbackDelay[4], dwLongReverbFeedbackDelay;
 DWORD dwShortReverbInputGain[8], dwLongReverbInputGain, dwLongReverbCrossfeedGain;
 DWORD dwReflectionsOutputGain[4], dwShortReverbOutputGain, dwLongReverbOutputGain, dwChannelCount;
 DSFX_I3DL2REVERB_IIR IIR[10];
};
long __stdcall DistanceToMillibels(float);
extern "C" double __cdecl cos(double);
extern "C" double __cdecl sqrt(double);
// 10^x on the x87, defined in dsmath.cpp (the image keeps it there).
float ds_alog(const float x);
// Gain is clamped before conversion.
// Address: 0x001A623A
// Status: matching
static float __stdcall MillibelsToLinear(long x) {
    if (x < -10000) x = -10000;
    else if (x > 0) x = 0;
    return ds_alog((float)x / 2000.f);
}
#define mBToLinear MillibelsToLinear
#define DPF_ENTER() ((void)0)
#define DPF_LEAVE_VOID() ((void)0)
#define DSBVOLUME_MIN (-10000)
#define MCPX_BASEFREQ 48000
#define max(a,b) (((a) > (b)) ? (a) : (b))

namespace DirectSound {
namespace Math {
// The copy the image keeps is hrtf's (0x001A0F3D, claimed there); it is defined here as
// well because the compiler uses its register contract (only eax is written) at the calls.
static __declspec(naked) long FloatToLong(float x) { __asm { cvttss2si eax, [esp+4]
 ret 4 } }
}
#define ftoi(x) DirectSound::Math::FloatToLong(x)
class CI3dl2Listener {
 friend class CI3dl2Source;
protected:
 REFDSI3DL2LISTENER m_I3dl2Params;
 DSFX_I3DL2REVERB_PARAMS m_I3dl2Data;
private:
 static const float m_flScale16;
 static const float m_flScale23;
 static const DWORD m_dwSamplesPerSec;
 static const float m_aflReflectionData[RVB_HW_REFLECTIONS][5];
 static const float m_aflShortReverbInputFactor[RVB_HW_SHORTREVERBS][2];
 static const float m_aflShortReverbFeedbackDelay[4];
 static const float m_aflLongReverbInputDelay[RVB_HW_LONGREVERBS][4];
public:
 CI3dl2Listener(REFDSI3DL2LISTENER);
 void CalculateI3dl2();
 void Initialize();
private:
 enum { MainDelayLineID=0, ReflectionDelayLineID=4, ShortReverbDelayLineID=8, LongReverbDelayLineID=12 };
 enum { InputIIR=0, MainDelayLineLongReverbIIR=1, ShortReverbIIR=4, LongReverbIIR=8 };
 void SetInputFilter(long, float);
 void SetDecayFilter(DSFX_I3DL2REVERB_IIR *, DWORD, float, float, float);
 void SetDecayTimes(float, float, float);
 // The original caller keeps this in ESI rather than exploiting callee scratch
 // registers. Preserve an out-of-line COMDAT call with a conservative contract.
 inline void Get1PoleLoPass(long, long, float, float, float *, float *);
 void SetSize(float);
 void SetReflectionsGain(float);
 void SetReflectionsDelay(float);
 void SetReverbGain(float);
 void SetReverbDelay(float);
 void SetDiffusion(float);
};
// Address: 0x001A626C
// Status: matching
CI3dl2Listener::CI3dl2Listener
(
    REFDSI3DL2LISTENER      ds3dl
)
:   m_I3dl2Params(ds3dl)
{

}

// Address: 0x001B9F48
const float CI3dl2Listener::m_flScale23 = 8388608.f;
// Address: 0x001B9F4C
const float CI3dl2Listener::m_flScale16 = 65536.f;
// Address: 0x001B9F50
const float CI3dl2Listener::m_aflReflectionData[4][5] = {
 { 0.57f, -0.40f, 0.1052f, 0.003651f, 0.2469f },
 { 0.52f,  0.40f, 0.0673f, 0.003515f, 0.2209f },
 { 0.54f, -0.40f, 0.1737f, 0.003673f, 0.2311f },
 { 0.60f, -0.40f, 0.2404f, 0.003946f, 0.2608f }
};
// Address: 0x001B9FA0
const float CI3dl2Listener::m_aflShortReverbInputFactor[4][2] = {
 { 1.f,-1.f }, { -1.f,1.f }, { 1.f,1.f }, { -1.f,-1.f }
};
// Address: 0x001B9FC0
const float CI3dl2Listener::m_aflShortReverbFeedbackDelay[4] = {
 0.058005f, 0.070295f, 0.085238f, 0.103288f
};
// Address: 0x001B9FD0
const float CI3dl2Listener::m_aflLongReverbInputDelay[2][4] = {
 { 0.040023f, 0.288186f, 0.603764f, 0.851905f },
 { 0.021224f, 0.375420f, 0.623583f, 0.759229f }
};

const DWORD CI3dl2Listener::m_dwSamplesPerSec = 24000;

// Address: 0x001A6277
// Status: matching
void
CI3dl2Listener::SetSize
(
    FLOAT                   fSize
)
{
    float   fSizeFactor;
    int     i;
    int     j;
    float   f;
    DWORD   dw;

    if(fSize < RVB_MAXSMALLSIZE)        // Small room?
        fSizeFactor = (fSize-RVB_BASESIZE)/(RVB_MAXSMALLSIZE-RVB_BASESIZE);
    else
        fSizeFactor = 1.0f;

    for(i = 0; i < 4; i++)
        for(j = 0; j < 2; j++)
        {
            f = m_aflLongReverbInputDelay[j][i]*fSizeFactor*m_dwSamplesPerSec;
            dw = ftoi(f);
            ALIGN_COUNT(dw, 4);

            m_I3dl2Data.dwLongReverbInputDelay[2*i+j]=dw;
        }

    m_I3dl2Data.dwLongReverbFeedbackDelay = ftoi(fSizeFactor*m_dwSamplesPerSec);
    ALIGN_COUNT(m_I3dl2Data.dwLongReverbFeedbackDelay, 4);

}

// Address: 0x001A62FC
// Status: matching
void
CI3dl2Listener::SetReflectionsGain
(
    FLOAT                   fGain
)
{
    for(int i = 0; i < RVB_HW_REFLECTIONS; i++)     // G60 to G63
    {
        m_I3dl2Data.dwReflectionsOutputGain[i] = ftoi(m_aflReflectionData[i][0]*fGain*m_flScale16);

    }
}

// Address: 0x001A632F
// Status: matching
void
CI3dl2Listener::SetReflectionsDelay
(
    FLOAT                   fDelay
)
{
    m_I3dl2Data.dwReflectionsInputDelay[0] = ftoi(fDelay*m_dwSamplesPerSec);
    ALIGN_COUNT(m_I3dl2Data.dwReflectionsInputDelay[0], 4);

}

// Address: 0x001A634B
// Status: matching
void
CI3dl2Listener::SetReverbGain
(
    FLOAT                   fGain
)
{

    m_I3dl2Data.dwShortReverbOutputGain=ftoi(fGain*m_flScale16);
    m_I3dl2Data.dwLongReverbOutputGain=ftoi(fGain*m_flScale16);
}

// Address: 0x001A6380
// Status: matching
void
CI3dl2Listener::SetReverbDelay
(
    FLOAT                   fDelay
)
{
    float f;

    m_I3dl2Data.dwShortReverbInputDelay = ftoi(fDelay*m_dwSamplesPerSec);
    ALIGN_COUNT(m_I3dl2Data.dwShortReverbInputDelay, 4);

    for(int i = 0; i < 4; i++)              // D01 to D04
    {
        f = m_aflReflectionData[i][2]*(float)m_I3dl2Data.dwShortReverbInputDelay ;
        m_I3dl2Data.dwReflectionsInputDelay[1+i] = ftoi(f);

    }
    for(i = 0; i < 4; i++)                  // D05 to D08
    {
        f = (m_aflReflectionData[i][3]+m_aflReflectionData[i][4]*fDelay)*m_dwSamplesPerSec;
        m_I3dl2Data.dwReflectionsFeedbackDelay[i] = ftoi(f);

    }

}

// Address: 0x001A6410
// Status: matching
void
CI3dl2Listener::SetDiffusion
(
    FLOAT                   fDiffusion
)
{
    for(int i = 0; i < RVB_HW_SHORTREVERBS; i++)
    {
        for(int j = 0; j < 2; j++)
        {
            m_I3dl2Data.dwShortReverbInputGain[i*2+j] = ftoi(m_aflShortReverbInputFactor[i][j]*fDiffusion*m_flScale23);

        }
    }

    m_I3dl2Data.dwLongReverbCrossfeedGain=ftoi(m_flScale23*fDiffusion/(RVB_HW_LONGREVERBS+RVB_HW_SHORTREVERBS-1));
    m_I3dl2Data.dwLongReverbInputGain=ftoi(m_flScale23*(1.0f-fDiffusion));

}

// Address: 0x001A6487
// Status: matching
void
CI3dl2Listener::Initialize
(
    void
)
{
    int     i;

#ifdef I3DL2_DSP_INIT

    //
    // The DSP program has already initialized part of the structure.  We need
    // to fill in the rest.
    //
    // The DSP specifies the delay line lengths in bytes, but the C code
    // assumes they're in samples.
    //

    for(i = 0; i < NUMELMS(m_I3dl2Data.DelayLines); i++)
    {
        m_I3dl2Data.DelayLines[i].dwLength--;
        m_I3dl2Data.DelayLines[i].dwLength /= sizeof(DWORD);
        m_I3dl2Data.DelayLines[i].dwLength++;
    }

#endif // I3DL2_DSP_INIT

    //
    // Set the channel count
    //

    m_I3dl2Data.dwChannelCount = 4;

    //
    // Initialize the IIR delay values
    //

    for(i = 0; i < NUMELMS(m_I3dl2Data.IIR); i++)
    {
        m_I3dl2Data.IIR[i].dwDelay = 0;
    }
}

// Address: 0x001A662E
// Status: matching
void CI3dl2Listener::SetInputFilter
(
    LONG                    lGainHF,
    FLOAT                   fHFReference
)
{
    float   fA, fB;

    Get1PoleLoPass(0, lGainHF, fHFReference, (float)max(m_dwSamplesPerSec, MCPX_BASEFREQ), &fA, &fB);

    m_I3dl2Data.IIR[InputIIR].dwCoefficients[0]=ftoi(fA*m_flScale23);
    m_I3dl2Data.IIR[InputIIR].dwCoefficients[1]=ftoi(fB*m_flScale23);

}

// Address: 0x001A6871
// Status: matching
void CI3dl2Listener::SetDecayTimes
(
    FLOAT                   fDecayTime,
    FLOAT                   fDecayHFRatio,
    FLOAT                   fHFReference
)
{
    int     i;

    DSFX_I3DL2REVERB_IIR ReverbIir;
    DSFX_I3DL2REVERB_IIR LongReverbFeedbackIir;

    SetDecayFilter(&ReverbIir, m_I3dl2Data.dwLongReverbFeedbackDelay/4, fDecayTime, fDecayHFRatio, fHFReference);

    for(i=0;i<3;i++)
    {
        m_I3dl2Data.IIR[MainDelayLineLongReverbIIR+i].dwCoefficients[0]=ReverbIir.dwCoefficients[0];
        m_I3dl2Data.IIR[MainDelayLineLongReverbIIR+i].dwCoefficients[1]=ReverbIir.dwCoefficients[1];
    }
    SetDecayFilter(&LongReverbFeedbackIir, m_I3dl2Data.dwLongReverbFeedbackDelay,
                       fDecayTime, fDecayHFRatio, fHFReference);

    for(i=0;i<2;i++)
    {
        m_I3dl2Data.IIR[LongReverbIIR+i].dwCoefficients[0]=LongReverbFeedbackIir.dwCoefficients[0];
        m_I3dl2Data.IIR[LongReverbIIR+i].dwCoefficients[1]=LongReverbFeedbackIir.dwCoefficients[1];
    }

    for(i =0; i < RVB_HW_SHORTREVERBS; i++)
    {
        SetDecayFilter(&m_I3dl2Data.IIR[ShortReverbIIR+i], m_I3dl2Data.DelayLines[i+ShortReverbDelayLineID].dwLength, fDecayTime, fDecayHFRatio, fHFReference);

    }
}

// Address: 0x001A6948
// Status: matching
void CI3dl2Listener::CalculateI3dl2
(
    void
)
{
    float fDiffusion;
    float fDensity;
    float fSize;

    fDiffusion = m_I3dl2Params.flDiffusion/100.0f;
    fDensity = m_I3dl2Params.flDensity/100.0f;

    fSize = (m_I3dl2Params.flDecayTime-1.0f)*5.0f;
    fSize *= 2.0f-fDensity;

    if (fSize <1.0f)
        fSize = 1.0f;
    if (fSize > 60.0f)
        fSize = 60.0f;

    int i,j;

    Initialize();
    SetInputFilter(m_I3dl2Params.lRoomHF, m_I3dl2Params.flHFReference);
    SetReflectionsGain(mBToLinear(m_I3dl2Params.lRoom + m_I3dl2Params.lReflections));
    SetReflectionsDelay(m_I3dl2Params.flReflectionsDelay);
    SetReverbGain(mBToLinear(m_I3dl2Params.lRoom+ m_I3dl2Params.lReverb));
    SetReverbDelay(m_I3dl2Params.flReverbDelay);
    SetSize(fSize);
    SetDecayTimes(m_I3dl2Params.flDecayTime, m_I3dl2Params.flDecayHFRatio, m_I3dl2Params.flHFReference);
    SetDiffusion(fDiffusion);

    for(i=0;i<NUMELMS(m_I3dl2Data.DelayLines);i++)
    {
        m_I3dl2Data.DelayLines[i].dwLength=(m_I3dl2Data.DelayLines[i].dwLength+1) & (~3);
    }

    for(i=0;i<5;i++)
    {
        m_I3dl2Data.dwReflectionsInputDelay[i]=(m_I3dl2Data.dwReflectionsInputDelay[i]+1) & ~3;
    }

    for(i=0;i<8;i++)
    {
        m_I3dl2Data.dwLongReverbInputDelay[i]=(m_I3dl2Data.dwLongReverbInputDelay[i]+1) & ~3;
    }
    m_I3dl2Data.dwShortReverbInputDelay=(m_I3dl2Data.dwShortReverbInputDelay+1) & ~3;

    for(i=0;i<4;i++)
    {
        m_I3dl2Data.dwReflectionsFeedbackDelay[i]=(m_I3dl2Data.dwReflectionsFeedbackDelay[i]+1) & ~3;
    }
    m_I3dl2Data.dwLongReverbFeedbackDelay=(m_I3dl2Data.dwLongReverbFeedbackDelay+1) & ~3;

    for(i=0;i<NUMELMS(m_I3dl2Data.DelayLines);i++)
    {

        m_I3dl2Data.DelayLines[i].dwLength--;

    }

    for(i=1;i<5;i++)
    {

        m_I3dl2Data.dwReflectionsInputDelay[i] += m_I3dl2Data.dwReflectionsInputDelay[0];
    }

    m_I3dl2Data.dwShortReverbInputDelay += m_I3dl2Data.dwReflectionsInputDelay[0];

    DWORD EndOfLastReverbBuffer=0;
    DWORD EndOfThisReverbBuffer=0;
    for(i=0;i<4;i++)
    {
        EndOfThisReverbBuffer=m_I3dl2Data.dwLongReverbInputDelay[2*i+1];

        int LongestDelayOnThisBuffer=max(m_I3dl2Data.dwLongReverbInputDelay[2*i],m_I3dl2Data.dwLongReverbInputDelay[2*i+1]);

        if(LongestDelayOnThisBuffer-EndOfLastReverbBuffer>m_I3dl2Data.DelayLines[MainDelayLineID+i].dwLength)
        {

            float fTimeScale=(float)m_I3dl2Data.DelayLines[MainDelayLineID+i].dwLength/(LongestDelayOnThisBuffer-EndOfLastReverbBuffer);

            m_I3dl2Data.dwLongReverbInputDelay[2*i]=ftoi((m_I3dl2Data.dwLongReverbInputDelay[2*i]-EndOfLastReverbBuffer)*fTimeScale);
            m_I3dl2Data.dwLongReverbInputDelay[2*i+1]=ftoi((m_I3dl2Data.dwLongReverbInputDelay[2*i+1]-EndOfLastReverbBuffer)*fTimeScale);

            for(j=0;j<2;j++)
            {
                m_I3dl2Data.dwLongReverbInputDelay[2*i+j]=(m_I3dl2Data.dwLongReverbInputDelay[2*i+j]+1) & ~3;
            }

        }
        else
        {
            m_I3dl2Data.dwLongReverbInputDelay[2*i]-=EndOfLastReverbBuffer;
            m_I3dl2Data.dwLongReverbInputDelay[2*i+1]-=EndOfLastReverbBuffer;
        }

        EndOfLastReverbBuffer=EndOfThisReverbBuffer;
    }

    for(i=0;i<8;i++)
    {

    }

    for(i=0;i<4;i++)
    {

        if(m_I3dl2Data.dwReflectionsFeedbackDelay[i]>m_I3dl2Data.DelayLines[ReflectionDelayLineID+i].dwLength)
        {
            m_I3dl2Data.dwReflectionsFeedbackDelay[i]=m_I3dl2Data.DelayLines[ReflectionDelayLineID+i].dwLength;

        }

    }

    if(m_I3dl2Data.dwLongReverbFeedbackDelay>m_I3dl2Data.DelayLines[LongReverbDelayLineID].dwLength)
    {
        m_I3dl2Data.dwLongReverbFeedbackDelay=m_I3dl2Data.DelayLines[LongReverbDelayLineID].dwLength;
    }

    for(i=0;i<8;i++)
    {
        if((LONG)m_I3dl2Data.dwShortReverbInputGain[i] > 8388607)
        {
            m_I3dl2Data.dwShortReverbInputGain[i] = 8388607;
        }
        else if((LONG)m_I3dl2Data.dwShortReverbInputGain[i] < -8388607)
        {
            m_I3dl2Data.dwShortReverbInputGain[i] = -8388607;
        }

    }

    for(i=0;i<4;i++)
    {

    }

    for(i=0;i<10;i++)
    {

    }

    for(i = 0; i < NUMELMS(m_I3dl2Data.dwReflectionsInputDelay); i++)
    {
        m_I3dl2Data.dwReflectionsInputDelay[i] *= sizeof(DWORD);
    }

    m_I3dl2Data.dwShortReverbInputDelay *= sizeof(DWORD);

    for(i = 0; i < NUMELMS(m_I3dl2Data.dwLongReverbInputDelay); i++)
    {
        m_I3dl2Data.dwLongReverbInputDelay[i] *= sizeof(DWORD);
    }

    for(i = 0; i < NUMELMS(m_I3dl2Data.dwReflectionsFeedbackDelay); i++)
    {
        m_I3dl2Data.dwReflectionsFeedbackDelay[i] *= sizeof(DWORD);
    }

    m_I3dl2Data.dwLongReverbFeedbackDelay *= sizeof(DWORD);
}

// Address: 0x001A668D
// Status: matching
void CI3dl2Listener::SetDecayFilter
(
    DSFX_I3DL2REVERB_IIR *  pIir,
    DWORD                   dwDelay,
    FLOAT                   fDecayTime,
    FLOAT                   fDecayHFRatio,
    FLOAT                   fHFReference
)
{
    float   f;
    long    lGain;
    long    lGainHF;
    float   fA, fB;

    ASSERT(pIir != NULL);

    f = (float)dwDelay/(float)m_dwSamplesPerSec;
    f = -6000.0f*(f/fDecayTime);
    lGain = (long)ftoi(f);
    if(fDecayHFRatio < 1.0f)
        f /= fDecayHFRatio;
    lGainHF = (long)ftoi(f);
    lGainHF -= lGain;
    Get1PoleLoPass(lGain, lGainHF, fHFReference, (float)m_dwSamplesPerSec, &fA, &fB);

    pIir->dwCoefficients[0] = ftoi(fA*m_flScale23);
    pIir->dwCoefficients[1] = ftoi(fB*m_flScale23);
}

// Address: 0x001A64BE
// Status: matching
void CI3dl2Listener::Get1PoleLoPass
(
    long                    lGain,
    long                    lGainHF,
    float                   fHFReference,
    float                   fSamplesPerSec,
    float *                 pfA,
    float *                 pfB
)
{
    // Folded into its uses: the float at 0x001BA00C is the literal the code loads, not storage of its own.
    static const float      pi          = 3.14159265f;
    double                  fW, fK, fG;
    double                  fCosW, fA;

    ASSERT(pfA != NULL);
    ASSERT(pfB != NULL);
    ASSERT(lGainHF <= 0);

    fW = 2.f*pi*fHFReference/fSamplesPerSec;
    ASSERT(fW <= 2*pi);

    if(lGain <= DSBVOLUME_MIN)
    {
        *pfA = 0.f;
        *pfB = 0.f;
    }
    else if(lGain == 0 && lGainHF == 0)
    {

        *pfA = 0.f;
        *pfB = 1.f;
    }
    else if(lGainHF == 0)
    {

        *pfA = 0.f;
        *pfB = mBToLinear(lGain);
    }
    else
    {

        fK = mBToLinear(lGain);
        fG = mBToLinear(2 * lGainHF);
        fCosW = cos(fW);

        fA = (1.f - fG * fCosW - sqrt(2.f * fG * (1.f - fCosW) - fG * fG * (1.f - fCosW * fCosW))) / (1.f - fG);

        *pfA = (float)fA;
        *pfB = (float)(fK * (1.f - fA));
    }

}

}

typedef const _DSI3DL2BUFFER &REFDSI3DL2BUFFER;

namespace DirectSound {
// Six result words.
// All offsets are established by the constructor copy and CalculateI3dl2.
struct I3DL2SOURCE {
 long lDirect, lDirectHF, lSource, lSourceHF;
 int nDirectIir, nReverbIir;
};
class CI3dl2Source {
public:
 I3DL2SOURCE m_I3dl2Data;
private:
 static const I3DL2SOURCE m_DefaultI3dl2Data;
protected:
 const CI3dl2Listener &m_Listener;
 REFDSI3DL2BUFFER m_I3dl2Params;
public:
 CI3dl2Source(const CI3dl2Listener &, REFDSI3DL2BUFFER);
 void CalculateI3dl2(float);
private:
 // Preserve the original caller-visible scratch-register contract.
 inline int Get1PoleLoPass(long, long, float, float);
};
// Address: 0x001B9FF4
const I3DL2SOURCE CI3dl2Source::m_DefaultI3dl2Data = {0,0,0,0,0,0};

// Address: 0x001A657D
// Status: matching
CI3dl2Source::CI3dl2Source(const CI3dl2Listener &Listener, REFDSI3DL2BUFFER ds3db)
 : m_Listener(Listener), m_I3dl2Params(ds3db) {
 m_I3dl2Data = m_DefaultI3dl2Data;
}
// Address: 0x001A65A0
// Status: matching
int
CI3dl2Source::Get1PoleLoPass
(
    long                    lGain,
    long                    lGainHF,
    float                   fHFReference,
    float                   fSamplesPerSec
)
{
    static const float      pi              = 3.14159265f;
    double                  fG, fW, fCosW;
    float                   fA;
    int                     nA;

    ASSERT(lGainHF <= 0);

    if(lGain <= DSBVOLUME_MIN)
    {

        nA = 0;
    }
    else if(lGain == 0 && lGainHF == 0)
    {

        nA = 0;
    }
    else if(lGainHF == 0)
    {

        nA = 0;
    }
    else
    {

        fW = 2.f * pi * fHFReference / fSamplesPerSec;
        ASSERT(fW <= 2 * pi);

        fCosW = cos(fW);

        fG = mBToLinear(2 * lGainHF);

        fA = (float)((1.f - fG * fCosW - sqrt(2.f * fG * (1.f - fCosW) - fG * fG * (1.f - fCosW * fCosW))) / (1.f - fG));

        if(fA >= 1.f)
        {
            nA = 65535;
        }
        else
        {
            nA = ftoi(fA * 65536.f);
        }
    }

    return nA;
}

// The original stores both HF gains.
// Its source-HF calculation uses lRoom, not lRoomHF; retain that original defect.
// Address: 0x001A6738
// Status: matching
void CI3dl2Source::CalculateI3dl2(float flDistance) {
 float flDirectObstructionLevel, flDirectOcclusionLevel;
 float flDirectHFObstructionLevel, flDirectHFOcclusionLevel;
 float flReverbFeed;
 flDistance *= m_Listener.m_I3dl2Params.flRoomRolloffFactor;
 flDistance *= m_I3dl2Params.flRoomRolloffFactor;
 flDirectObstructionLevel = (float)m_I3dl2Params.Obstruction.lHFLevel * m_I3dl2Params.Obstruction.flLFRatio;
 flDirectOcclusionLevel = (float)m_I3dl2Params.Occlusion.lHFLevel * m_I3dl2Params.Occlusion.flLFRatio;
 m_I3dl2Data.lDirect = m_I3dl2Params.lDirect + ftoi(flDirectObstructionLevel + flDirectOcclusionLevel);
 flDirectHFObstructionLevel = (float)m_I3dl2Params.Obstruction.lHFLevel * (1.f - m_I3dl2Params.Obstruction.flLFRatio);
 flDirectHFOcclusionLevel = (float)m_I3dl2Params.Occlusion.lHFLevel * (1.f - m_I3dl2Params.Occlusion.flLFRatio);
 m_I3dl2Data.lDirectHF = m_I3dl2Params.lDirectHF + ftoi(flDirectHFObstructionLevel + flDirectHFOcclusionLevel);
 if (m_I3dl2Data.lDirectHF < -10000) m_I3dl2Data.lDirectHF = -10000;
 else if (m_I3dl2Data.lDirectHF > 0) m_I3dl2Data.lDirectHF = 0;
 flReverbFeed = flDirectOcclusionLevel;
 if (flDistance > 1.0f) flReverbFeed += DistanceToMillibels(flDistance);
 m_I3dl2Data.lSource = m_I3dl2Params.lRoom + ftoi(flReverbFeed);
 m_I3dl2Data.lSourceHF = m_I3dl2Params.lRoom + ftoi(flDirectHFOcclusionLevel);
 if (m_I3dl2Data.lSourceHF < -10000) m_I3dl2Data.lSourceHF = -10000;
 else if (m_I3dl2Data.lSourceHF > 0) m_I3dl2Data.lSourceHF = 0;
 m_I3dl2Data.nDirectIir = Get1PoleLoPass(0,m_I3dl2Data.lDirectHF,m_Listener.m_I3dl2Params.flHFReference,MCPX_BASEFREQ);
 m_I3dl2Data.nReverbIir = Get1PoleLoPass(0,m_I3dl2Data.lSourceHF,m_Listener.m_I3dl2Params.flHFReference,MCPX_BASEFREQ);
}
}

extern "C" double __cdecl log10(double);
// The copy the image keeps is hrtf's (0x001A0F6D, claimed there). It is defined here too, behind
// its caller, which waits for it as the original's does.
inline long __stdcall DistanceToMillibels(float x) {
    if (x >= 1.f)
        return DirectSound::Math::FloatToLong(-2000.f * (float)log10(x));
    return 0;
}
