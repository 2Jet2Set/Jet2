/* JSRF Decompilation: XDK/CRT/math.h
The part of the CRT's math.h that the math error handling uses: the record handed to _matherr. */

#ifndef _INC_MATH
#define _INC_MATH

struct _exception {
    int type;       /* exception type - see below */
    char *name;     /* name of function where error occured */
    double arg1;    /* first argument to function */
    double arg2;    /* second argument (if any) to function */
    double retval;  /* value to be returned by function */
};

int __cdecl _matherr(struct _exception *);

#endif
