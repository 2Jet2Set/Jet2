// CompileFlags: /O2 /Ob0 /Gy
/* CRI middleware error callback (mw_err): the error function pair set once
   by the middleware initialiser (mwRnaInit calls mwRnaErrEntryFunc(0, 0)) and
   called with a formatted message by the mwRna members (mw_rna.c) and
   mwSndOpenPort (mw_snd.c). Unit evidence: the two functions share the
   function/object pair at 0x26177C and the 256 byte message buffer at
   0x26A280; the address range is adjacent to lsc_stm.c and rnadmy but no
   data is shared with either. Written from the disassembly. */
#include "fold_mw_err.h"
#include "cri_ext.h"

extern void (*mwg_rna_err_func)(void *obj, Char8 *msg);
extern void *mwg_rna_err_obj;
extern Char8 mwg_rna_err_msg[256];
extern int __cdecl vsprintf(char *, const char *, char *);

// Address: 0x001431F0
// Status: matching
// Registers the error function and object (a null function clears both) and
// clears the message buffer.
void mwRnaErrEntryFunc(void (*func)(void *obj, Char8 *msg), void *obj)
{
	if (func == 0) {
		mwg_rna_err_func = 0;
		mwg_rna_err_obj = 0;
	} else {
		mwg_rna_err_func = func;
		mwg_rna_err_obj = obj;
	}
	memset(mwg_rna_err_msg, 0, sizeof(mwg_rna_err_msg));
}

// Address: 0x00143240
// Status: matching
// Quality: stand-in (the argument list is reached by the hand-expanded va_start address of the format, without va_list)
// Formats the message into the buffer and hands it to the registered function.
void mwRnaErrCallFunc(const char *fmt, ...)
{
	vsprintf(mwg_rna_err_msg, fmt, (char *)&fmt + sizeof(fmt));
	if (mwg_rna_err_func != 0)
		mwg_rna_err_func(mwg_rna_err_obj, mwg_rna_err_msg);
}

// Address: 0x0026177C
void (*mwg_rna_err_func)(void *obj, Char8 *msg) = {0};

// Address: 0x00261780
void * mwg_rna_err_obj = {0};
