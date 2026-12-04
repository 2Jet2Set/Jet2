/* ADXB decoder handle (0xB8 bytes), shared by the ADXB objects under src/CRI.
   Names follow the CRI ADX SDK 1.13 accessors (ADXB_GetLpStartPos and the rest, read at the
   same offsets). Members the SDK has no accessor for are named from the code that uses them;
   _MAYBE marks a guess. */
#ifndef CRI_ADXB_H
#define CRI_ADXB_H
#include "cri.h"

/* What one decode works on: the source data and its blocks, the channels and block sizes, and the
   PCM buffer with the place and room the write callback gives (0x2C bytes). */
typedef struct {
	// Layout: stand-in (the source data pointer is held as a Sint32 word and cast at each use)
	Sint32 src;
	Sint32 srcblk;
	Sint32 nch;
	Sint32 bsize;
	Sint32 smplblk;
	Sint16 *buf;
	Sint32 end;
	Sint32 stride;
	Sint32 pos;
	Sint32 room;
	Sint32 total;
} ADXB_DEC;

typedef struct _adxb {
	Sint16 used;
	Sint16 hdrset_MAYBE;
	Sint32 stat;
	void *pd;
	Sint8 fmt;
	Sint8 bps;
	Sint8 nch;
	Sint8 bsize;
	Sint32 smplblk;
	Sint32 sfreq;
	Sint32 nsmpl;
	Sint16 lpflg;
	Sint16 unused_0x1e;
	Sint32 lpinsnsmpl;
	Sint16 numloop;
	Sint16 hdr1a_MAYBE;
	Sint32 lpstartpos;
	Sint32 lpstartofst;
	Sint32 lpendpos;
	Sint32 lpendofst;
	Sint32 maxnch;
	// Layout: stand-in (the PCM buffer pointer is held as a Sint32 word and cast at each use)
	Sint32 pcmbuf;
	Sint32 pcmhalf;
	Sint32 pcmstride;
	Sint16 idly0_MAYBE;
	Sint16 idly1_MAYBE;
	Sint32 cnt_MAYBE;
	ADXB_DEC dec;
	Sint16 dly0_MAYBE;
	Sint16 dly1_MAYBE;
	Sint32 *cntPtr_MAYBE;
	Sint32 entrysmpl_MAYBE;
	Sint32 (*getwr)(struct _adxb *obj, Sint32 *p, Sint32 *n, Sint32 *total);
	struct _adxb *getwr_obj;
	void (*addwr)(struct _adxb *obj, Sint32 a, Sint32 n);
	struct _adxb *addwr_obj;
	Sint32 wrtotal;
	Sint32 wrofst;
	Sint32 decnsmpl;
	Sint32 decdtlen;
	Sint16 format;
	Sint16 enc;
	Sint32 ahxinsj;
	Sint32 maxdecsmpl;
	Sint32 maxdecblk;
} ADXB_OBJ;

#endif
