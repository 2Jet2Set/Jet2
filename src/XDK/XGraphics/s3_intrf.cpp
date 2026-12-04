// CompileFlags: /O1giy /GF /GX /Gz /Gy
/* Copyright (c) 1997-1998 S3 Inc. All Rights Reserved.
   xgraphics/dxtc/s3_intrf.cpp and s3_quant.h, checked against the
   4134 XBE. The size-optimized settings and /Gz reproduce the XBE bodies;
   /Gz gives the quantizer calls their original callee stack cleanup. */
#include "segments.h"
#include "../Win32.h"
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
extern "C" void * __cdecl memset(void *, int, unsigned int);
extern "C" double __cdecl floor(double);
void __cdecl operator delete[](void *);
#pragma intrinsic(memset)
#define _ASSERTE(x) ((void)0)
#define NULL 0
#define WINAPI __stdcall
#define FAILED(x) ((HRESULT)(x) < 0)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define min(a,b) (((a)<(b))?(a):(b))
#define XGCOMPRESS_PREMULTIPLY 1
#define XGCOMPRESS_NEEDALPHA0 2
#define XGCOMPRESS_NEEDALPHA1 4
#define XGCOMPRESS_PROTECTNONZERO 8

enum D3DFORMAT {
    D3DFMT_DXT1 = 0x0c,
    D3DFMT_DXT2 = 0x0e,
    D3DFMT_DXT4 = 0x0f,
    D3DFMT_LIN_A1R5G5B5 = 0x10,
    D3DFMT_LIN_R5G6B5 = 0x11,
    D3DFMT_LIN_A8R8G8B8 = 0x12,
    D3DFMT_LIN_X1R5G5B5 = 0x1c,
    D3DFMT_LIN_A4R4G4B4 = 0x1d,
    D3DFMT_LIN_X8R8G8B8 = 0x1e,
    D3DFMT_LIN_R6G5B5 = 0x37,
    D3DFMT_LIN_R5G5B5A1 = 0x3d,
    D3DFMT_LIN_R4G4B4A4 = 0x3e,
    D3DFMT_LIN_A8B8G8R8 = 0x3f,
    D3DFMT_LIN_B8G8R8A8 = 0x40,
    D3DFMT_LIN_R8G8B8A8 = 0x41
};
// RGB encoding types
#define S3TC_ENCODE_RGB_FULL            0x0
#define S3TC_ENCODE_RGB_COLOR_KEY       0x1
#define S3TC_ENCODE_RGB_ALPHA_COMPARE   0x2
#define _S3TC_ENCODE_RGB_MASK           0xff

// alpha encoding types
#define S3TC_ENCODE_ALPHA_NONE          0x000
#define S3TC_ENCODE_ALPHA_EXPLICIT      0x100
#define S3TC_ENCODE_ALPHA_INTERPOLATED  0x200
#define _S3TC_ENCODE_ALPHA_MASK         0xff00

// additional alpha encoding flags
#define S3TC_ENCODE_ALPHA_NEED0             0x10000
#define S3TC_ENCODE_ALPHA_NEED1             0x20000
#define S3TC_ENCODE_ALPHA_PROTECTNONZERO    0x40000

#define	MAX_PIXEL_PER_BLOCK		16

    /* RGB block structure, contains array of texels with colors in RGB888 
       format as well as variables for coded results			    */

typedef struct _RGBBlock {
    /* INPUTS */
    int n;			/* number of texels for  this block	    */
    double colorChannel[MAX_PIXEL_PER_BLOCK][3];	
				/* array of RGB channel values		
				   assumed to be  normalized to [0.,1.]	    */
    double weight[3];		/* quantization weights on each channel	    */
    int inLevel;		/* quantization level (type)	
				   3 - quantized to line with two endpoints
				       and single interpolant inbetween 
				       plus trancparency index if needed;
				   4 - quantized to line with two endpoints
				       and two interpolants inbetween	    */

    /* OUTPUTS */
    int outLevel;		/* actual number of quantized points	    */
    int endPoint[2][3];		/* quantized end points in RGB565 format,
				   unordered				    */
    int index[MAX_PIXEL_PER_BLOCK];		
				/* texel indices to quantized points	    */
} RGBBlock;

    /* Alpha block structure, contains array of texels with alpha in 
       8-bit format plus various variables for coded results		    */
