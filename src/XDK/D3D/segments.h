/* Where the D3D code and data go; the linker folds them all into one section. Initialized data stays in .data:
   precomp.hpp names D3D_RW for it, but d3dver.h, which it includes behind these pragmas, puts the library's build
   stamp in .XBLD$V and ends with data_seg(), as the XDK's own objects show (g_SlotMapping and math.cpp's two
   constants in .data). */
#pragma code_seg("D3D")
#pragma data_seg("D3D_RW")
#pragma bss_seg("D3D_URW")
#pragma const_seg("D3D_RD")
#pragma data_seg()
#pragma comment(linker, "/merge:D3D_RD=D3D")
#pragma comment(linker, "/merge:D3D_RW=D3D")
#pragma comment(linker, "/merge:D3D_URW=D3D")
#pragma comment(linker, "/section:D3D,ERW")
