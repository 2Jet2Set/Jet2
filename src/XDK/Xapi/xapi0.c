/* JSRF Decompilation: XDK/Xapi/xapi0.c
Entrypoint for Xbox programs.
Awkwardly, the placement in the .xbe suggests this is not part of the C runtime
(which is normally what provides mainCRTStartup()), but rather part of Xapi.
It's been named xapi0 in analogy to crt0 in a C runtime.
*/

#include "../CRT/stddef.h"
#include "../Win32.h"

// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
#define XLD_LAUNCH_DASHBOARD_ERROR 1
#define XLD_ERROR_INVALID_XBE      1

// The thread-local storage directory and what the linker and xapitls provide with it
extern struct IMAGE_TLS_DIRECTORY {
	DWORD   StartAddressOfRawData;
	DWORD   EndAddressOfRawData;
	DWORD * AddressOfIndex;
	void  * AddressOfCallbacks;
	DWORD   SizeOfZeroFill;
	DWORD   Characteristics;
} _tls_used;
extern int _tls_array;
extern int _tls_index;

extern int XapiTlsSize;

DWORD __stdcall mainXapiStartup(LPVOID lpThreadParameter);
void  __stdcall XapiInitProcess(void);
BOOL __stdcall CloseHandle(HANDLE hHandle);

typedef DWORD (__stdcall * LPTHREAD_START_ROUTINE)(LPVOID lpThreadParameter);
HANDLE __stdcall CreateThread(
	void                   * lpThreadAttributes,
	DWORD                    dwStackSize,
	LPTHREAD_START_ROUTINE   lpStartAddress,
	LPVOID                   lpParameter,
	DWORD                    dwCreationFlags,
	DWORD                  * lpThreadId
);

void __stdcall XapiBootToDash(
	DWORD dwReason,
	DWORD dwParameter1,
	DWORD dwParameter2
);

// Every program is supposed to have a main(), so we can just assume its
// existence with a declaration here.  Interestingly, it's called with
// arguments here despite being declared without any on the developer's side.
int main(
	int      argc,
	char * * argv,
	char * * envp
);

void _cinit(void);
void _rtinit(void);

typedef unsigned char BOOLEAN;
typedef ULONG ULONG_PTR;

/* The kernel's inline accessors (ntos.h, dm.h) as statics of the object. Their out-of-line
   copies are the first COMDATs of xapilib's xapi0.obj, ahead of mainXapiStartup. */
// Layout: stand-in (padded views of the processor block and the thread, read at the raw offsets 0x250 and 0x28 through forced-inline helpers made up for them)
typedef struct _KPRCB_DM { char pad_0x000[0x250]; PVOID DebugMonitorData; } KPRCB_DM, *PKPRCB_DM;
typedef struct _KTHREAD_TLS { char pad_0x00[0x28]; PVOID TlsData; } KTHREAD_TLS, *PKTHREAD_TLS;

static __forceinline PKPRCB_DM __stdcall KeGetCurrentPrcb(void)
{
    __asm mov eax, fs:[20h]
}

static __forceinline PKTHREAD_TLS __stdcall KeGetCurrentThread(void)
{
    __asm mov eax, fs:[28h]
}

// Data shared between the debug monitor and XAPI
typedef struct _DMXAPI {
    BOOLEAN XapiStarted;
    ULONG LastErrorTlsOff;
    ULONG CurrentFiberTlsOff;
} DMXAPI, *PDMXAPI;

static __forceinline PVOID __stdcall DmGetCurrentValue(ULONG ulOff)
{
    PVOID pdmi = KeGetCurrentPrcb()->DebugMonitorData;
    return pdmi ? *(PVOID *)((ULONG_PTR)pdmi + ulOff) : NULL;
}

#define DmGetCurrentXapi() ((PDMXAPI)DmGetCurrentValue(0x24))   /* DMINIT's XapiData */

// Address: 0x00147FB4
// Status: matching
DWORD __stdcall mainXapiStartup(LPVOID lpThreadParameter) {
	XapiInitProcess();

	{
		/* Tell the debugger where some of our data is*/
		PDMXAPI pdmxapi;
		pdmxapi = DmGetCurrentXapi();
		if(pdmxapi) {
			extern __declspec(thread) DWORD XapiLastErrorCode;
			pdmxapi->LastErrorTlsOff = (ULONG_PTR)&XapiLastErrorCode -
				(ULONG_PTR)KeGetCurrentThread()->TlsData;
			pdmxapi->XapiStarted = TRUE;
		}
	}

	_rtinit();
	_cinit();

	main(0, NULL, NULL);

	XapiBootToDash(XLD_LAUNCH_DASHBOARD_ERROR, XLD_ERROR_INVALID_XBE, 0);

	return 0;
}

// Address: 0x00148023
// Status: matching
void mainCRTStartup(void) {
/* The true entrypoint of the game, spawning a thread for the rest to run in
The linker automatically sets this function to the entrypoint.
*/
	HANDLE thread;

	// Figure out available thread-local storage (used by CreateThread())
	XapiTlsSize = 4 + ((
		(_tls_used.EndAddressOfRawData - _tls_used.StartAddressOfRawData) +
		_tls_used.SizeOfZeroFill
	) + 15 & 0xFFFFFFF0); // Round up to nearest 0x10
	*_tls_used.AddressOfIndex = -1 * XapiTlsSize/4;

	// Launch program as a thread
	thread = CreateThread(NULL, 0, mainXapiStartup, NULL, 0, NULL);

	// Boot back to dashboard with an error message if launching failed
	if (thread == NULL)
		XapiBootToDash(XLD_LAUNCH_DASHBOARD_ERROR, XLD_ERROR_INVALID_XBE, 0);

	CloseHandle(thread);
}