typedef struct _AlphaBlock {
    /* INPUTS */
	int n;			/* number of alpha values for this block    */
	float alpha[MAX_PIXEL_PER_BLOCK];	
				/* array of alpha normalized to [0.,1.]	    */
	int need0;		/* !=0 if exact 0.0 is needed in compressed
				   format ==0 otherwise			    */
	int need1;		/* !=0 if exact 1.0 is needed in compressed
				    format==0 otherwise			    */
    int protectnonzero; /* != 0 if we need to ensure non-zero values
                        don't get quantized to 0 */

    /* OUTPUTS */
	int outLevel;		/* actual number of quantized points	    */
	int endPoint[2];	/* quantized end points in 8-bit alpha,
				   unordered				    */
	int index[MAX_PIXEL_PER_BLOCK];		
				/* alpha texel indices to quantized 
				   points				    */
} AlphaBlock;

    /* for details on the mathematical basis of this, see easys3tc.doc 
       "S3TC made easy"							*/

    /* function which encodes a block					*/
void CodeRGBBlock(RGBBlock *b);

void CodeAlphaBlock(AlphaBlock *b);
			   
// Original inline helper: its bit-scan assembly is emitted in XGCompressRect.
_inline unsigned getNrOfShifts(DWORD dwMask)
{
    _ASSERTE(dwMask);

    // Bit scan forward returns index of 
    // least significant set bit
    _asm { 
        bsf eax, [dwMask]
        mov dwMask, eax
    }

    return dwMask;
}

// Pixel formats for various texture formats we'd like to compress
typedef struct {
    DWORD dwRMask;
    DWORD dwGMask;
    DWORD dwBMask;
    DWORD dwAMask;
    DWORD bpp;
} FORMAT_INFO;


//-----------------------------------------------------------------------------
// Name: GetFormatInfo
// Desc: Returns information about the specified format:
//       * Mask information for each channel of data
//-----------------------------------------------------------------------------
// Address: 0x001BBD18
// Status: matching
HRESULT __stdcall GetFormatInfo( D3DFORMAT fmt, FORMAT_INFO * pfi )
{
    memset( pfi, 0, sizeof( FORMAT_INFO ) );

    switch( fmt )
    {
    case D3DFMT_LIN_A8R8G8B8:
        pfi->dwAMask = 0xFF000000;
        // Fall through
    case D3DFMT_LIN_X8R8G8B8:
        pfi->dwRMask = 0x00FF0000;
        pfi->dwGMask = 0x0000FF00;
        pfi->dwBMask = 0x000000ff;
        pfi->bpp     = 4;
        break;

    case D3DFMT_LIN_R5G6B5:
        pfi->dwRMask = 0x0000F800;
        pfi->dwGMask = 0x000007E0;
        pfi->dwBMask = 0x0000001F;
        pfi->bpp     = 2;
        break;

    case D3DFMT_LIN_A1R5G5B5:
        pfi->dwAMask = 0x00008000;
        // Fall through
    case D3DFMT_LIN_X1R5G5B5:
        pfi->dwRMask = 0x00007C00;
        pfi->dwGMask = 0x000003E0;
        pfi->dwBMask = 0x0000001F;
        pfi->bpp     = 2;
        break;

    case D3DFMT_LIN_A4R4G4B4:
        pfi->dwAMask = 0x0000F000;
        pfi->dwRMask = 0x00000F00;
        pfi->dwGMask = 0x000000F0;
        pfi->dwBMask = 0x0000000F;
        pfi->bpp     = 2;
        break;
                
    case D3DFMT_LIN_R6G5B5:
        pfi->dwRMask = 0x0000FC00;
        pfi->dwGMask = 0x000003E0;
        pfi->dwBMask = 0x0000001F;
        pfi->bpp     = 2;
        break;

    case D3DFMT_LIN_A8B8G8R8:
        pfi->dwAMask = 0xFF000000;
        pfi->dwBMask = 0x00FF0000;
        pfi->dwGMask = 0x0000FF00;
        pfi->dwRMask = 0x000000ff;
        pfi->bpp     = 4;
        break;

    case D3DFMT_LIN_B8G8R8A8:
        pfi->dwBMask = 0xFF000000;
        pfi->dwGMask = 0x00FF0000;
        pfi->dwRMask = 0x0000FF00;
        pfi->dwAMask = 0x000000ff;
        pfi->bpp     = 4;
        break;

    case D3DFMT_LIN_R4G4B4A4:
        pfi->dwRMask = 0x0000F000;
        pfi->dwGMask = 0x00000F00;
        pfi->dwBMask = 0x000000F0;
        pfi->dwAMask = 0x0000000F;
        pfi->bpp     = 2;
        break;

    case D3DFMT_LIN_R5G5B5A1:
        pfi->dwRMask = 0x0000F800;
        pfi->dwGMask = 0x000007C0;
        pfi->dwBMask = 0x0000003E;
        pfi->dwAMask = 0x00000001;
        pfi->bpp     = 2;
        break;

    case D3DFMT_LIN_R8G8B8A8:
        pfi->dwRMask = 0xFF000000;
        pfi->dwGMask = 0x00FF0000;
        pfi->dwBMask = 0x0000FF00;
        pfi->dwAMask = 0x000000ff;
        pfi->bpp     = 4;
        break;

    default:
        return E_INVALIDARG;
    }

    return S_OK;
}



