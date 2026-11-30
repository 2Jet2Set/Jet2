/* Big-endian field reads in the CRI ADX library (ADX headers are big-endian).
   VC7 /O2 compiles a 16 bit read in two shapes, chosen by the type of the bytes
   (docs/compiler.md):

   CRI_BE16(p)   two unsigned bytes, (p[0] << 8) | p[1]. The pair is
                 recognised: xor r,r; mov rh,[p]; mov rl,[p+1].
   CRI_BE16S(p)  the same read from signed bytes with the low one masked, as a
                 big-endian short is read from a char buffer. The masked byte is
                 a byte load only after the pair has been looked for:
                 movzx r16,[p+1]; mov rh,[p], at any offset. */
#ifndef CRI_BE_H
#define CRI_BE_H

#define CRI_BE16(p) ((Uint16)((p)[1] | ((p)[0] << 8)))
#define CRI_BE16S(p) ((Uint16)((((Sint8 *)(p))[0] << 8) | (((Sint8 *)(p))[1] & 0xff)))
#define CRI_BE32(p) ((Uint32)(((p)[0] << 24) | ((p)[1] << 16) | ((p)[2] << 8) | (p)[3]))

#endif
