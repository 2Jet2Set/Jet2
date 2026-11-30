/* Where the DirectSound code and data go; the linker folds them all into one section. */
#pragma code_seg("DSOUND")
#pragma data_seg("DSOUND_RW")
#pragma bss_seg("DSOUND_URW")
#pragma const_seg("DSOUND_RD")
#pragma comment(linker, "/merge:DSOUND_RD=DSOUND")
#pragma comment(linker, "/merge:DSOUND_RW=DSOUND")
#pragma comment(linker, "/merge:DSOUND_URW=DSOUND")
#pragma comment(linker, "/section:DSOUND,ERW")