//-----------------------------------------------------------------------------
// Name: XGCompressRect
// Desc: Compresses a texture to the specified buffer in the given format
// This is _almost_ unchanged code from s3.  The top of the function dealing
// with argument checking, texture formats, etc. is new.  Also, some bad loops
// were changed.  This means there may be many opportunities for optimization
//-----------------------------------------------------------------------------
extern "C"
// Address: 0x001BBE7C
// Status: matching
HRESULT __stdcall XGCompressRect( LPVOID pDestBuf,
                               D3DFORMAT DestFormat,
                               DWORD dwDestPitch,
                               DWORD dwWidth,
                               DWORD dwHeight,
                               LPVOID pSrcData,
                               D3DFORMAT SrcFormat,
                               DWORD dwSrcPitch,
                               FLOAT fAlphaRef,
                               DWORD dwFlags )
{
    FORMAT_INFO fi;
    int y;                      // current Y line (steps 4 pixels each)
    unsigned char *lpSrcBuf;    // current beginning of line in source buffer
    unsigned char *lpDstBuf;    // current destination buffer pointer
    int bpp;                    // byte per pixel
    unsigned rgbShift[3];       // bit shifts for given color component
    unsigned aShift;            // bit shift for alpha component
    unsigned aRef;              // adjusted alpha reference value
    DWORD *  rgbBitMask;        // pointer to rgb bit mask
    DWORD dwEncodeType;
    BYTE * pbSrc = NULL;
    FLOAT weight[3] = { 0.3086f, 0.6094f, 0.0820f };
    DWORD dwBytesPerBlock;
    DWORD dwWidthInBytes;
    DWORD DestPitchIncrement;   // Number of BYTEs to increment dest ptr, per row
    BOOL bPreMultiply = dwFlags & XGCOMPRESS_PREMULTIPLY;

    // Check input data and destination buffer
    if( !pSrcData || !pDestBuf )
        return E_INVALIDARG;
    
    // Make sure the format makes sense
    if( DestFormat != D3DFMT_DXT1 &&
        DestFormat != D3DFMT_DXT2 &&
        DestFormat != D3DFMT_DXT4 )
        return E_INVALIDARG;

    // Must be power-of-2 dimensions
    if( dwWidth & ( dwWidth - 1 ) )
        return E_INVALIDARG;
    if( dwHeight & ( dwHeight - 1 ) )
        return E_INVALIDARG;

    // Get info on the source texture format
    if( FAILED( GetFormatInfo( SrcFormat, &fi ) ) )
        return E_INVALIDARG;

    rgbBitMask = &fi.dwRMask;

    switch( DestFormat )
    {
    case D3DFMT_DXT1:
        dwEncodeType = S3TC_ENCODE_RGB_ALPHA_COMPARE|S3TC_ENCODE_ALPHA_NONE;
        dwBytesPerBlock = 8;
        break;
    case D3DFMT_DXT2:
        dwEncodeType = S3TC_ENCODE_RGB_FULL|S3TC_ENCODE_ALPHA_EXPLICIT;
        dwBytesPerBlock = 16;
        break;
    case D3DFMT_DXT4:
        dwEncodeType = S3TC_ENCODE_RGB_FULL|S3TC_ENCODE_ALPHA_INTERPOLATED;
        dwBytesPerBlock = 16;
        break;
    }

    if( dwFlags & XGCOMPRESS_NEEDALPHA0 )
        dwEncodeType |= S3TC_ENCODE_ALPHA_NEED0;
    if( dwFlags & XGCOMPRESS_NEEDALPHA1 )
        dwEncodeType |= S3TC_ENCODE_ALPHA_NEED1;
    if( dwFlags & XGCOMPRESS_PROTECTNONZERO )
        dwEncodeType |= S3TC_ENCODE_ALPHA_PROTECTNONZERO;

    dwWidthInBytes = ( dwWidth >> 2 ) * dwBytesPerBlock;

    // Calculate default pitches, if not specified.
    if( dwSrcPitch == 0 )
        dwSrcPitch = dwWidth * fi.bpp;
    if( dwDestPitch == 0 )
        dwDestPitch = dwWidthInBytes;

    // Number of bytes to skip for each row is the
    // difference between the dest pitch and the width
    // of the compressed data.  Normally, this will be
    // zero, unless a wider pitch was specified.  If this
    // is less than zero, then we were given an invalid
    // pitch
    if( dwDestPitch < dwWidthInBytes )
        return E_INVALIDARG;

    DestPitchIncrement = dwDestPitch - dwWidthInBytes;
    
    // precompute some useful values
    // XGBytesPerPixelFromFormat only understands xbox-flavored formats
    // bpp = XGBytesPerPixelFromFormat( SrcFormat );
    bpp = fi.bpp;
    rgbShift[0] = getNrOfShifts( fi.dwRMask );
    rgbShift[1] = getNrOfShifts( fi.dwGMask );
    rgbShift[2] = getNrOfShifts( fi.dwBMask );
    aShift      = fi.dwAMask ? getNrOfShifts( fi.dwAMask ) : 0;
    if ((dwEncodeType&_S3TC_ENCODE_RGB_MASK)==S3TC_ENCODE_RGB_ALPHA_COMPARE)
    {
        aRef = DWORD( fAlphaRef * ( fi.dwAMask >> aShift ) ) << aShift;
    }

    // now encode stuff (...)
    // Note, we read from the pointer that was given, so it better not be
    // swizzled, and if you want this fast, it better not be write-combined
    // memory
    lpSrcBuf = (unsigned char *)pSrcData;
    lpDstBuf = (unsigned char *)pDestBuf;

    // main y loop, go thru each upper-left most point on all 4x4 blocks
    for ( y = 0; y < (int)dwHeight; y += 4, lpSrcBuf += dwSrcPitch * 4 )
    {
        int x;                      // current X pixel (steps 4 pixels each)
        unsigned char *lpSrcCur;    // pointer to beginning of current source block
        int blockHeight;            // height of current blocks in pixel
        
        blockHeight=min(dwHeight-y,4);
        lpSrcCur=lpSrcBuf;
        // main x loop, go thru each upper left most point on all 4x4 blocks
        for ( x = 0; x <( int)dwWidth; x += 4, lpSrcCur += bpp * 4 )
        {
            int blockWidth;             // width of current block in pixel
            RGBBlock b;                 // current source block
            int k;                      // misc loop var
            int index[16];              // index of encoded texels in RGBBlock
                                        // if index[i] < 0, texel i is not quantizable
                                        // either due to colorkey, alpha compare, or
                                        // outside image boundry
            unsigned short endPt[2];    // RGB565 encoded quantized end points
            int bSwapped;               // end points swapped?
            unsigned dwIndex=0;         // encoded index values

            for (k=0;k<3;k++) 
                    b.weight[k]=weight[k];
            
            blockWidth=min(dwWidth-x,4);
            b.n=0;

            // start by encoding alpha stuff...
            switch(dwEncodeType&_S3TC_ENCODE_ALPHA_MASK)
            {
                case S3TC_ENCODE_ALPHA_NONE:
                    break;
                case S3TC_ENCODE_ALPHA_EXPLICIT:
                    {
                        int iy;                     // inner block pixel loop variable
                        unsigned char *lpCur;       // current pixel

                        if( fi.dwAMask )
                        {
                            lpCur=lpSrcCur;

                            // go thru all pixels in the block and write out the alpha values
                            for ( iy = 0 ; iy < 4 ; iy++, lpCur += dwSrcPitch - 4 * bpp )
                            {
                                if (iy<blockHeight)         // skip if outside
                                {
                                    unsigned short val = 0; // current output value
                                    int ix;
                                    for (ix=0;ix<4;ix++,lpCur+=bpp)
                                    {
                                        DWORD dwCurTexel;
                                        switch( bpp )
                                        {
                                        case 4:dwCurTexel = *(DWORD *)lpCur;
                                            break;
                                        case 2:dwCurTexel = (DWORD)(*(WORD *)lpCur);
                                            break;
                                        case 1:dwCurTexel = (DWORD)(*(BYTE *)lpCur);
                                            break;
                                        }
                                        // pack it...
                                        if (ix<blockWidth)
                                            val=(val>>4) | ( unsigned short(floor(( ( dwCurTexel & fi.dwAMask ) >> aShift ) / float( fi.dwAMask >> aShift )* 15.0f + 0.5f )) << 12 );
                                        else
                                            val>>=4;
                                    }
                                    // write it out
                                    *(unsigned short *)lpDstBuf=val;
                                }
                                else
                                    *(unsigned short *)lpDstBuf=0;
                                lpDstBuf+=2;
                            }
                        }
                        else
                        {
                            // Set to opaque
                            memset( lpDstBuf, 0xFFFF, 8 );
                            lpDstBuf += 8;
                        }
                    } 
                    break;
                case S3TC_ENCODE_ALPHA_INTERPOLATED:
                    {
                        AlphaBlock a;               // current alpha source block
                        int ix,iy;                  // inner block pixel loop variable
                        unsigned char *lpCur;       // current pixel
                        unsigned val;               // current output value

                        if( fi.dwAMask )
                        {
                            lpCur=lpSrcCur;

                            a.n=0;
                            k=0;
                            // go thru all pixels in the block and set up the AlphaBlock structure a
                            for ( iy = 0; iy < 4; iy++, lpCur += dwSrcPitch - 4 * bpp )
                                for ( ix = 0; ix < 4; ix++, lpCur += bpp)
                                    if ( ix < blockWidth && iy < blockHeight )
                                    {
                                        DWORD dwCurTexel;
                                        switch( bpp )
                                        {
                                        case 4:dwCurTexel = *(DWORD *)lpCur;
                                            break;
                                        case 2:dwCurTexel = (DWORD)(*(WORD *)lpCur);
                                            break;
                                        case 1:dwCurTexel = (DWORD)(*(BYTE *)lpCur);
                                            break;
                                        }
                                        unsigned cur,max;

                                        cur = ( dwCurTexel & fi.dwAMask ) >> aShift;
                                        max = fi.dwAMask >> aShift;
                                        index[k++]=a.n;
                                        a.alpha[a.n++]=(cur==max)?1.f:cur/((float)max); // to ensure that 1.0 exists
                                    }
                                    else
                                        index[k++]=-1;

                            // set flags -> do we need total opaqueness and total transparecy
                            // explicitly?
                            a.need0=dwEncodeType&S3TC_ENCODE_ALPHA_NEED0;
                            a.need1=dwEncodeType&S3TC_ENCODE_ALPHA_NEED1;
                            a.protectnonzero=dwEncodeType&S3TC_ENCODE_ALPHA_PROTECTNONZERO;

                            // check to see if there are no points to be quantized...
                            if (a.n==0) {
                                // zero out endpoints (they are invalid)
                                a.endPoint[0]=a.endPoint[1]=0;
                                for (k=0;k<16;k++)
                                    _ASSERTE(index[k]==-1);
                            } else
                                // !!! ENTRY INTO S3TC QUANTIZER !!!
                                CodeAlphaBlock(&a);

                            // check if endpoints are equal, if so, default to 6 points,
                            // second endpoint invalid, so increment to indicate 6 points.
                            // (JHarding): If 2nd endpoint is 255, can't increment, so
                            //   decrement first endpoint and use second instead.
                            // force all indices to endpoint 0 (or 1).
                            if (a.endPoint[0]==a.endPoint[1]) {
                                if( a.endPoint[1] < 255 )
                                {
                                    a.endPoint[1]++;
                                    for (k=0;k<a.n;k++) {
                                        a.index[k]=0;
                                    }
                                }
                                else
                                {
                                    a.endPoint[0]--;
                                    for(k=0;k<a.n;k++) {
                                        a.index[k]=1;
                                    }
                                }
                                a.outLevel=6;
                            }

                            // need swapping?
                            if ((a.endPoint[0]>a.endPoint[1])==(a.outLevel==6))
                            {
                                int sw=a.endPoint[0];
                                a.endPoint[0]=a.endPoint[1];
                                a.endPoint[1]=sw;
                                bSwapped=1;
                            }
                            else
                                bSwapped=0;

                            // write out endpoints
                            for (k=0;k<2;k++)
                            {
                                _ASSERTE(a.endPoint[k]>=0&&a.endPoint[k]<=255);
                                *lpDstBuf++=(unsigned char)a.endPoint[k];
                            }

                            // handle indices
                            memset(lpDstBuf,0,6);
                            val=0;
                            k=0;
                            // go thru indices and pack them...
                            // note packing is done 3 bytes (24 bits) at a time
                            // which correspond to 8 texels or 2 4-texel rows at a time
                            for (iy=0;iy<4;iy++)
                            {
                                for (ix=0;ix<4;ix++,k++)
                                {
                                    val>>=3;
                                    if (index[k]>=0)
                                    {
                                        int curIndex;

                                        curIndex=a.index[index[k]];
                                        _ASSERTE(curIndex>=0&&curIndex<=7);
                                        // handle indices swapping if needed
                                        // mapping as follows if swapped: 
                                        // outLevel==8 : 0->1, 1->0, 2->7, 3->6, 4->5, 5->4, 6->3, 7->2
                                        // outLevel==6 : 0->1, 1->0, 2->5, 3->4, 4->3, 5->2, 6->6, 7->7
                                        if (bSwapped) {
                                            if (a.outLevel==8) {
                                                curIndex = (curIndex>1) ? (9-curIndex) : (curIndex==0?1:0);
                                            } else if (a.outLevel==6) {
                                                curIndex = (curIndex>5) ? curIndex : ( (curIndex>1)?(7-curIndex):(curIndex==0?1:0) );
                                            }

                                        }
                                        _ASSERTE(curIndex>=0&&curIndex<=7);
                                        // pack it...
                                        val|=curIndex<<21;
                                    }
                                }

                                // check to see if we've finished 2 texel rows...
                                // equivalent to having packed 3 bytes (24 bits)...
                                if (iy&1)
                                {
                                    // write out packed indices
                                    *(unsigned *)(lpDstBuf)|=val;
                                    // realign boundry
                                    lpDstBuf+=3;
                                    val=0;
                                }
                            }
                        }
                        else
                        {
                            *lpDstBuf++ = 0x00;
                            *lpDstBuf++ = 0xFF;
                            memset( lpDstBuf, 0xFFFF, 6 );
                            lpDstBuf += 6;
                        }
                    }
                    break;
                default:
                    _ASSERTE(0);
            }
            
            // now encode rgb stuff...
#if 0
            if (lpPal)
            {
                // palettized image
                int ix,iy;                  // inner block pixel loop variables
                unsigned char *lpCur;       // current pixel

                lpCur=lpSrcCur;
                switch(dwEncodeType&_S3TC_ENCODE_RGB_MASK)
                {
                    case S3TC_ENCODE_RGB_FULL:
                        // go thru all pixels in the block and set up the RGBBlock structure b
                        for (k=0,iy=0;iy<4;iy++,lpCur+=lpSrc->lPitch-4)
                            for (ix=0;ix<4;ix++,lpCur++)
                                if (ix<blockWidth&&iy<blockHeight)
                                {
                                    double *pChannel;
                                    PALETTEENTRY *pEntry=lpPal+*lpCur;

                                    index[k++]=b.n;
                                    pChannel=b.colorChannel[b.n++];
                                    *pChannel++=(double)pEntry->peRed/255.;
                                    *pChannel++=(double)pEntry->peGreen/255.;
                                    *pChannel++=(double)pEntry->peBlue/255.;
                                }
                                else
                                    index[k++]=-1;      // non-quantizable if outside image
                        break;
                    case S3TC_ENCODE_RGB_COLOR_KEY:
                        // go thru all pixels in the block and set up the RGBBlock structure b
                        //@@@ assumption: color key in palettized format
                        //@@@ is in XBGR8888 format
                        for (k=0,iy=0;iy<4;iy++,lpCur+=lpSrc->lPitch-4)
                            for (ix=0;ix<4;ix++,lpCur++)
                                if (ix<blockWidth&&iy<blockHeight)
                                {
                                    double *pChannel;
                                    PALETTEENTRY *pEntry=lpPal+*lpCur;
                                    // check for color key
                                    if ( ((*(unsigned *)pEntry)&0xffffff)<lpSrc->ddckCKSrcBlt.dwColorSpaceLowValue ||
                                         ((*(unsigned *)pEntry)&0xffffff)>lpSrc->ddckCKSrcBlt.dwColorSpaceHighValue )
                                    {
                                        index[k++]=b.n;
                                        pChannel=b.colorChannel[b.n++];
                                        *pChannel++=(double)pEntry->peRed/255.;
                                        *pChannel++=(double)pEntry->peGreen/255.;
                                        *pChannel++=(double)pEntry->peBlue/255.;
                                    }
                                    else
                                        index[k++]=-1;  // non-quantizable texel if colorkey
                                }
                                else
                                    index[k++]=-1;      // non-quantizable texel if outside image
                        break;
                    default:
                        _ASSERTE(0);
                }
            }
            else
#endif
            {
                // non-palettized image
                int ix,iy;                  // inner block pixel loop variables
                unsigned char *lpCur;       // current pixel

                lpCur=lpSrcCur;
                // encode RGB stuff first...
                switch(dwEncodeType&_S3TC_ENCODE_RGB_MASK)
                {
                    case S3TC_ENCODE_RGB_FULL:
                        // go thru all pixels in the block and set up the RGBBlock structure b
                        for ( k = 0, iy = 0; iy < 4; iy++, lpCur += dwSrcPitch - 4 * bpp )
                            for ( ix = 0; ix < 4; ix++, lpCur += bpp)
                                if ( ix < blockWidth && iy < blockHeight )
                                {
                                    double *pChannel;
                                    int i;

                                    index[k++]=b.n;
                                    pChannel=b.colorChannel[b.n++];

                                    DWORD dwCurTexel;
                                    switch( bpp )
                                    {
                                    case 4:dwCurTexel = *(DWORD *)lpCur;
                                        break;
                                    case 2:dwCurTexel = (DWORD)(*(WORD *)lpCur);
                                        break;
                                    case 1:dwCurTexel = (DWORD)(*(BYTE *)lpCur);
                                        break;
                                    }

                                    float fAlpha = ( bPreMultiply && fi.dwAMask ) ? ( ( dwCurTexel & fi.dwAMask ) >> aShift ) / float( fi.dwAMask >> aShift ): 1.0f;
                                    for (i=0;i<3;i++)
                                        *pChannel++ = fAlpha * 
                                                      ( ( dwCurTexel & rgbBitMask[i] ) >> rgbShift[i] ) /
                                                      ( (double)( rgbBitMask[i] >> rgbShift[i] ) );
                                } else
                                    index[k++]=-1;          // non-quantizable if outside image
                        break;
#if 0
                    case S3TC_ENCODE_RGB_COLOR_KEY:
                        // go thru all pixels in the block and set up the RGBBlock structure b
                        for (k=0,iy=0;iy<4;iy++,lpCur+=lpSrc->lPitch-4*bpp)
                            for (ix=0;ix<4;ix++,lpCur+=bpp)
                                if (ix<blockWidth&&iy<blockHeight)
                                {
                                    double *pChannel;
                                    int i;
                                    unsigned curVal=*(unsigned *)lpCur;
                                    curVal&=(rgbBitMask[0]|rgbBitMask[1]|rgbBitMask[2]);

                                    // color key testing
                                    if (curVal<lpSrc->ddckCKSrcBlt.dwColorSpaceLowValue||
                                        curVal>lpSrc->ddckCKSrcBlt.dwColorSpaceHighValue)
                                    {
                                        index[k++]=b.n;
                                        pChannel=b.colorChannel[b.n++];
                                        for (i=0;i<3;i++)
                                            *pChannel++=((curVal&rgbBitMask[i])>>rgbShift[i])/((double)(rgbBitMask[i]>>rgbShift[i]));
                                    }
                                    else
                                        index[k++]=-1;      // non-quantizable if colorkey
                                }   
                                else
                                    index[k++]=-1;          // non-quantizable if outside image
                        break;
#endif // 0
                    case S3TC_ENCODE_RGB_ALPHA_COMPARE:
                        // go thru all pixels in the block and set up the RGBBlock structure b
                        for ( k = 0, iy = 0; iy < 4; iy++, lpCur+= dwSrcPitch - 4 * bpp )
                            for ( ix = 0; ix < 4; ix++, lpCur += bpp)
                                if ( ix < blockWidth && iy < blockHeight )
                                {
                                    double *pChannel;
                                    int i;

                                    DWORD dwCurTexel;
                                    switch( bpp )
                                    {
                                    case 4:dwCurTexel = *(DWORD *)lpCur;
                                        break;
                                    case 2:dwCurTexel = (DWORD)(*(WORD *)lpCur);
                                        break;
                                    case 1:dwCurTexel = (DWORD)(*(BYTE *)lpCur);
                                        break;
                                    }

                                    // alpha compare
                                    if ( fi.dwAMask == 0 || ( dwCurTexel & fi.dwAMask ) > aRef )
                                    {
                                        index[k++]=b.n;
                                        pChannel=b.colorChannel[b.n++];
                                        for (i=0;i<3;i++)
                                            *pChannel++=((dwCurTexel&rgbBitMask[i])>>rgbShift[i])/((double)(rgbBitMask[i]>>rgbShift[i]));
                                    }
                                    else
                                        index[k++]=-1;      // non-quantizable if alpha compare
                                }
                                else
                                    index[k++]=-1;          // non-quantizable if outside image
                        break;
                    default:
                        _ASSERTE(0);
                }
            }

            _ASSERTE(k==16);

            // input quantization is set to 3 if there are non-quantizable texels
            // so a spare flag can be used to indicate such, else set to 4.
            b.inLevel=b.n<blockWidth*blockHeight?3:4;

            // check to see if there are no points to be quantized...
            if (b.n==0) {
                // zero out endpoints (they are invalid)
                for (k=0;k<2;k++)
                    b.endPoint[k][0]=b.endPoint[k][1]=b.endPoint[k][2]=0;
                for (k=0;k<16;k++)
                    _ASSERTE(index[k]==-1);
            } else
            {
                // Run the actual quantizer
                CodeRGBBlock(&b);

                _ASSERTE( IsValidCoding( DestFormat, b ) );
            }

            // retrieve endpoints
            for (k=0;k<2;k++)
            {
                _ASSERTE(b.endPoint[k][0]>=0&&b.endPoint[k][0]<=31);
                _ASSERTE(b.endPoint[k][1]>=0&&b.endPoint[k][1]<=63);
                _ASSERTE(b.endPoint[k][2]>=0&&b.endPoint[k][2]<=31);
                endPt[k]=(b.endPoint[k][0]<<11)|(b.endPoint[k][1]<<5)|b.endPoint[k][2];
            }

            // check if end-points are equal, if so, default to 3 points,
            // second endpoint invalid, so increment to indicate 3 points.
            // force all indices to endpoint 0.
            if (endPt[0]==endPt[1]) {
                endPt[1]++;
                for (k=0;k<b.n;k++) {
                    b.index[k]=0;
                }
                b.outLevel=3;
            }

            // swap needed?
            if ((endPt[0]>endPt[1])==(b.outLevel==3))
            {
                unsigned short sw=endPt[0]; endPt[0]=endPt[1]; endPt[1]=sw;
                bSwapped=1;
            }
            else
                bSwapped=0;

            // write out end-points
            for (k=0;k<2;k++,lpDstBuf+=2)
                *(unsigned short *)lpDstBuf=endPt[k];

            // go thru indices and pack them...
            for (k=15;k>=0;k--)
            {
                dwIndex<<=2;
                // check if texel is not quantizable, if so, set index to 3
                if (index[k]<0) {
                    // _ASSERTE((b.inLevel==3)&&(b.outLevel==3));  <- bad assertion, taken out 4/9/98
                    dwIndex|=3;
                } else {
                    _ASSERTE(b.index[index[k]]>=0&&b.index[index[k]]<b.outLevel);
                    // pack indices
                    dwIndex|=b.index[index[k]];
                    // if swapped, changed the index
                    if (bSwapped)
                    {
                        if (b.outLevel==4)
                            dwIndex^=1;
                        else
                            dwIndex^=((dwIndex&2)>>1)^1;
                    }
                }
            }

            // write out indices
            *(unsigned *)lpDstBuf=dwIndex;

            lpDstBuf+=4;

        }
        // Increment to next row of blocks in dest buffer
        lpDstBuf += DestPitchIncrement;
    }

    delete[] pbSrc;
    return S_OK;
}

