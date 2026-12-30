// CompileFlags: /O2 /Gy
/* CRI wxCi: file reads through the Xbox file API. Handles are 0x150-byte slots in a table of 40 at 0x273780. A
request reads nsct sectors of secsize bytes, overlapped or, with wxci_rdmode set, blocking. */
#include <xtl.h>
#include "cri_cvfs.h"

typedef __int64 Sint64;

typedef struct {
	Uint8 used;
	Sint8 stat;
	Sint8 pad_0x02[2];
	void *buf;
	Sint32 unused_0x08;
	Sint32 secsize;
	Sint32 size;
	Sint32 nsect;
	Sint32 pos;
	Sint32 lastbytes;
	Sint32 nreq;
	char name[256];
	Sint32 incache;
	HANDLE hfile;
	OVERLAPPED ov;
	Sint32 off;
	Sint32 len;
	Sint32 started;
	Sint32 busy;
} WXCI_OBJ;
typedef WXCI_OBJ *WXCI;

extern void (*wxci_err_func)();
extern void *wxci_err_obj;
extern Sint32 wxci_rdmode;
extern char wxci_root_dir[256];
extern Sint32 (*wxci_get_fsize)(char *fname);
extern HANDLE (*wxci_get_finfo)(char *fname, Sint32 *size);
extern Sint32 wxci_svrflg;
extern CVFS_DEV_IF wxci_vtbl;
extern void __stdcall wxci_trans_comp(DWORD status, DWORD nbytes, OVERLAPPED *ov);

extern Sint32 wxCrsForceUnlock(void);
extern void wxCrsRestoreLock(Sint32 level);
extern void wxCrsLock(void);
extern void wxCrsUnlock(void);
extern void HostLogLine(const char *line);   // host/log.cpp

extern void *memset(void *, int, unsigned int);

// Address: 0x00273620
Sint64 wxci_ticksPerMs;

// Address: 0x00273640
char wxci_err_str[300];

// Address: 0x00273780
WXCI_OBJ wxci_obj[40];

#pragma intrinsic(memset)

static const char *const volatile wxci_build = "\nWXCI/XB Ver.1.15 Build:Dec 10 2001 17:51:36\n";

extern void wxci_close_without_cache(HANDLE hf);

void appendRtDir(char *path, const char *fname)
{
	lstrcpyA(path, wxci_root_dir);
	lstrcatA(path, fname);
}

// Not in the image: unused, dropped by /OPT:REF.
void wxCiAppendRtDir(char *path, const char *fname)
{
	appendRtDir(path, fname);
}

// Address: 0x00140130
// Busy-waits for wxci_ticksPerMs, with the lock released
void wxci_wait(void)
{
	Sint32 level;
	Sint64 t0;
	Sint64 t1;
	level = wxCrsForceUnlock();
	QueryPerformanceCounter((LARGE_INTEGER *)&t0);
	do {
		level += wxCrsForceUnlock();
		QueryPerformanceCounter((LARGE_INTEGER *)&t1);
	} while (t1 - t0 <= wxci_ticksPerMs);
	wxCrsRestoreLock(level);
}

// Address: 0x00140190
void wxci_call_errfn(void *h, const char *msg)
{
	if (wxci_err_func != 0)
		wxci_err_func(wxci_err_obj, msg, h);
}

// Address: 0x001401B0
// Overlapped read completion routine. The handle is passed in OVERLAPPED.hEvent.
void __stdcall wxci_trans_comp(DWORD status, DWORD nbytes, OVERLAPPED *ov)
{
	WXCI h = (WXCI)ov->hEvent;
	if (nbytes == 0) {
		wxci_call_errfn(0, "E0109251:read error occurs.");
		h->stat = 3;
	}
	h->busy = 0;
}

// Address: 0x001401F0
// Returns 1 while any open handle has stat 2 or a read in flight
Sint32 wxci_is_requested(void)
{
	WXCI h;
	Sint32 i;
	for (i = 0; i < 40; i++) {
		h = &wxci_obj[i];
		if (h->used == 1 && (h->stat == 2 || h->busy == 1))
			return 1;
	}
	return 0;
}

// Address: 0x00140230
void wxCiEntryErrFunc(void (*func)(), void *obj)
{
	wxci_err_func = func;
	wxci_err_obj = obj;
}

// Address: 0x00140250
WXCI wxci_alloc(void)
{
	WXCI found = 0;
	Sint32 i;
	for (i = 0; i < 40; i++) {
		if (wxci_obj[i].used == 0) {
			found = &wxci_obj[i];
			break;
		}
	}
	return found;
}

