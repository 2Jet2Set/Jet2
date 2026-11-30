// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* _frnd. fpw32/tran/i386/frnd.c.
   Round to integer according to the current rounding mode; NaNs and
   infinities are not handled. */

// Address: 0x0017eed5
// Status: matching
double _frnd(double x) {
    double result;

    _asm {
        fld x
        frndint
        fstp result
    }
    return result;
}
