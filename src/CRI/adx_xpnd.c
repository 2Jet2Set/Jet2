// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADX sample expander handles (ADXPD): adx_xpnd.obj of the CRI ADX
   library. A handle is a 0x34 byte slot of a 16 entry pool at 0x269A40 that
   holds one pending ADPCM expansion request (mono or stereo) and the filter
   history. Written from the disassembly; the SDK symbol names confirm the
   identities of Init, Create, Destroy, GetStat, EntryMono, EntrySte, Start,
   SetCoef and the exec step. */
#include "fold_adx_xpnd.h"
#include "cri_ext.h"

typedef struct {
	Sint32 used;
	Sint32 index;
	Sint32 modearg_MAYBE;
	Sint32 stat;
	Sint32 nblk;
	Sint32 mode;
	// Layout: stand-in (the request's pointers and the filter histories are held as Sint32 words where Uint8 and Sint16 pointers and a Sint16 history array belong)
	Sint32 src;
	Sint32 nreq;
	Sint32 dst0;
	Sint32 dst1;
	Sint32 hist0;
	Sint32 hist1;
	Uint16 coef_a;
	Uint16 coef_b;
} ADXPD_OBJ;

extern ADXPD_OBJ adxpd_obj[16];
extern Sint32 adxpd_internal_error;

extern void ADX_GetCoefficient(Sint32 cutoff, Sint32 sfreq, Uint16 *a, Uint16 *b);
// Layout: stand-in (the decoders are declared here with words for their pointers, unlike their definitions in adx_adpcm.c)
extern Sint32 ADX_DecodeMono3(Sint32 src, Sint32 n, Sint32 dst, Sint32 *hist, Uint16 coef_a, Uint16 coef_b);
extern Sint32 ADX_DecodeSte4_MAYBE(Sint32 src, Sint32 n, Sint32 dst0, Sint32 *hist0, Sint32 dst1, Sint32 *hist1, Uint16 coef_a, Uint16 coef_b);

// Address: 0x001437F0
// Status: matching
void ADXPD_Init(void)
{
	memset(adxpd_obj, 0, sizeof(adxpd_obj));
}

// Address: 0x00143810
// Status: matching
// Quality: stand-in (the two histories are cleared with a memset of the number 8 where their array and its sizeof belong)
// The history words are cleared by a memset of 8 bytes, as in ADXPD_Stop: written as two stores they add
// enough zero uses to hoist a zero register, and the search loop would compare memory with it.
ADXPD_OBJ *ADXPD_Create(void)
{
	Sint32 i;
	ADXPD_OBJ *pd;
	for (i = 0; i < 16; i++) {
		if (!adxpd_obj[i].used)
			break;
	}
	if (i == 16)
		return 0;
	pd = &adxpd_obj[i];
	memset(pd, 0, sizeof(ADXPD_OBJ));
	pd->modearg_MAYBE = 0;
	pd->stat = 0;
	pd->used = 1;
	pd->index = i;
	ADX_GetCoefficient(500, 44100, &pd->coef_a, &pd->coef_b);
	memset(&pd->hist0, 0, 8);
	return pd;
}

// Address: 0x001438E0
// Status: matching
void ADXPD_SetCoef(ADXPD_OBJ *pd, Sint32 sfreq, Sint32 cutoff)
{
	ADX_GetCoefficient(cutoff, sfreq, &pd->coef_a, &pd->coef_b);
}

// Address: 0x00143900
// Status: matching
void ADXPD_Destroy(ADXPD_OBJ *pd)
{
	if (pd != 0) {
		pd->used = 0;
		memset(pd, 0, sizeof(ADXPD_OBJ));
	}
}

// Address: 0x00143920
// Status: matching
Sint32 ADXPD_GetStat(ADXPD_OBJ *pd)
{
	return pd->stat;
}