// Address: 0x00140290
void wxci_reset_hn(WXCI h)
{
	h->nsect = (h->size + 0x7ff) / 0x800;
	h->secsize = 0x800;
	h->pos = 0;
	h->buf = 0;
	h->nreq = 0;
	h->lastbytes = 0;
	h->stat = 0;
	h->used = 1;
	h->started = 0;
	h->busy = 0;
	memset(&h->ov, 0, sizeof(OVERLAPPED));
	h->ov.hEvent = h;
}

void wxci_free(WXCI h)
{
	memset(h, 0, sizeof(WXCI_OBJ));
}

// Address: 0x001402F0
// Clamps the position to [0, nsect]
Sint32 wxCiSeek(void *hn, Sint32 off, Sint32 mode)
{
	WXCI h = (WXCI)hn;
	if (h == 0) {
		wxci_call_errfn(h, "E0092912:handl is null.");
		return 0;
	}
	wxCrsLock();
	if (mode == 0)
		h->pos = off;
	else if (mode == 2)
		h->pos = h->nsect + off;
	else if (mode == 1)
		h->pos += off;
	h->pos = (h->pos < h->nsect) ? h->pos : h->nsect;
	h->pos = (h->pos <= 0) ? 0 : h->pos;
	wxCrsUnlock();
	return h->pos;
}

// Address: 0x00140380
Sint32 wxCiTell(void *hn)
{
	WXCI h = (WXCI)hn;
	if (h == 0) {
		wxci_call_errfn(0, "E0092912:handl is null.");
		return 0;
	}
	return h->pos;
}

// Address: 0x001403B0
Sint32 wxCiReqRd(void *hn, Sint32 nsct, void *buf)
{
	WXCI h = (WXCI)hn;
	Sint32 n;
	Sint32 c;
	Sint32 pos;
	Sint32 off;
	Sint32 bytes;
	if (h == 0) {
		wxci_call_errfn(h, "E0092912:handl is null.");
		return 0;
	}
	if (nsct < 0) {
		wxci_call_errfn(h, "E0092913:nsct < 0.(wxCiReqRd)");
		return 0;
	}
	if (buf == 0) {
		wxci_call_errfn(h, "E0092914:buf is null.(wxCiReqRd)");
		return 0;
	}
	if (nsct == 0) {
		h->stat = 1;
		return 0;
	}
	wxCrsLock();
	if (wxci_is_requested() == 1) {
		wxCrsUnlock();
		return 0;
	}
	h->buf = buf;
	pos = h->pos;
	n = h->nsect - pos;
	h->lastbytes = 0;
	if (nsct < n)
		n = nsct;
	h->nreq = n;
	c = n;
	if (n >= 0x200)
		c = 0x200;
	off = h->secsize * pos;
	bytes = h->secsize * c;
	h->nreq = c;
	if (bytes == 0) {
		h->stat = 1;
		wxCrsUnlock();
		return 0;
	}
	h->off = off;
	h->len = bytes;
	h->stat = 2;
	h->started = 1;
	h->busy = 0;
	wxCrsUnlock();
	if (wxci_rdmode == 0) {
		if (bytes % 0x800 != 0 || bytes < 0) {
			wxci_call_errfn(0, "E0109151:illegal read size.");
			return 0;
		}
		if (off % 0x800 != 0) {
			wxci_call_errfn(0, "E0109152:illegal seek position.");
			return 0;
		}
		if (((size_t)buf & 3) != 0) {
			wxci_call_errfn(0, "E0109153:illegal buffer alignment.");
			return 0;
		}
	}
	return h->nreq;
}

// Address: 0x00140540
void wxci_wait_trans_comp(WXCI h)
{
	Sint32 i;
	for (i = 0; i < 25000; i++) {
		if (h->busy == 0)
			return;
		if (wxci_rdmode == 0)
			SleepEx(0, 1);
		else
			h->busy = 0;
		wxci_wait();
	}
	wxci_call_errfn(0, "E0109232:Timeout. (Waiting for transmission)");
}

// Address: 0x001405B0
Sint32 wxCiGetStat(void *hn)
{
	WXCI h = (WXCI)hn;
	if (h == 0) {
		wxci_call_errfn(0, "E0092912:handl is null.");
		return 0;
	}
	return h->stat;
}

// Address: 0x001405E0
Sint32 wxCiGetSctLen(void *hn)
{
	WXCI h = (WXCI)hn;
	if (h == 0) {
		wxci_call_errfn(0, "E0040301:handl is null.");
		return 0;
	}
	return h->secsize;
}

// Address: 0x00140610
void wxCiSetSctLen(void *hn, Sint32 size)
{
	WXCI h = (WXCI)hn;
	Sint32 old;
	Sint32 bytes;
	if (h == 0) {
		wxci_call_errfn(h, "E0040302:handl is null.");
		return;
	}
	if (h->secsize % 32 != 0) {
		wxci_call_errfn(0, "E0040303:invalidate size.");
		return;
	}
	old = h->secsize;
	bytes = h->pos * old;
	h->secsize = size;
	h->nsect = (h->size + size - 1) / size;
	h->pos = bytes / size;
	h->lastbytes = h->nreq * size;
}

