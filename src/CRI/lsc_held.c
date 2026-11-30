// LinkBefore: CRI/adx_errs.c
// Layout: stand-in (the image keeps lsc.obj's copy of E0004 behind that object's other messages: LSC_EntryFname, which
// the link dropped, used it there (the SDK's later lsc.obj has the function behind LSC_EntryFileRange); the live user
// is lsc_StatWait of lsc_svr.c. Written out it calls ADXSTM_OpenFname and ADXSTM_GetFileLen, which adx_stmc.c does not
// have, and adds entries to the linker's sort of identical functions)
extern __declspec(selectany) const char * const lsc_open_failed = "E0004: Can not open '%s'";