// Address: 0x00143930
// Status: matching
Sint32 ADXPD_EntryMono(ADXPD_OBJ *pd, Sint32 a, Sint32 n, Sint32 buf)
{
	if (pd->stat == 0) {
		pd->src = a;
		pd->mode = 1;
		pd->nreq = n;
		pd->dst0 = buf;
		pd->dst1 = 0;
		return 1;
	}
	return 0;
}

// Address: 0x00143970
// Status: matching
Sint32 ADXPD_EntrySte(ADXPD_OBJ *pd, Sint32 a, Sint32 n, Sint32 buf0, Sint32 buf1)
{
	if (pd->stat == 0) {
		pd->src = a;
		pd->nreq = n;
		pd->mode = 2;
		pd->dst0 = buf0;
		pd->dst1 = buf1;
		return 1;
	}
	return 0;
}

// Address: 0x001439B0
// Status: matching
void ADXPD_Start(ADXPD_OBJ *pd)
{
	if (pd->stat == 0) {
		pd->nblk = 0;
		pd->stat = 1;
	}
}

// Address: 0x001439D0
// Status: matching
// Quality: stand-in (the two histories are cleared with a memset of the number 8 where their array and its sizeof belong)
// The two history words are cleared by a memset of 8 bytes: that gives the immediate store of stat,
// the zero in ecx and the address in eax.
void ADXPD_Stop(ADXPD_OBJ *pd)
{
	pd->stat = 0;
	memset(&pd->hist0, 0, 8);
}

// Address: 0x001439F0
// Status: matching
void ADXPD_Reset(ADXPD_OBJ *pd)
{
	if (pd->stat == 3)
		pd->stat = 0;
}

// Address: 0x00143A10
// Status: matching
Sint32 ADXPD_GetNumBlk(ADXPD_OBJ *pd)
{
	return pd->nblk;
}

// Address: 0x00143A20
// Status: matching
void ADXPD_ExecHndl(ADXPD_OBJ *pd)
{
	Sint32 r;
	if (pd->stat == 1)
		pd->stat = 2;
	if (pd->stat == 2) {
		if (pd->mode == 1) {
			pd->nblk = ADX_DecodeMono3(pd->src, pd->nreq, pd->dst0, &pd->hist0, pd->coef_a, pd->coef_b);
		} else {
			r = ADX_DecodeSte4_MAYBE(pd->src, pd->nreq, pd->dst0, &pd->hist0, pd->dst1, &pd->hist1, pd->coef_a, pd->coef_b);
			pd->nblk = r;
			if (r % 2 == 1)
				adxpd_internal_error = 1;
		}
		pd->stat = 3;
	}
}



// The decoded value of each of the 16 nibbles, and of each nibble at each of the 32 scales. Nothing in this program reads them.
extern const float adxpd_ramp_table_MAYBE[16];
extern const float adxpd_coef_table_MAYBE[32][16];
// Address: 0x001E0090
const float adxpd_ramp_table_MAYBE[16] = { 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f };

// Address: 0x001E00D0
const float adxpd_coef_table_MAYBE[32][16] = {
	{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	{ 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f, 65536.0f },
	{ 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f, 131072.0f },
	{ 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f, 196608.0f },
	{ 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f, 262144.0f },
	{ 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f, 3.2768e+05f },
	{ 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f, 393216.0f },
	{ 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f, 458752.0f },
	{ -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f, -524288.0f },
	{ -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f, -458752.0f },
	{ -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f, -393216.0f },
	{ -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f, -3.2768e+05f },
	{ -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f, -262144.0f },
	{ -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f, -196608.0f },
	{ -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f, -131072.0f },
	{ -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f },
	{ 0.0f, 65536.0f, 131072.0f, 196608.0f, 262144.0f, 3.2768e+05f, 393216.0f, 458752.0f, -524288.0f, -458752.0f, -393216.0f, -3.2768e+05f, -262144.0f, -196608.0f, -131072.0f, -65536.0f }
};

// Address: 0x00261790
Sint32 adxpd_internal_error = {0};