// Address: 0x001406A0
Sint32 wxCiGetNumTr(void *hn)
{
	WXCI h = (WXCI)hn;
	if (h == 0) {
		wxci_call_errfn(0, "E0092912:handl is null.");
		return 0;
	}
	return h->lastbytes;
}

// Not in the image: unused, dropped by /OPT:REF.
Uint32 wxci_string_to_uint32(const char *str)
{
	char hex[] = "0123456789abcdef";
	Uint32 ret = 0;
	Uint32 i;
	Uint32 j;
	for (i = 0; i < 8; i++) {
		ret <<= 4;
		for (j = 0; j < 16; j++) {
			if (str[i] == hex[j])
				break;
		}
		ret += j;
	}
	return ret;
}

// Address: 0x001406D0
HANDLE wxci_open_without_cache(const char *fname)
{
	Sint32 level;
	HANDLE hf;
	level = wxCrsForceUnlock();
	if (wxci_rdmode == 0)
		hf = CreateFile(fname, 0x80000000, 1, 0, 3, 0x70000000, 0);
	else
		hf = CreateFile(fname, 0x80000000, 1, 0, 3, 0x10000000, 0);
	if (hf == (HANDLE)-1) {
		// the original left the lock released here
		wxCrsRestoreLock(level);
		wsprintf(wxci_err_str, "E0092911:can not open '%s'.(wxCiOpen)", fname);
		HostLogLine(wxci_err_str);
		wxci_call_errfn(0, wxci_err_str);
		return 0;
	}
	wxCrsRestoreLock(level);
	return hf;
}

// Address: 0x00140760
Uint32 wxci_get_fsize_without_cache(const char *fname)
{
	Sint32 level;
	HANDLE hf;
	WIN32_FIND_DATA fd;
	Uint32 size;
	level = wxCrsForceUnlock();
	hf = FindFirstFile(fname, &fd);
	if (hf == (HANDLE)-1) {
		// same here
		wxCrsRestoreLock(level);
		wsprintf(wxci_err_str, "E0040201:can not open '%s'.(wxCiGetFileSize)", fname);
		HostLogLine(wxci_err_str);
		wxci_call_errfn(0, wxci_err_str);
		return 0;
	}
	CloseHandle(hf);
	size = fd.nFileSizeLow;
	wxCrsRestoreLock(level);
	return size;
}

// Address: 0x001407E0
Sint32 wxci_start_trans(WXCI h)
{
	Sint32 r;
	DWORD nread;
	wxCrsLock();
	h->started = 0;
	h->busy = 1;
	wxCrsUnlock();
	if (wxci_rdmode == 0) {
		h->ov.Offset = h->off;
		r = ReadFileEx(h->hfile, h->buf, h->len, &h->ov, wxci_trans_comp);
	} else {
		SetFilePointer(h->hfile, h->off, 0, 0);
		r = ReadFile(h->hfile, h->buf, h->len, &nread, 0);
		if (r == 0)
			wxci_call_errfn(0, "E0111262:read error occurs.");
	}
	if (r == 0) {
		wxCrsLock();
		h->started = 1;
		h->busy = 0;
		wxCrsUnlock();
	}
	return r;
}

// Address: 0x001408C0
Sint32 wxci_get_fsize_from_fpath(char *fname)
{
	Sint32 r;
	if (wxci_get_fsize != 0) {
		r = wxci_get_fsize(fname);
		if (r >= 0)
			return r;
		wsprintf(wxci_err_str, "E0109261:'%s' is not in cache.(wxCiGetFileSize)", fname);
		wxci_call_errfn(0, wxci_err_str);
	}
	return wxci_get_fsize_without_cache(fname);
}

// Address: 0x00140920
Sint32 wxCiGetFileSize(const char *fname)
{
	char path[256];
	if (fname == 0) {
		wxci_call_errfn(0, "E0092901:fname is null.(wxCiGetFileSize)");
		return 0;
	}
	appendRtDir(path, fname);
	return wxci_get_fsize_from_fpath(path);
}

