// CompileFlags: /O2 /Gy
/* CRI ADX amplitude (AMP) work area: the 0x30 byte block hung on a talk at ADX_TALK.amp.
   The object is not named by any string; the span 0x13F8D0-0x13F901 lies between adx_dcd
   (ends 0x13F880) and sj_rbf (starts 0x13F910), is called only from the ADXT code, and
   handles the talk's amp block, so it is kept as one unit. The infinite loop at 0x13F900
   is a stub kept by the build. Written from the disassembly. */
#include "fold_adx_amp.h"
#include "cri_ext.h"

typedef struct {
	Sint8 used;
	Sint8 stat;
	Sint8 nch;
	Sint8 pad_0x03;
	SJ sji[ADXT_MAX_NCH];
	SJ sjo[ADXT_MAX_NCH];
	Sint32 pos[ADXT_MAX_NCH];
	Sint32 numch;
	Sint32 sfreq;
	float frmlen;
	float frmprd;
	Sint32 nextract;
} ADXAMP;

void adxamp_extract(ADXAMP *amp);

// Address: 0x0013F8D0
// Status: matching
// Quality: stand-in (the work area is a void pointer cleared with the number 0x30 where ADXAMP and its sizeof belong)
// Clears the amp work area (under the ADX lock) when there is one.
void ADXAMP_Destroy(void *amp)
{
	if (amp != 0) {
		ADXCRS_Lock();
		memset(amp, 0, 0x30);
		ADXCRS_Unlock();
	}
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
Sint32 ADXAMP_GetStat(ADXAMP *amp)
{
	return amp->stat;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
void ADXAMP_Start(ADXAMP *amp)
{
	Sint32 i;
	SJ sj;
	SJCK ck;
	for (i = 0; i < amp->nch; i++)
		amp->pos[i] = 0;
	amp->nextract = 0;
	for (i = 0; i < amp->nch; i++) {
		sj = amp->sji[i];
		sj->vtbl->Reset(sj);
		sj->vtbl->GetChunk(sj, 0, sj->vtbl->GetNumData(sj, 0), &ck);
		memset(ck.data, 0, ck.len);
		sj->vtbl->UngetChunk(sj, 0, &ck);
	}
	for (i = 0; i < amp->nch; i++) {
		sj = amp->sjo[i];
		sj->vtbl->Reset(sj);
		sj->vtbl->GetChunk(sj, 0, sj->vtbl->GetNumData(sj, 0), &ck);
		memset(ck.data, 0, ck.len);
		sj->vtbl->UngetChunk(sj, 0, &ck);
	}
	amp->stat = 2;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
void ADXAMP_Stop(ADXAMP *amp)
{
	amp->stat = 0;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
void adxamp_extract(ADXAMP *amp)
{
	Sint32 ch;
	Sint32 n;
	Sint32 nout;
	Sint32 frames;
	Sint32 i;
	Sint32 done;
	Sint32 nn;
	Sint32 k;
	Sint32 peak;
	Sint32 nsmpl;
	SJCK ck;
	SJCK ck2;
	Sint16 *p;

	nsmpl = (Sint32)(amp->sfreq * amp->frmlen);
	for (ch = 0; ch < amp->numch; ch++) {
		frames = (amp->sji[ch]->vtbl->GetNumData(amp->sji[ch], 1) / 2) / nsmpl;
		nout = amp->sjo[ch]->vtbl->GetNumData(amp->sjo[ch], 0) / 16;
		n = frames;
		if (n >= nout)
			n = nout;
		for (i = 0; i < n; i++) {
			peak = 0;
			done = 0;
			while (done < nsmpl) {
				amp->sji[ch]->vtbl->GetChunk(amp->sji[ch], 1, (nsmpl - done) * 2, &ck);
				nn = ck.len / 2;
				p = (Sint16 *)ck.data;
				for (k = nn; k > 0; k--, p++) {
					Sint32 v = *p;
					if (v < 0)
						v = -v;
					if (v > peak)
						peak = v;
				}
				amp->sji[ch]->vtbl->PutChunk(amp->sji[ch], 0, &ck);
				done += nn;
			}
			amp->sjo[ch]->vtbl->GetChunk(amp->sjo[ch], 0, 16, &ck2);
			if (ck2.len == 0)
				for (;;)
					;
			((Sint32 *)ck2.data)[0] = peak;
			((Sint32 *)ck2.data)[1] = amp->pos[ch];
			((Sint32 *)ck2.data)[2] = amp->sfreq;
			((Sint32 *)ck2.data)[3] = nsmpl;
			amp->sjo[ch]->vtbl->PutChunk(amp->sjo[ch], 1, &ck2);
			amp->pos[ch] += nsmpl;
			amp->nextract++;
		}
	}
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
void ADXAMP_ExecHndl(ADXAMP *amp)
{
	if (amp->stat == 2)
		adxamp_extract(amp);
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
Sint32 ADXAMP_GetExtractNumSmpl(ADXAMP *amp)
{
	return amp->pos[0];
}

// Address: 0x0013F8F0
// Status: matching
// Quality: stand-in (the frequency is stored at a word index of a void pointer where the ADXAMP member belongs)
void ADXAMP_SetSfreq(void *amp, Sint32 v)
{
	((Sint32 *)amp)[8] = v;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
Sint32 ADXAMP_GetSfreq(ADXAMP *amp)
{
	return amp->sfreq;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
void ADXAMP_SetFrmLen(ADXAMP *amp, float len)
{
	amp->frmlen = len;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
float ADXAMP_GetFrmLen(ADXAMP *amp)
{
	return amp->frmlen;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
void ADXAMP_SetFrmPrd(ADXAMP *amp, float prd)
{
	amp->frmprd = prd;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_amp.obj).
float ADXAMP_GetFrmPrd(ADXAMP *amp)
{
	return amp->frmprd;
}

// Address: 0x0013F900
// Status: matching
void SjErrorHang_MAYBE(void)
{
	for (;;)
		;
}
