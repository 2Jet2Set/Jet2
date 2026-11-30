// CompileFlags: /O2 /Gy
/* CRI RNA timer: mwTmrGetTime, the clock of the dummy driver, alone in mw_rnatm.obj as in the SDK. Its
   constant 1e-6 lies right ahead of mw_rnadmy's version pointer. */
#include "cri_ext.h"

typedef __int64 Sint64;

extern int __stdcall QueryPerformanceFrequency(Sint64 *);
extern int __stdcall QueryPerformanceCounter(Sint64 *);

// Address: 0x00143280
// Status: matching
// Microseconds of the performance counter; 0 when the counter is unavailable.
Sint32 mwTmrGetTime(void)
{
	Sint64 count;
	Sint64 freq;
	if (!QueryPerformanceFrequency(&freq))
		return 0;
	QueryPerformanceCounter(&count);
	return (Sint32)(count / (freq * 1.0e-6f));
}
