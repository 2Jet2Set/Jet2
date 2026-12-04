// CompileFlags: /O2 /Gy
/* CRI mfCi: mfci.obj of the CRI ADX library (reads from a memory image; the
   "file name" is "AAAAAAAA.SSSSSSSS", the hexadecimal address and size). A
   handle is a 0x38 byte slot of a table of 40 at 0x272D60. Written from the
   disassembly; the structure follows wxci.obj. */
#include "cri.h"

typedef struct {
	Uint8 used;
	Sint8 stat;
	Sint8 pad_0x02[2];
	Sint32 secsize;
	Sint32 size;
	Sint32 nsect;
	Sint32 pos;
	Sint32 lastbytes;
	Sint32 nreq;
	char name[20];
	Sint32 off;
	Sint32 len;
} MFCI;

extern MFCI mfci_obj[40];
extern char mfci_err_str[256];
extern void (*mfci_err_func)();
extern void *mfci_err_obj;
extern void *mfci_vtable[26];

extern void SVM_Lock(void);
extern void SVM_Unlock(void);
extern unsigned long strtoul(const char *s, char **endp, int base);

extern int __cdecl sprintf(char *, const char *, ...);
extern unsigned int strlen(const char *);
extern char *strcpy(char *, const char *);
#pragma intrinsic(strlen, strcpy)
extern void *memcpy(void *, const void *, unsigned int);
#pragma intrinsic(memcpy)
extern void *memset(void *, int, unsigned int);
#pragma intrinsic(memset)

static const char *const volatile mfci_build = "\nMFCI/XB Ver.1.02 Build:Dec 10 2001 17:51:35\n";

// Address: 0x00140CC0
// Status: matching
void *mfCiGetInterface(void)
{
	(void)mfci_build;
	return mfci_vtable;
}

// Address: 0x00140CD0
// Status: matching
Uint32 mfci_get_adr_size(const char *name, Uint32 *size)
{
	char *endp;
	Uint32 addr;
	if (strlen(name) != 17) {
		sprintf(mfci_err_str, "E01100308:length of '%s' is not 17 bytes.(mfci_get_adr_size)", name);
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, mfci_err_str, 0);
	}
	if (name[8] != '.') {
		sprintf(mfci_err_str, "E01100309:illegal file name format '%s'(mfci_get_adr_size)", name);
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, mfci_err_str, 0);
	}
	endp = (char *)name;
	addr = strtoul(name, &endp, 16);
	if (*endp != 0)
		endp++;
	if (size != 0)
		*size = strtoul(endp, &endp, 16);
	return addr;
}

// Address: 0x00140DA0
// Status: matching
void mfCiEntryErrFunc(void (*func)(), void *obj)
{
	mfci_err_func = func;
	mfci_err_obj = obj;
}

// Address: 0x00140DC0
// Status: matching
Uint32 mfCiGetFileSize(const char *name)
{
	Uint32 size;
	mfci_get_adr_size(name, &size);
	return size;
}

// Address: 0x00140DE0
// Status: matching
MFCI *mfci_alloc(void)
{
	MFCI *found = 0;
	Sint32 i;
	for (i = 0; i < 40; i++) {
		if (mfci_obj[i].used == 0) {
			found = &mfci_obj[i];
			break;
		}
	}
	return found;
}

// Address: 0x00140E10
// Status: matching
void mfci_reset_hn(MFCI *h)
{
	Sint32 size;
	h->secsize = 0x800;
	mfci_get_adr_size(h->name, (Uint32 *)&size);
	h->size = size;
	h->used = 1;
	h->nsect = (h->secsize + size - 1) / h->secsize;
	h->pos = 0;
	h->nreq = 0;
	h->lastbytes = 0;
	h->stat = 0;
}

// Address: 0x00140E60
// Status: matching
MFCI *mfCiOpen(const char *fname, Sint32 unused, Sint32 rw)
{
	MFCI *h;
	if (fname == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100301:fname is null.(mfCiOpen)", fname);
		return 0;
	}
	if (rw != 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100302:rw is illigal.(mfCiOpen)", 0);
		return 0;
	}
	h = mfci_alloc();
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100303:not enough handle resource.(mfCiOpen)", h);
		return 0;
	}
	strcpy(h->name, fname);
	mfci_reset_hn(h);
	return h;
}

// Address: 0x00140F00
// Status: matching
// Both clamps read and write the member, not a local: that read keeps the first store alive and
// keeps the value in eax, which a local `pos` loses to dead-store removal.
Sint32 mfCiSeek(MFCI *h, Sint32 off, Sint32 mode)
{
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100305:handl is null.", h);
		return 0;
	}
	SVM_Lock();
	if (mode == 0)
		h->pos = off;
	else if (mode == 2)
		h->pos = h->nsect + off;
	else if (mode == 1)
		h->pos += off;
	h->pos = (h->pos >= h->nsect) ? h->nsect : h->pos;
	h->pos = (h->pos <= 0) ? 0 : h->pos;
	SVM_Unlock();
	return h->pos;
}

