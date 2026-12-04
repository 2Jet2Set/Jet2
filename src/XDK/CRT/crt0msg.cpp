// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _NMSG_WRITE, _GET_RTERRMSG (not in the image) and _FF_MSGBANNER with the runtime error message table.
   startup/crt0msg.c (_XBOX build: the
   message goes to OutputDebugStringA). */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define NULL 0
#define _RT_FLOAT 2
#define _RT_SPACEARG 8
#define _RT_SPACEENV 9
#define _RT_ABORT 10
#define _RT_THREAD 16
#define _RT_LOCK 17
#define _RT_HEAP 18
#define _RT_OPENCON 19
#define _RT_ONEXIT 24
#define _RT_PUREVIRT 25
#define _RT_STDIOINIT 26
#define _RT_LOWIOINIT 27
#define _RT_HEAPINIT 28
#define _RT_DOMAIN 120
#define _RT_SING 121
#define _RT_TLOSS 122
#define _RT_CRNL 252
#define _RT_BANNER 255
#define _RT_FLOAT_TXT "R6002\r\n- floating point not loaded\r\n"
#define _RT_SPACEARG_TXT "R6008\r\n- not enough space for arguments\r\n"
#define _RT_SPACEENV_TXT "R6009\r\n- not enough space for environment\r\n"
#define _RT_ABORT_TXT "\r\nThis application has requested the Runtime to terminate it in an unusual way.\nPlease contact the application's support team for more information.\r\n"
#define _RT_THREAD_TXT "R6016\r\n- not enough space for thread data\r\n"
#define _RT_LOCK_TXT "R6017\r\n- unexpected multithread lock error\r\n"
#define _RT_HEAP_TXT "R6018\r\n- unexpected heap error\r\n"
#define _RT_OPENCON_TXT "R6019\r\n- unable to open console device\r\n"
#define _RT_ONEXIT_TXT "R6024\r\n- not enough space for _onexit/atexit table\r\n"
#define _RT_PUREVIRT_TXT "R6025\r\n- pure virtual function call\r\n"
#define _RT_STDIOINIT_TXT "R6026\r\n- not enough space for stdio initialization\r\n"
#define _RT_LOWIOINIT_TXT "R6027\r\n- not enough space for lowio initialization\r\n"
#define _RT_HEAPINIT_TXT "R6028\r\n- unable to initialize heap\r\n"
#define _RT_DOMAIN_TXT "DOMAIN error\r\n"
#define _RT_SING_TXT "SING error\r\n"
#define _RT_TLOSS_TXT "TLOSS error\r\n"
#define _RT_CRNL_TXT "\r\n"
#define _RT_BANNER_TXT "runtime error "

extern "C" void __stdcall OutputDebugStringA(char *);

struct rterrmsgs {
    int rterrno;
    char *rterrtxt;
};

static struct rterrmsgs rterrs[] = {
    {_RT_FLOAT, _RT_FLOAT_TXT},
    {_RT_SPACEARG, _RT_SPACEARG_TXT},
    {_RT_SPACEENV, _RT_SPACEENV_TXT},
    {_RT_ABORT, _RT_ABORT_TXT},
    {_RT_THREAD, _RT_THREAD_TXT},
    {_RT_LOCK, _RT_LOCK_TXT},
    {_RT_HEAP, _RT_HEAP_TXT},
    {_RT_OPENCON, _RT_OPENCON_TXT},
    {_RT_ONEXIT, _RT_ONEXIT_TXT},
    {_RT_PUREVIRT, _RT_PUREVIRT_TXT},
    {_RT_STDIOINIT, _RT_STDIOINIT_TXT},
    {_RT_LOWIOINIT, _RT_LOWIOINIT_TXT},
    {_RT_HEAPINIT, _RT_HEAPINIT_TXT},
    {_RT_DOMAIN, _RT_DOMAIN_TXT},
    {_RT_SING, _RT_SING_TXT},
    {_RT_TLOSS, _RT_TLOSS_TXT},
    {_RT_CRNL, _RT_CRNL_TXT},
    {_RT_BANNER, _RT_BANNER_TXT}};
#define _RTERRCNT (sizeof(rterrs) / sizeof(struct rterrmsgs))

// Layout: stand-in (a C source of the runtime compiled as C++, its definitions wrapped in extern "C")
extern "C" {
void (*_adbgmsg)(void) = NULL;
void __cdecl _NMSG_WRITE(int rterrnum);

// Address: 0x001810a7
// Status: matching
void __cdecl _NMSG_WRITE(int rterrnum) {
    int tblindx;

    for (tblindx = 0; tblindx < _RTERRCNT; tblindx++)
        if (rterrnum == rterrs[tblindx].rterrno)
            break;
    if (rterrnum == rterrs[tblindx].rterrno) {
        OutputDebugStringA(rterrs[tblindx].rterrtxt);
    }
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's crt0msg.obj).
char *__cdecl _GET_RTERRMSG(int rterrnum) {
    int tblindx;

    for (tblindx = 0; tblindx < _RTERRCNT; tblindx++)
        if (rterrnum == rterrs[tblindx].rterrno)
            break;
    if (rterrnum == rterrs[tblindx].rterrno)
        return rterrs[tblindx].rterrtxt;
    else
        return NULL;
}

// Address: 0x001810d3
// Status: matching
void __cdecl _FF_MSGBANNER(void) {
    _NMSG_WRITE(_RT_CRNL);
    if (_adbgmsg != 0)
        _adbgmsg();
    _NMSG_WRITE(_RT_BANNER);
}
}
