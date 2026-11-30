/* JSRF Decompilation: XDK/CRT/mtdll.h
The per-thread data of the multithread CRT: the _XBOX x86 part of mtdll.h. _getptd (tidtable.cpp) hands out the block of the current thread.
*/

#ifndef _INC_MTDLL
#define _INC_MTDLL

#ifdef __cplusplus
extern "C" {
#endif

#ifndef _UINTPTR_T_DEFINED
typedef unsigned int uintptr_t;
#define _UINTPTR_T_DEFINED
#endif

#ifndef _WCHAR_T_DEFINED
typedef unsigned short wchar_t;
#define _WCHAR_T_DEFINED
#endif

// The multibyte code page of a thread (mbctype.c fills it in)
typedef struct threadmbcinfostruct {
	int            refcount;
	int            mbcodepage;
	int            ismbcodepage;
	int            mblcid;
	unsigned short mbulinfo[6];
	char           mbctype[257];
	char           mbcasemap[256];
} threadmbcinfo;
typedef threadmbcinfo * pthreadmbcinfo;

// Structure for each thread's data
struct _tiddata {
	unsigned long    _tid;             // thread ID
	uintptr_t        _thandle;         // thread handle
	int              _terrno;          // errno value
	unsigned long    _tdoserrno;       // _doserrno value
	unsigned int     _fpds;            // Floating Point data segment
	unsigned long    _holdrand;        // rand() seed value
	char           * _token;           // ptr to strtok() token
	wchar_t        * _wtoken;          // ptr to wcstok() token
	unsigned char  * _mtoken;          // ptr to _mbstok() token
	// following pointers get malloc'd at runtime
	char           * _errmsg;          // ptr to strerror()/_strerror() buff
	wchar_t        * _werrmsg;         // ptr to _wcserror()/__wcserror() buff
	char           * _namebuf0;        // ptr to tmpnam() buffer
	wchar_t        * _wnamebuf0;       // ptr to _wtmpnam() buffer
	char           * _namebuf1;        // ptr to tmpfile() buffer
	wchar_t        * _wnamebuf1;       // ptr to _wtmpfile() buffer
	char           * _asctimebuf;      // ptr to asctime() buffer
	wchar_t        * _wasctimebuf;     // ptr to _wasctime() buffer
	void           * _gmtimebuf;       // ptr to gmtime() structure
	char           * _cvtbuf;          // ptr to ecvt()/fcvt buffer
	// following fields are needed by _beginthread code
	void           * _initaddr;        // initial user thread address
	void           * _initarg;         // initial user thread argument
	// following three fields are needed to support signal handling and runtime errors
	void           * _pxcptacttab;     // ptr to exception-action table
	void           * _tpxcptinfoptrs;  // ptr to exception info pointers
	int              _tfpecode;        // float point exception code
	// pointer to the copy of the multibyte character information used by the thread
	pthreadmbcinfo   ptmbcinfo;
	// following field is needed by NLG routines
	unsigned long    _NLG_dwCode;
	// Per-thread data needed by C++ exception handling
	void           * _terminate;       // terminate() routine
	void           * _unexpected;      // unexpected() routine
	void           * _translator;      // S.E. translator
	void           * _curexception;    // current exception
	void           * _curcontext;      // current exception context
	int              _ProcessingThrow; // for uncaught_exception
	void           * _pFrameInfoChain;
};
typedef struct _tiddata * _ptiddata;

_ptiddata __cdecl _getptd(void);  // return address of per-thread CRT data
void __cdecl _freeptd(_ptiddata); // free up a per-thread CRT data block

#ifdef __cplusplus
}
#endif

#endif