// Address: 0x00140990
void *wxCiOpen(const char *fname, void *dir, Sint32 rw)
{
	char path[256];
	Sint32 size;
	WXCI h;
	HANDLE hf;
	if (fname == 0) {
		wxci_call_errfn(0, "E0092908:fname is null.(wxCiOpen)");
		return 0;
	}
	if (rw != 0) {
		wxci_call_errfn(0, "E0092909:rw is illigal.(wxCiOpen)");
		return 0;
	}
	h = wxci_alloc();
	if (h == 0) {
		wxci_call_errfn(h, "E0092910:not enough handle resource.(wxCiOpen)");
		return 0;
	}
	appendRtDir(path, fname);
	lstrcpyA(h->name, path);
	hf = 0;
	if (wxci_get_finfo != 0) {
		hf = wxci_get_finfo(path, &size);
		if (hf == 0) {
			wsprintf(wxci_err_str, "E0109141:'%s' is not in cache.(wxCiOpen)", path);
			wxci_call_errfn(0, wxci_err_str);
		}
	}
	if (hf != 0) {
		h->incache = 1;
	} else {
		hf = wxci_open_without_cache(path);
		size = wxci_get_fsize_from_fpath(h->name);
		if (hf == 0) {
			wxci_free(h);
			return 0;
		}
	}
	h->hfile = hf;
	h->size = size;
	wxci_reset_hn(h);
	return h;
}

// Address: 0x00140AF0
void wxCiStopTr(void *hn)
{
	WXCI h = (WXCI)hn;
	if (h == 0) {
		wxci_call_errfn(h, "E0092912:handl is null.");
		return;
	}
	if (h->stat == 0)
		return;
	if (h->stat == 2)
		wxci_wait_trans_comp(h);
	wxCrsLock();
	h->started = 0;
	h->busy = 0;
	h->stat = 0;
	wxCrsUnlock();
}

// Not in the image: unused, dropped by /OPT:REF.
void wxci_discard_handle(WXCI h)
{
	if (h->incache == 0 && h->hfile != 0) {
		wxci_close_without_cache(h->hfile);
		h->hfile = 0;
	}
	wxCrsLock();
	h->used = 0;
	wxci_free(h);
	wxCrsUnlock();
}

// Address: 0x00140B50
CVFS_DEV_IF *wxCiGetInterface(void)
{
	(void)wxci_build;
	memset(wxci_root_dir, 0, sizeof(wxci_root_dir));
	QueryPerformanceFrequency((LARGE_INTEGER *)&wxci_ticksPerMs);
	wxci_ticksPerMs = wxci_ticksPerMs / 1000;
	return &wxci_vtbl;
}

// Address: 0x00140BA0
void wxCiExecHndl(WXCI h)
{
	wxCrsLock();
	if (wxci_svrflg != 0) {
		wxCrsUnlock();
		return;
	}
	wxci_svrflg = 1;
	wxCrsUnlock();
	if (h->stat == 2) {
		if (h->started == 1)
			wxci_start_trans(h);
		if (h->busy == 1) {
			if (wxci_rdmode == 0)
				SleepEx(0, 1);
			else
				h->busy = 0;
			if (h->busy == 0) {
				h->lastbytes = h->secsize * h->nreq;
				h->pos += h->nreq;
				h->stat = 1;
			}
		}
	}
	wxci_svrflg = 0;
}

// Address: 0x00140C30
void wxCiExecServer(void)
{
	Sint32 i;
	for (i = 0; i < 40; i++) {
		if (wxci_obj[i].used != 0)
			wxCiExecHndl(&wxci_obj[i]);
	}
}

void wxci_close_without_cache(HANDLE hf)
{
	Sint32 level = wxCrsForceUnlock();
	CloseHandle(hf);
	wxCrsRestoreLock(level);
}

// Address: 0x00140C60
void wxCiClose(void *hn)
{
	WXCI h = (WXCI)hn;
	if (h == 0)
		return;
	wxCiStopTr(h);
	if (h->incache == 0 && h->hfile != 0)
		wxci_close_without_cache(h->hfile);
	if (h->used == 1) {
		h->used = 0;
		wxci_free(h);
	}
}

// Address: 0x0022DB98
CVFS_DEV_IF wxci_vtbl = {
	wxCiExecServer,
	wxCiEntryErrFunc,
	wxCiGetFileSize,
	0,
	wxCiOpen,
	wxCiClose,
	wxCiSeek,
	wxCiTell,
	wxCiReqRd,
	0,
	wxCiStopTr,
	wxCiGetStat,
	wxCiGetSctLen,
	wxCiSetSctLen,
	wxCiGetNumTr,
};

// Address: 0x002615C4
void (*wxci_err_func)() = {0};

// Address: 0x002615C8
void * wxci_err_obj = 0;

// Address: 0x002615CC
HANDLE (*wxci_get_hndl)(char *fname) = {0};

// Address: 0x002615D0
Sint32 (*wxci_get_fsize)(char *fname) = {0};

// Address: 0x002615D4
HANDLE (*wxci_get_finfo)(char *fname, Sint32 *size) = {0};

// Address: 0x002615D8
Sint32 wxci_svrflg = 0;
