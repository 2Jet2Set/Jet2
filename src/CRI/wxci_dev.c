// CompileFlags: /O2 /Gy
/* CRI wxCi device table (wxci_dev): a table of 16 devices (0x30 bytes each at
   0x269D80), each a prefix name and a ring of file entries (handle, size,
   next, name), and the three lookup callbacks the table installs for wxCi
   (wxci.c: wxci_get_hndl/D0/D4 = open handle, size, handle plus size by file
   name). Init/finish are reference counted through wxfic_init_cnt. Unit
   evidence: only these functions touch the table at 0x269D80 and the three
   callbacks; they follow the SJ critical section and precede the lock thunks
   (mw_lock.c), and wxci.c is the only user of the callbacks. Nothing in the
   linked game calls the entries below the callbacks (the table is filled by
   a part of the library that is not linked). Written from the disassembly. */
#include "fold_wxci_dev.h"
#include "cri_ext.h"

typedef void *HANDLE;

typedef struct _wxdev_file {
	HANDLE hfile;
	Sint32 size;
	struct _wxdev_file *next;
	char *name;
} WXDEV_FILE;

typedef struct {
	Sint32 used;
	Sint32 ownsHeap;
	HANDLE heap;
	void *mem;
	Sint32 memsize;
	Sint32 unused_0x14;
	char *name;
	Sint32 unused_0x1c;
	Sint32 unused_0x20;
	Sint32 nfile;
	WXDEV_FILE *head;
	WXDEV_FILE *cur;
} WXDEV;

extern WXDEV wxfic_obj[16];
extern Sint32 wxfic_init_cnt;
// Layout: stand-in (the three lookup callbacks are declared here as void pointers, unlike their definitions in wxci.c)
extern void *wxci_get_hndl;
extern void *wxci_get_fsize;
extern void *wxci_get_finfo;
extern int __stdcall CloseHandle(HANDLE);
extern int __stdcall lstrlenA(const char *);
extern int __stdcall lstrcmpiA(const char *, const char *);
extern HANDLE __stdcall HeapDestroy(HANDLE);
extern int __stdcall HeapFree(HANDLE, Uint32, void *);

// Address: 0x00143510
// Status: matching
// Closes the file handle of an entry and clears the handle and size; the
// per-entry callback of wxFicEnumFileInfo used by wxFicDestroy.
Sint32 wxfic_close_func(WXDEV_FILE *f, void *arg)
{
	if (f->hfile != 0)
		CloseHandle(f->hfile);
	f->hfile = 0;
	f->size = 0;
	return 0;
}

// Address: 0x00143540
// Status: matching
// Finds the file entry of a path: the device is the one whose prefix name equals the
// start of the path (case-insensitive), the entry the one whose name equals the rest.
// The ring cursor advances past each entry tried.
WXDEV_FILE *wxFicGetFileInfo(char *path)
{
	Sint32 d;
	for (d = 0; d < 16; d++) {
		WXDEV *dev = &wxfic_obj[d];
		if (dev->used != 0) {
			char *name = dev->name;
			Sint32 len = lstrlenA(name);
			char *rest = path + len;
			char ch = path[len];
			Sint32 same;
			Sint32 n;
			Sint32 i;
			path[len] = 0;
			same = lstrcmpiA(name, path);
			path[len] = ch;
			if (same != 0)
				continue;
			n = dev->nfile;
			dev->cur = dev->head;
			for (i = 0; i < n; i++) {
				WXDEV_FILE *f = dev->cur;
				dev->cur = f->next;
				if (dev->cur == 0)
					dev->cur = dev->head;
				if (lstrcmpiA(rest, f->name) == 0)
					return f;
			}
		}
	}
	return 0;
}

// Address: 0x001435E0
// Status: matching
// wxCi callback (wxci_get_finfo): handle of a file by name, with its size.
HANDLE wxFicGetFinfo(char *path, Sint32 *size)
{
	WXDEV_FILE *f = wxFicGetFileInfo(path);
	if (f == 0)
		return 0;
	*size = f->size;
	return f->hfile;
}

// Address: 0x00143600
// Status: matching
// wxCi callback (wxci_get_hndl): handle of a file by name.
HANDLE wxFicGetFileHandle(char *path)
{
	WXDEV_FILE *f = wxFicGetFileInfo(path);
	if (f == 0)
		return 0;
	return f->hfile;
}

// Address: 0x00143620
// Status: matching
// wxCi callback (wxci_get_fsize): size of a file by name, -1 when unknown.
Sint32 wxFicGetFileSize(char *path)
{
	WXDEV_FILE *f = wxFicGetFileInfo(path);
	if (f == 0)
		return -1;
	return f->size;
}

// Address: 0x00143640
// Status: matching
// Calls cb(entry, arg) for every entry of the ring once, starting at the head,
// until a call returns -1.
void wxFicEnumFileInfo(WXDEV *dev, Sint32 (*cb)(WXDEV_FILE *f, void *arg), void *arg)
{
	Sint32 i;
	Sint32 n = dev->nfile;
	dev->cur = dev->head;
	for (i = 0; i < n; i++) {
		WXDEV_FILE *f = dev->cur;
		dev->cur = f->next;
		if (dev->cur == 0)
			dev->cur = dev->head;
		if (cb(f, arg) == -1)
			break;
	}
}

// Address: 0x00143690
// Status: matching
// Reference counted init: clears the device table and installs the callbacks.
void wxFicInit(void)
{
	if (wxfic_init_cnt == 0) {
		memset(wxfic_obj, 0, sizeof(wxfic_obj));
		wxci_get_hndl = wxFicGetFileHandle;
		wxci_get_fsize = wxFicGetFileSize;
		wxci_get_finfo = wxFicGetFinfo;
	}
	wxfic_init_cnt++;
}

// Address: 0x001436D0
// Status: matching
// Closes every file of a device, clears the heap block it owns and the device.
void wxFicDestroy(WXDEV *dev)
{
	HANDLE heap;
	void *mem;
	Sint32 size;
	wxFicEnumFileInfo(dev, wxfic_close_func, 0);
	heap = dev->heap;
	mem = dev->mem;
	size = dev->memsize;
	memset(mem, 0, size);
	if (dev->ownsHeap != 0) {
		HeapFree(heap, 0, mem);
		HeapDestroy(heap);
		dev->heap = 0;
		dev->mem = 0;
		dev->memsize = 0;
	}
	memset(dev, 0, sizeof(WXDEV));
}

// Address: 0x00143740
// Status: matching
// Reference counted finish: releases every device and clears the table and the
// callbacks.
void wxFicFinish(void)
{
	Sint32 d;
	if (--wxfic_init_cnt == 0) {
		for (d = 0; d < 16; d++) {
			if (wxfic_obj[d].used != 0)
				wxFicDestroy(&wxfic_obj[d]);
		}
		memset(wxfic_obj, 0, sizeof(wxfic_obj));
		wxci_get_hndl = 0;
		wxci_get_fsize = 0;
		wxci_get_finfo = 0;
	}
}

// Address: 0x0026178C
Sint32 wxfic_init_cnt = {0};
