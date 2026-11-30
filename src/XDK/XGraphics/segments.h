/* Where the XGraphics code and data go; the linker folds them all into one section. */
#pragma code_seg("XGRPH")
#pragma data_seg("XGRPH_RW")
#pragma bss_seg("XGRPH_RW")
#pragma const_seg("XGRPH_RD")
#pragma comment(linker, "/merge:XGRPH_RD=XGRPH")
#pragma comment(linker, "/merge:XGRPH_RW=XGRPH")
#pragma comment(linker, "/section:XGRPH,ERW")