// Address: 0x00140F90
// Status: matching
Sint32 mfCiTell(MFCI *h)
{
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100306:handl is null.", 0);
		return 0;
	}
	return h->pos;
}

// Address: 0x00140FC0
// Status: matching
// The count is a MIN style ternary and the byte offset is computed before the length, which VC7 reverses.
Sint32 mfCiReqRd(MFCI *h, Sint32 nsct, void *buf)
{
	Sint32 n;
	Sint32 pos;
	Sint32 off;
	Sint32 bytes;
	Sint32 total;
	Sint32 avail;
	Sint32 base;
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100307:handl is null.", h);
		return 0;
	}
	if (nsct < 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100308:nsct < 0.(mfCiReqRd)", h);
		return 0;
	}
	if (buf == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E01100309:buf is null.(mfCiReqRd)", h);
		return 0;
	}
	if (nsct == 0) {
		h->stat = 1;
		return 0;
	}
	SVM_Lock();
	pos = h->pos;
	h->lastbytes = 0;
	n = (nsct < h->nsect - pos) ? nsct : h->nsect - pos;
	off = h->secsize * pos;
	bytes = h->secsize * n;
	h->nreq = n;
	if (bytes == 0) {
		h->stat = 1;
		SVM_Unlock();
		return 0;
	}
	h->off = off;
	h->len = bytes;
	h->stat = 2;
	base = mfci_get_adr_size(h->name, (Uint32 *)&total);
	avail = total - h->off;
	if (h->len <= avail)
		avail = h->len;
	memcpy(buf, (void *)(h->off + base), h->len);
	memset((char *)buf + avail, 0, h->len - avail);
	h->lastbytes = h->secsize * h->nreq;
	h->pos += h->nreq;
	h->stat = 1;
	SVM_Unlock();
	return h->nreq;
}

// Address: 0x00141110
// Status: matching
void mfCiStopTr(MFCI *h)
{
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E0092912:handl is null.", h);
		return;
	}
	SVM_Lock();
	h->stat = 0;
	SVM_Unlock();
}

// Address: 0x00141150
// Status: matching
Sint32 mfCiGetStat(MFCI *h)
{
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E0092912:handl is null.", 0);
		return 0;
	}
	return h->stat;
}

// Address: 0x00141180
// Status: matching
Sint32 mfCiGetSctLen(MFCI *h)
{
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E0040301:handl is null.", 0);
		return 0;
	}
	return h->secsize;
}

// Address: 0x001411B0
// Status: matching
void mfCiSetSctLen(MFCI *h, Sint32 size)
{
	Sint32 bytes;
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E0040302:handl is null.", h);
		return;
	}
	bytes = h->secsize * h->pos;
	h->secsize = size;
	h->nsect = (h->size + size - 1) / size;
	h->pos = bytes / size;
	h->lastbytes = h->nreq * size;
}

// Address: 0x00141210
// Status: matching
Sint32 mfCiGetNumTr(MFCI *h)
{
	if (h == 0) {
		if (mfci_err_func != 0)
			mfci_err_func(mfci_err_obj, "E0092912:handl is null.", 0);
		return 0;
	}
	return h->lastbytes;
}

// Address: 0x00141240
// Status: matching
void mfCiClose(MFCI *h)
{
	if (h == 0)
		return;
	SVM_Lock();
	h->stat = 0;
	SVM_Unlock();
	if (h->used == 1) {
		h->used = 0;
		memset(h, 0, sizeof(MFCI));
	}
}





extern unsigned char mfci_tmp_MAYBE[0x40];



static void cri_nop(void) { }
// Address: 0x0022DC00
// Layout: stand-in (a table of void pointers cast from functions where the device interface struct belongs)
void *mfci_vtable[26] = {
	(void *)cri_nop, (void *)mfCiEntryErrFunc, (void *)mfCiGetFileSize, 0,
	(void *)mfCiOpen, (void *)mfCiClose, (void *)mfCiSeek, (void *)mfCiTell,
	(void *)mfCiReqRd, 0, (void *)mfCiStopTr, (void *)mfCiGetStat,
	(void *)mfCiGetSctLen, (void *)mfCiSetSctLen, (void *)mfCiGetNumTr, 0,
	0, 0, 0, 0,
	0, 0, 0, 0,
	0, 0
};

// Address: 0x002615DC
void (*mfci_err_func)() = {0};

// Address: 0x002615E0
void * mfci_err_obj = {0};
