// CompileFlags: /O2 /Ob0 /Gy
/* CRI linked stream control (LSC): the error callback's registration and call (lsc_err.obj of the SDK).
   Written from the disassembly. */
#include "cri_ext.h"

extern void (*lsc_err_func)(void *obj, Char8 *msg);
extern void *lsc_err_obj;
extern Char8 lsc_err_msg[];
extern int __cdecl vsprintf(char *, const char *, char *);

// Address: 0x00142F20
// Status: matching
// Registers the error callback. A null function clears both.
void LSC_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj)
{
	if (func == 0) {
		lsc_err_func = 0;
		lsc_err_obj = 0;
		return;
	}
	lsc_err_func = func;
	lsc_err_obj = obj;
}

// Address: 0x00142F50
// Status: matching
// Quality: stand-in (the argument list is reached by the hand-expanded va_start address of the format, without va_list)
// Formats the message into lsc_err_msg and hands it to the registered callback.
void LSC_CallErrFunc(const char *fmt, ...)
{
	vsprintf(lsc_err_msg, fmt, (char *)&fmt + sizeof(fmt));
	if (lsc_err_func != 0)
		lsc_err_func(lsc_err_obj, lsc_err_msg);
}

// Address: 0x0026174C
void (*lsc_err_func)(void *obj, Char8 *msg) = {0};

// Address: 0x00261750
void * lsc_err_obj = {0};
