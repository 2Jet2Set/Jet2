// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADXB: the SPSD sample copy and the SPSD magic check, behind the decode dispatch of adx_bfmt.c. */
#include "cri_ext.h"
#include "cri_adxb.h"

extern Sint32 ADXPD_GetStat(void *pd);
extern int memcmp(const void *, const void *, unsigned int);

// Copies 16 bit SPSD samples without conversion.
// Address: 0x00144CE0
// Status: matching
void AdxbExecOneSpsd(ADXB_OBJ *b)
{
	Sint16 *src = (Sint16 *)b->dec.src;
	if (b->stat == 1) {
		if (ADXPD_GetStat(b->pd) == 0) {
			Sint32 n;
			Sint32 i;
			Sint16 *dst;
			b->getwr(b->getwr_obj, &b->dec.pos, &b->dec.room, &b->dec.total);
			n = b->dec.end - b->dec.pos;
			if (n > b->dec.room)
				n = b->dec.room;
			if (n > b->dec.srcblk)
				n = b->dec.srcblk;
			dst = b->dec.buf + b->dec.pos;
			if (b->nch == 2) {
				Sint16 *dst2 = b->dec.buf + b->dec.stride + b->dec.pos;
				for (i = 0; i < n; i++) {
					dst[i] = src[i * 2];
					dst2[i] = src[i * 2 + 1];
				}
			} else {
				for (i = 0; i < n; i++)
					dst[i] = src[i];
			}
			b->decnsmpl = n;
			b->decdtlen = b->nch * n * 2;
			b->stat = 2;
		}
	}
	if (b->stat == 2) {
		b->addwr(b->addwr_obj, b->decdtlen, b->decnsmpl);
		b->stat = 3;
	}
}

// Checks for the SPSD magic (the counterpart of ADXB_CheckAiff for the SPSD header).
// Address: 0x00144DE0
// Status: matching
Sint32 ADXB_CheckSpsd(Uint8 *buf)
{
	return memcmp(buf, "SPSD", 4) == 0;
}
