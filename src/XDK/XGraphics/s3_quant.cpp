// CompileFlags: /O1giy /GF /GX /Gy
/* Alpha block quantization from the XGraphics s3_quant translation unit.
   Copyright (c) 1997-8 S3 Inc. All rights reserved.
   xgraphics/dxtc/s3_quant.cpp.
   Size optimization reproduces this library object, checked against the 4134 XBE. */
// Layout: stand-in (the types, macros and prototypes of the SDK's headers, written out in the file)
extern "C" double __cdecl fabs(double);
extern "C" double __cdecl floor(double);
#define NULL 0
#define MAX_PIXEL_PER_BLOCK 16
#define MAX_ALPHA_LEVELS 8
#define ALPHA_ITERATION_LIMIT 64
#define STATIC_ARR static
#define STATIC static
#define CLIP(X, X_MIN, X_MAX) (((fabs(X_MIN - X) + X_MIN) + (X_MAX - fabs(X_MAX - X))) * 0.5)

typedef struct _AlphaBlock {
    int n;
    float alpha[16];
    int need0, need1, protectnonzero;
    int outLevel, endPoint[2], index[16];
} AlphaBlock;

extern "C" double __cdecl sqrt(double);
extern "C" int __cdecl abs(int);
#define ALL_SAME_THRESHOLD (1/256./4./2.)
#define UNCLIPPED_ITERATION_LIMIT 16
#define CLIPPED_ITERATION_LIMIT 8
#define INDEX_LOG_SIZE 16

typedef struct _RGBBlock {
    int n;
    double colorChannel[16][3];
    double weight[3];
    int inLevel;
    int outLevel;
    int endPoint[2][3];
    int index[16];
} RGBBlock;

/* Approximate the principal axis of centered colors by repeated covariance matrix squaring. */
// Address: 0x00182c97
// Status: matching
static void __stdcall getAxis(int n,double (*q)[3],double axis[3]) {
    STATIC_ARR double s[3][3];
    STATIC_ARR double t[3][3];
    STATIC double sp,f;

    int c,i,j;

    s[0][0] = s[0][1] = s[0][2] = s[1][1] = s[1][2] = s[2][2] = 0.0;

    for (i=0;i<n;i++) {
        s[0][0] += q[i][0] * q[i][0];
        s[0][1] += q[i][0] * q[i][1];
        s[0][2] += q[i][0] * q[i][2];
        s[1][1] += q[i][1] * q[i][1];
        s[1][2] += q[i][1] * q[i][2];
        s[2][2] += q[i][2] * q[i][2];
    }

    for (c = 0; c < 3; c++) {

        sp = s[0][0] + s[1][1] + s[2][2];
        f = 3.5 / sp;
        for (i = 0; i < 3; i++)
            for (j = i; j < 3; j++)
                s[i][j] *= f;

        for (j = 0; j < 4; j++) {

            t[0][0] = s[0][0] * s[0][0] + s[0][1] * s[0][1] + s[0][2] * s[0][2];
            t[0][1] = s[0][0] * s[0][1] + s[0][1] * s[1][1] + s[0][2] * s[1][2];
            t[0][2] = s[0][0] * s[0][2] + s[0][1] * s[1][2] + s[0][2] * s[2][2];
            t[1][1] = s[0][1] * s[0][1] + s[1][1] * s[1][1] + s[1][2] * s[1][2];
            t[1][2] = s[0][1] * s[0][2] + s[1][1] * s[1][2] + s[1][2] * s[2][2];
            t[2][2] = s[0][2] * s[0][2] + s[1][2] * s[1][2] + s[2][2] * s[2][2];

            s[0][0] = t[0][0] * t[0][0] + t[0][1] * t[0][1] + t[0][2] * t[0][2];
            s[0][1] = t[0][0] * t[0][1] + t[0][1] * t[1][1] + t[0][2] * t[1][2];
            s[0][2] = t[0][0] * t[0][2] + t[0][1] * t[1][2] + t[0][2] * t[2][2];
            s[1][1] = t[0][1] * t[0][1] + t[1][1] * t[1][1] + t[1][2] * t[1][2];
            s[1][2] = t[0][1] * t[0][2] + t[1][1] * t[1][2] + t[1][2] * t[2][2];
            s[2][2] = t[0][2] * t[0][2] + t[1][2] * t[1][2] + t[2][2] * t[2][2];
        }
    }

    i = s[0][0] > s[1][1] ?
        (s[0][0] > s[2][2] ? 0 : 2) : (s[1][1] > s[2][2] ? 1 : 2);

    f = 1.0 / sqrt(s[i][i]);

    for (j = 0; j < i; j++)
        axis[j] = t[j][i] * f;
    for (     ; j < 3; j++)
        axis[j] = t[i][j] * f;
}

/* Use the most distant pair of colors as an alternative axis.
   If no pair has positive distance, the original leaves both indices uninitialized. */
// Address: 0x00182fe5
// Status: matching
static void __stdcall getDiameter(int n, double (*q)[3],double axis[3]) {
    STATIC double dia,tmpDia;
    int diaInd0,diaInd1;
    int i,j;

    for (dia =0.0, i = 0; i < n; i++) {
        for (j = i; j < n; j++) {

            double c0,c1,c2;
            c0 = q[i][0] - q[j][0];
            c1 = q[i][1] - q[j][1];
            c2 = q[i][2] - q[j][2];

            tmpDia = c0*c0 + c1*c1 + c2*c2;

            if (tmpDia>dia) {
                dia = tmpDia;
                diaInd0 = i;
                diaInd1 = j;
            }
        }
    }

    dia = 1.0 / sqrt(dia);
    axis[0] = (q[diaInd0][0] - q[diaInd1][0]) * dia;
    axis[1] = (q[diaInd0][1] - q[diaInd1][1]) * dia;
    axis[2] = (q[diaInd0][2] - q[diaInd1][2]) * dia;
}

/* Sort color indices by their projection on the axis; reverse also changes the tie order. */
// Address: 0x001830c1
// Status: matching
static void __stdcall sortProjection(int n, double (*q)[3], double axis[3],
    int index [MAX_PIXEL_PER_BLOCK], int reverse) {

    STATIC_ARR double projection [MAX_PIXEL_PER_BLOCK];
    int mask [MAX_PIXEL_PER_BLOCK];
    int i, j, k;

    for (i = 0; i < n; i++) {
        projection[i] =
            q[i][0] * axis[0] + q[i][1] * axis[1] + q[i][2] * axis[2];
        mask[i] = 1;
    }

    if (reverse) {
        for (i = 0; i < n; i++) {
            for (j = 0; j < n; j++)
                if (mask[j])
                    break;
            for (k = j++; j < n; j++)  {
                if (mask[j] && projection[j] <= projection[k])
                    k = j;
            }
            mask[k] = 0;
            index[i] = k;
        }
    }
    else {
        for (i = 0; i < n; i++) {
            for (j = 0; j < n; j++)
                if (mask[j])
                    break;
            for (k = j++; j < n; j++)  {
                if (mask[j] && projection[j] < projection[k])
                    k = j;
            }
            mask[k] = 0;
            index[i] = k;
        }
    }
}

/* Compare two color orders, accepting either the same order or its reverse. */
// Address: 0x001831d0
// Status: matching
static int __stdcall sameOrder (int n,
    int index1[MAX_PIXEL_PER_BLOCK], int index2[MAX_PIXEL_PER_BLOCK]) {

    int i;

    for (i = 0; i < n; i++)
        if (index1[i] != index2[i])
            break;

    if (i < n)
        for (i = 0; i < n; i++)
            if (index1[i] != index2[n-1-i])
                break;
    return (i == n);
}

/* Search contiguous clusters in the given point order for the least-error continuous ramp.
   Endpoints may lie outside the color cube. */
// Address: 0x0018321e
// Status: matching
static double __stdcall search43Mult (int *levLim, int n, double (*q)[3], double *pMult,
    int idx [MAX_PIXEL_PER_BLOCK], double endPointOut[2][3],
    double axis[3] ) {

    STATIC_ARR double qs   [16][3];
    STATIC_ARR double mult [16];

    STATIC_ARR double kq        [3][3];
    STATIC_ARR double k2        [3];
    STATIC_ARR double sK        [3];

    STATIC double numer = 0;
    STATIC double denom = 1.;

    int lev = 0;
    int vLev;

    int i, j;
    int i0, i1, i2;
    int jk[4];

    for (i = 0; i < n; i++)
        for (j = 0; j < 3; j++) {
            qs[i][j] = q[idx[i]][j];
            mult[i] = pMult[idx[i]];
        }

    kq[0][0] = kq[0][1] = kq[0][2] = k2[0] = sK[0] = 0;
    kq[1][0] = kq[1][1] = kq[1][2] = k2[1] = sK[1] = 0;
    kq[2][0] = kq[2][1] = kq[2][2] = k2[2] = sK[2] = 0;

    for (i0 = n; ; ) {
        for (i1 = n; ; ) {
            for (i2 = n; ; ) {
                double num_ = - kq[2][0] * kq[2][0]
                    - kq[2][1] * kq[2][1]
                    - kq[2][2] * kq[2][2];

                if (numer * k2[2] >= denom * num_) {
                    numer = num_;
                    denom = k2[2];
                    jk[0] = i0;
                    jk[1] = i1;
                    jk[2] = i2;

                }
                if ((--i2 < i1) || (*levLim < 3))
                    break;
                kq[2][0] = kq[2][0] + qs[i2][0];
                kq[2][1] = kq[2][1] + qs[i2][1];
                kq[2][2] = kq[2][2] + qs[i2][2];
                k2[2]    = k2[2]    +
                    (5.  - 2. * sK[2] - mult[i2]) * mult[i2];
                sK[2]    = sK[2]    + mult[i2];
                lev = 3;
            }
            if (--i1 < i0)
                break;
            kq[2][0] = kq[1][0] = kq[1][0] + qs[i1][0];
            kq[2][1] = kq[1][1] = kq[1][1] + qs[i1][1];
            kq[2][2] = kq[1][2] = kq[1][2] + qs[i1][2];
            k2[2]    = k2[1]    = k2[1]    +
                (3.  - 2. * sK[1] - mult[i1]) * mult[i1];
            sK[2]    = sK[1]    = sK[1]    + mult[i1];
            lev = 2;
        }
        if (--i0 <1)
            break;
        kq[2][0] = kq[1][0] = kq[0][0] = kq[0][0] + qs[i0][0];
        kq[2][1] = kq[1][1] = kq[0][1] = kq[0][1] + qs[i0][1];
        kq[2][2] = kq[1][2] = kq[0][2] = kq[0][2] + qs[i0][2];
        k2[2]    = k2[1]    = k2[0]    = k2[0]    +
            (1.  - 2. * sK[0] - mult[i0]) * mult[i0];
        sK[2]    = sK[1]    = sK[0]    = sK[0]    + mult[i0];
        lev = 1;
    }

    jk[3] = n;

    vLev = (jk[0] != jk[1]) + (jk[1] != jk[2]) + (jk[2] != jk[3]);

    if (vLev == 1) {

        for (i = 2; jk[i] == jk[i+1]; i--);

        for ( ; i< 2; i++ )
            jk[i+1] = jk[i];
    }

    for (kq[2][0] = kq[2][1] = kq[2][2] = sK[2] = k2[2]= 0., lev = i = j = 0;
        j < 4; j++) {
        for (; i < jk[j]; i++) {
            sK[2] += (double) j * mult[i];
            k2[2] += (double) j * (double) j * mult[i];
            kq[2][0] += (double) j * qs[i][0];
            kq[2][1] += (double) j * qs[i][1];
            kq[2][2] += (double) j * qs[i][2];
        }
        lev += (jk[j] != n);
    }
    k2[2] -= sK[2] * sK[2];
    {
        double k0  =     - sK[2];
        double k1  = (double)lev - sK[2];
        double num_ = - kq[2][0] * kq[2][0]
            - kq[2][1] * kq[2][1]
            - kq[2][2] * kq[2][2];

        for (j = 0; j < 3; j++) {
            endPointOut[0][j] = (k0 * kq[2][j]) /k2[2];
            endPointOut[1][j] = (k1 * kq[2][j]) /k2[2];
            axis[j] = kq[2][j];
        }
        *levLim = (vLev == 1) ? 1 : lev;
        return(num_/k2[2]);
    }
}

/* Search the same cluster partitions with endpoints constrained to the supplied color range. */
// Address: 0x001836c6
// Status: matching
static double __stdcall searchClipped43Mult (int *levLim, int n, double (*q)[3], double *pMult,
    int idx [MAX_PIXEL_PER_BLOCK], double range[2][3],double endPointOut[2][3],
    double axis[3] ) {

    STATIC_ARR double qs   [16][3];
    STATIC_ARR double mult [16];

    STATIC_ARR double kq        [3][3];
    STATIC_ARR double k2        [3];
    STATIC_ARR double sK        [3];

    STATIC double numer = 0;
    STATIC double denom = 1.;

    int lev = 0;
    int vLev;

    int i, j;
    int i0, i1, i2;
    int jk[4];

    for (i = 0; i < n; i++)
        for (j = 0; j < 3; j++) {
            qs[i][j] = q[idx[i]][j];
            mult[i] = pMult[idx[i]];
        }

    kq[0][0] = kq[0][1] = kq[0][2] = k2[0] = sK[0] = 0;
    kq[1][0] = kq[1][1] = kq[1][2] = k2[1] = sK[1] = 0;
    kq[2][0] = kq[2][1] = kq[2][2] = k2[2] = sK[2] = 0;

    for (i0 = n; ; ) {
        for (i1 = n; ; ) {
            for (i2 = n; ; ) {
                double k0  =     - sK[2];
                double k1  = (double) lev - sK[2];
                double f00 = k2[2] + k0 * k0;
                double f01 = k2[2] + k0 * k1;
                double f11 = k2[2] + k1 * k1;
                double f0011 = f00 * f11;
                double den_ =
                    k2[2] * f0011 * f0011 * (double)lev * (double)lev;
                double num_ = 0;

                for (j = 0; j < 3; j++) {
                    double x0,  x1;
                    double x0m, x1m;
                    double x0M, x1M;

                    x1m = range[0][j] * k2[2];
                    x1M = range[1][j] * k2[2];

                    x0 = k0 * kq[2][j];
                    x1 = k1 * kq[2][j];

                    x0m = x1m - x0;
                    x0M = x1M - x0;

                    x1m = (x1m - x1) * f00;
                    x1M = (x1M - x1) * f00;

                    x0 = (CLIP(0., x0m, x0M)) * f01;

                    x0m *= f0011;
                    x0M *= f0011;

                    x1 = CLIP (x0, x1m, x1M);

                    x0 = x1 * f01;
                    x1 *= f11;

                    x0 = CLIP(x0, x0m, x0M);

                    x0m = x0 - x1;
                    x0M = k0 * x1 - k1 * x0;

                    num_ += k2[2] * x0m * x0m + x0M * x0M -
                        kq[2][j] * kq[2][j] * den_;
                }
                den_ *= k2[2];

                if (numer * den_ >= denom * num_) {
                    numer = num_;
                    denom = den_;
                    jk[0] = i0;
                    jk[1] = i1;
                    jk[2] = i2;

                }
                if ((--i2 < i1) || (*levLim < 3))
                    break;
                kq[2][0] = kq[2][0] + qs[i2][0];
                kq[2][1] = kq[2][1] + qs[i2][1];
                kq[2][2] = kq[2][2] + qs[i2][2];
                k2[2]    = k2[2]    +
                    (5.  - 2. * sK[2] - mult[i2]) * mult[i2];
                sK[2]    = sK[2]    + mult[i2];
                lev = 3;
            }
            if (--i1 < i0)
                break;
            kq[2][0] = kq[1][0] = kq[1][0] + qs[i1][0];
            kq[2][1] = kq[1][1] = kq[1][1] + qs[i1][1];
            kq[2][2] = kq[1][2] = kq[1][2] + qs[i1][2];
            k2[2]    = k2[1]    = k2[1]    +
                (3.  - 2. * sK[1] - mult[i1]) * mult[i1];
            sK[2]    = sK[1]    = sK[1]    + mult[i1];
            lev = 2;
        }
        if (--i0 <1)
            break;
        kq[2][0] = kq[1][0] = kq[0][0] = kq[0][0] + qs[i0][0];
        kq[2][1] = kq[1][1] = kq[0][1] = kq[0][1] + qs[i0][1];
        kq[2][2] = kq[1][2] = kq[0][2] = kq[0][2] + qs[i0][2];
        k2[2]    = k2[1]    = k2[0]    = k2[0]    +
            (1.  - 2. * sK[0] - mult[i0]) * mult[i0];
        sK[2]    = sK[1]    = sK[0]    = sK[0]    + mult[i0];
        lev = 1;
    }

    jk[3] = n;

    vLev = (jk[0] != jk[1]) + (jk[1] != jk[2]) + (jk[2] != jk[3]);

    if (vLev == 1) {

        for (i = 2; jk[i] == jk[i+1]; i-- );

        for ( ; i< 2; i++ )
            jk[i+1] = jk[i];
    }

    for (kq[2][0] = kq[2][1] = kq[2][2] = sK[2] = k2[2]= 0., lev = i = j = 0;
        j < 4; j++) {
        for (; i < jk[j]; i++) {
            sK[2] += (double) j * mult[i];
            k2[2] += (double) j * (double) j * mult[i];
            kq[2][0] += (double) j * qs[i][0];
            kq[2][1] += (double) j * qs[i][1];
            kq[2][2] += (double) j * qs[i][2];
        }
        lev += (jk[j] != n);
    }
    k2[2] -= sK[2] * sK[2];
    {
        double k0  =     - sK[2];
        double k1  = (double)lev - sK[2];
        double f00 = k2[2] + k0 * k0;
        double f01 = k2[2] + k0 * k1;
        double f11 = k2[2] + k1 * k1;
        double f0011 = f00 * f11;
        double den_ =
            k2[2] * f0011 * f0011 * (double)lev * (double)lev;
        double num_ = 0;

        for (j = 0; j < 3; j++) {
            double x0,  x1;
            double x0m, x1m;
            double x0M, x1M;

            x1m = range[0][j] * k2[2];
            x1M = range[1][j] * k2[2];

            x0 = k0 * kq[2][j];
            x1 = k1 * kq[2][j];

            x0m = x1m - x0;
            x0M = x1M - x0;

            x1m = (x1m - x1) * f00;
            x1M = (x1M - x1) * f00;

            x0 = (CLIP(0., x0m, x0M)) * f01;

            x0m *= f0011;
            x0M *= f0011;

            x1 = CLIP (x0, x1m, x1M);

            x0 = x1 * f01;
            x1 *= f11;

            x0 = CLIP(x0, x0m, x0M);

            x0m = x0 - x1;
            x0M = k0 * x1 - k1 * x0;

            num_ += k2[2] * x0m * x0m + x0M * x0M -
                kq[2][j] * kq[2][j] * den_;

            endPointOut[0][j] = (x0 / f0011 + k0 * kq[2][j]) /k2[2];
            endPointOut[1][j] = (x1 / f0011 + k1 * kq[2][j]) /k2[2];
            axis[j] = kq[2][j];
        }
        *levLim = (vLev == 1) ? 1 : lev;
        den_ *= k2[2];
        return(num_/den_);
    }
}

/* Round a continuous ramp to RGB565 endpoints, choosing indices by weighted error. */
// Address: 0x00183e10
// Status: matching
static double __stdcall roundMult (int nColors, int n, double (*q)[3], double *pMult,
    double w[3], double endPointIn[2][3], int endPointOut[2][3],
    int index [MAX_PIXEL_PER_BLOCK]) {

    STATIC_ARR double  ramp[3][4][4] ;

    STATIC_ARR double  rampVal[3][4][4*MAX_PIXEL_PER_BLOCK];

    STATIC double m;
    STATIC double cf;

    static const int bitNum[3] = {5,6,5};

    int     iRamp[3][4][4] ;

    int i,j,k;
    int i0;
    int c;

    int    lSB;

    for (i = 0; i < 3; i++) {
        lSB = (1 << (8 - bitNum[i]));

        for (j = 0; j < 2; j++) {
            if (w[i] != 0)
                cf = endPointIn[j][i] / w[i] * 255.;
            else
            cf = 0.;
            c = (int)floor (cf);

            c = c < 0 ? 0 : ( c < 256 ? c : (256 - lSB));

            c &= (256 - lSB);

            if ((double)(c + (c >> bitNum[i])) >  cf)
                c = (c - lSB) < 0 ? c : (c - lSB);

            iRamp [i][0][j]  =  iRamp [i][1+j][j] = c + (c >> bitNum[i]);

            c = (c  + lSB) < 256 ? (c  + lSB) : c;

            iRamp [i][2-j][j] =  iRamp [i][3][j] = c + (c >> bitNum[i]);

        }
    }

    if (nColors == 3) {

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 4; j++) {
                double *p;

                iRamp [i][j][2] = (iRamp [i][j][0] +     iRamp [i][j][1]) / 2;
                for (k = 0; k < 3; k++) {
                    ramp[i][j][k] = (double)iRamp[i][j][k] * w[i] / 255.;
                }

                for (p = rampVal[i][j], k = 0; k < n; k++) {
                    *p++ = pMult[k] *
                        (q[k][i] - ramp[i][j][0]) * (q[k][i] - ramp[i][j][0]);
                    *p++ = pMult[k] *
                        (q[k][i] - ramp[i][j][1]) * (q[k][i] - ramp[i][j][1]);
                    *p++ = pMult[k] *
                        (q[k][i] - ramp[i][j][2]) * (q[k][i] - ramp[i][j][2]);
                }
            }
        }
    } else if (nColors == 4) {

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 4; j++) {
                double *p;

                iRamp [i][j][2] =
                    (2 * iRamp [i][j][0] +     iRamp [i][j][1] + 1) / 3;
                iRamp [i][j][3] =
                    (    iRamp [i][j][0] + 2 * iRamp [i][j][1] + 1) / 3;
                for (k = 0; k < 4; k++) {
                    ramp[i][j][k] = (double)iRamp[i][j][k] * w[i] / 255.;
                }

                for (p = rampVal[i][j], k = 0; k < n; k++) {
                    *p++ = pMult[k] *
                        (q[k][i] - ramp[i][j][0]) * (q[k][i] - ramp[i][j][0]);
                    *p++ = pMult[k] *
                        (q[k][i] - ramp[i][j][1]) * (q[k][i] - ramp[i][j][1]);
                    *p++ = pMult[k] *
                        (q[k][i] - ramp[i][j][2]) * (q[k][i] - ramp[i][j][2]);
                    *p++ = pMult[k] *
                        (q[k][i] - ramp[i][j][3]) * (q[k][i] - ramp[i][j][3]);
                }
            }
        }
    }

#define ACCUMULATE_MIN_POINT_ERROR(N)                                       \
                 a =  p0[4*N+0] + p1[4*N+0]     + p2[4*N+0];                \
                 b =  p0[4*N+1] + p1[4*N+1]     + p2[4*N+1];                \
                 c = a + b - fabs(a-b);                                     \
                 a =  p0[4*N+2] + p1[4*N+2]     + p2[4*N+2];                \
                 b =  p0[4*N+3] + p1[4*N+3]     + p2[4*N+3];                \
                 a = a + b - fabs(a-b);                                     \
                 d += a + c - fabs(a-c);                                    \

#define ACCUMULATE_MIN_POINT_ERROR_3(N)                                     \
                 a =  p0[3*N+0] + p1[3*N+0]     + p2[3*N+0];                \
                 b =  p0[3*N+1] + p1[3*N+1]     + p2[3*N+1];                \
                 c = a + b - fabs(a-b);                                     \
                 a =  2 * (p0[3*N+2] + p1[3*N+2]+ p2[3*N+2]);               \
                 d += a + c - fabs(a-c);                                    \

    if (nColors == 4) {

        m = 2. * (w[0] * w[0] + w[1] * w[1] + w[2]*w[2]) *
            (double)MAX_PIXEL_PER_BLOCK;

        for (i0 = -1, i = 0; i < 64; i++) {
            double a,b,c;
            double *p0 = rampVal[0][i & 0x3];
            double *p1 = rampVal[1][(i >> 2) & 0x3];
            double *p2 = rampVal[2][(i >> 4)];
            double d = 0.;
            switch (n) {
                case 16: ACCUMULATE_MIN_POINT_ERROR(15)
                case 15: ACCUMULATE_MIN_POINT_ERROR(14)
                case 14: ACCUMULATE_MIN_POINT_ERROR(13)
                case 13: ACCUMULATE_MIN_POINT_ERROR(12)
                case 12: ACCUMULATE_MIN_POINT_ERROR(11)
                case 11: ACCUMULATE_MIN_POINT_ERROR(10)
                case 10: ACCUMULATE_MIN_POINT_ERROR( 9)
                case  9: ACCUMULATE_MIN_POINT_ERROR( 8)
                case  8: ACCUMULATE_MIN_POINT_ERROR( 7)
                case  7: ACCUMULATE_MIN_POINT_ERROR( 6)
                case  6: ACCUMULATE_MIN_POINT_ERROR( 5)
                case  5: ACCUMULATE_MIN_POINT_ERROR( 4)
                case  4: ACCUMULATE_MIN_POINT_ERROR( 3)
                case  3: ACCUMULATE_MIN_POINT_ERROR( 2)
                case  2: ACCUMULATE_MIN_POINT_ERROR( 1)
                case  1: ACCUMULATE_MIN_POINT_ERROR( 0)
            }

            if (d < m) {
                m = d;
                i0 = i;
            }
        }
    } else if (nColors == 3) {

        m = 2. * (w[0] * w[0] + w[1] * w[1] + w[2]*w[2]) *
            (double)MAX_PIXEL_PER_BLOCK;

        for (i0 = -1, i = 0; i < 64; i++) {
            double a,b,c;
            double *p0 = rampVal[0][i & 0x3];
            double *p1 = rampVal[1][(i >> 2) & 0x3];
            double *p2 = rampVal[2][(i >> 4)];
            double d = 0.;
            switch (n) {
                case 16: ACCUMULATE_MIN_POINT_ERROR_3(15)
                case 15: ACCUMULATE_MIN_POINT_ERROR_3(14)
                case 14: ACCUMULATE_MIN_POINT_ERROR_3(13)
                case 13: ACCUMULATE_MIN_POINT_ERROR_3(12)
                case 12: ACCUMULATE_MIN_POINT_ERROR_3(11)
                case 11: ACCUMULATE_MIN_POINT_ERROR_3(10)
                case 10: ACCUMULATE_MIN_POINT_ERROR_3( 9)
                case  9: ACCUMULATE_MIN_POINT_ERROR_3( 8)
                case  8: ACCUMULATE_MIN_POINT_ERROR_3( 7)
                case  7: ACCUMULATE_MIN_POINT_ERROR_3( 6)
                case  6: ACCUMULATE_MIN_POINT_ERROR_3( 5)
                case  5: ACCUMULATE_MIN_POINT_ERROR_3( 4)
                case  4: ACCUMULATE_MIN_POINT_ERROR_3( 3)
                case  3: ACCUMULATE_MIN_POINT_ERROR_3( 2)
                case  2: ACCUMULATE_MIN_POINT_ERROR_3( 1)
                case  1: ACCUMULATE_MIN_POINT_ERROR_3( 0)
            }

            if (d < m) {
                m = d;
                i0 = i;
            }
        }
    }
#undef ACCUMULATE_MIN_POINT_ERROR_4
#undef ACCUMULATE_MIN_POINT_ERROR_3
    {
        int j0;
        double *p0 = ramp[0][i0 & 0x3];
        double *p1 = ramp[1][(i0 >> 2) & 0x3];
        double *p2 = ramp[2][(i0 >> 4)];
        double a,b, d;

        for (i = 0; i < 3; i++) {
            for (j = 0; j < 2; j++)

                endPointOut[j][i] =
                    iRamp[i][(i0 >> (i << 1)) & 0x3][j] >> (8 - bitNum[i]);
        }

        d = 0;
        for (i = 0; i < n; i++) {
            b = 2. * (w[0] * w[0] + w[1] * w[1] + w[2]*w[2]);

            for (j0 = -1,j = 0; j < nColors; j++) {
                a = ((q[i][0] - p0[j]) * (q[i][0] - p0[j]) +
                    (q[i][1] - p1[j]) * (q[i][1] - p1[j]) +
                    (q[i][2] - p2[j]) * (q[i][2] - p2[j])) *  pMult[i];
                if (a < b) {
                    b = a;
                    j0 = j;
                }
            }

            d += b;

            index[i] = j0;
        }
        return(d);
    }

}

/* For nearly identical colors, find the closest representable endpoint or interpolated color using a lazily initialized grid. */
// Address: 0x0018509a
// Status: matching
static double __stdcall allSame(int *nColors, int n, double (*q)[3], double weight[3],
    int endPointOut[2][3], int index [MAX_PIXEL_PER_BLOCK]) {

    STATIC_ARR double colorError[3];

    static struct gridPoint_ {
        unsigned char valid;
        unsigned char point[2];
    } grid[256][3][3];

    static int initFlag = 0;
    static int size[3] = {5,6,5};

    static int intCoeff[3][4] =
    {{1, 0, 0, 1},{1, 1, 0, 2},{1, 2, 1, 3}};

    int channelValue[3][3];

    int i,j,k,l,m;

    if (! initFlag ) {
        int p,p0,p1;

        initFlag = 1;

        for (l = 0; l < 3; l++) {
            for (i = (1 << size[l]) - 1; i >=0; i--) {

                for (j = (1 << size[l]) - 1; j >= 0 ; j--) {

                    p0 = (i << (8-size[l])) | (i >> (2 * size[l] - 8));
                    p1 = (j << (8-size[l])) | (j >> (2 * size[l] - 8));
                    for(k=0; k < 3; k++) {

                        p = (intCoeff[k][0] * p0 +intCoeff[k][1] * p1 +
                            intCoeff[k][2]) /intCoeff[k][3];

                        if (! grid[p][l][k].valid ||
                        abs(grid[p][l][k].point[1] -
                        grid[p][l][k].point[0]) > abs(p1-p0)) {

                            grid[p][l][k].valid  = 1;
                            grid[p][l][k].point[0] =
                                (unsigned char) (i << (8-size[l]));
                            grid[p][l][k].point[1] =
                                (unsigned char) (j << (8-size[l]));
                        }
                    }
                }
            }
        }
    }

    for (j = 0; j < *nColors - 1; j++) {
        int delta;
        int cTopBot[2];
        STATIC_ARR double error[2];

        colorError[j] = 0;

        for (i = 0; i < 3; i++) {

            int c = (int)floor (q[0][i] * 255. / weight[i] + 0.5);

            c = c < 0 ? 0 : ( c < 256 ? c : 255);

            for (delta = 1, l = 0; l < 2; l++, delta = -delta) {

                if (! grid[k = c][i][j].valid ||
                (q[0][i] * 255. / weight[i] - (double) c) * (double) delta > 0 ) {
                    k = c + delta;
                    k = k < 0 ? 0 : (k < 256 ? k : 255);

                    for ( ;!grid[k][i][j].valid; k += delta);

                }

                for (error[l] = 0, m = 0; m < n; m++) {
                    double d = (double)k  * weight[i] - q[m][i] *255.;
                    error[l] += d*d;
                }
                cTopBot[l] = k;
            }

            if (error[0] < error[1]) {
                colorError[j] += error[0];
                channelValue[i][j] = cTopBot[0];
            }
            else if (error[0] > error[1]) {
                colorError[j] += error[1];
                channelValue[i][j] = cTopBot[1];
            }
            else {
                colorError[j] += error[1];

                channelValue[i][j] = (c & 1) ? cTopBot[0]:cTopBot[1];
            }

        }

    }

    if (*nColors == 4)
        j = ( (colorError[0] <= colorError[1]) ?
            ( (colorError[0] <= colorError[2]) ? 0 : 2) :
        ( (colorError[1] <= colorError[2]) ? 1 : 2) );
    else if (*nColors == 3)
    j = ( (colorError[0] <= colorError[1]) ? 0: 1 );

    for (i = 0; i < 3; i++)
        for (k = 0; k < 2; k++)

            endPointOut[k][i] =
                grid[channelValue[i][j]][i][j].point[k] >> (8-size[i]);

            for (i = 0; i < n; i++)
                index[i] = j + 1;

    if (j != 0)
        *nColors = j + 2;

    return(colorError[j]);
}

/* Try mappings of the continuous ramp to three- and four-color ramps and select
   the least-error rounded result. The final word of mapNumber lies in the
   zero-filled tail of the XBE data section. */
// Address: 0x001854c4
// Status: matching
static double __stdcall mapAndRoundMult(int *nColors, bool bForce4, int levelLimit, int n, double (*q)[3], double *pMult,
    double weight[3], double endPointIn[2][3], int endPointOut[2][3],
    int index [MAX_PIXEL_PER_BLOCK]) {

    static int  mapNumber[2][3] =
    {{2, 0, 0}, {6, 2, 0}} ;

    static double mapCoeff[2][2][6][2][2] =

    {

        {

            {
                {{  2. , -1. }, {  0. , 1. }},
                {{  1. ,  0. }, { -1. , 2. }}
            }

        },

        {

            {
                {{  1. ,  0. }, {  0. , 1. }},
                {{  1. ,  0. }, { -2. , 3. }},
                {{  3. , -2. }, {  0. , 1. }},
                {{  2. , -1. }, { -1. , 2. }},
                {{  1.5, -0.5}, {  0. , 1. }},
                {{  1. ,  0. }, { -0.5, 1.5}},

            },

            {
                {{  1.5, -0.5}, {  0. , 1. }},
                {{  1. ,  0. }, { -0.5, 1.5}},
            }
        }
    };

    STATIC_ARR double colorInVar[2][3];
    STATIC_ARR double e[2];
    int endPointOutVar[2][2][3];
    int outLevVar[2];
    int indexVar[2][MAX_PIXEL_PER_BLOCK];

    int i, j, k, l;
    int m;

    m = 0;

    outLevVar[m] = ( ( *nColors == 4 || bForce4 ) ? 1 : 0 );

    e[m] = roundMult (outLevVar[m] + 3, n, q, pMult, weight, endPointIn, endPointOutVar[m],
        indexVar[m]);

    m = 1 - m;

    levelLimit -= 2;
    *nColors  -= 2;

    for (i = bForce4 ? 1 : 0; i < levelLimit; i++) {
        for (j = 0; j < mapNumber[i][*nColors]; j++) {

            for (k = 0; k < 2; k ++) {
                for (l = 0; l < 3; l ++) {

                    colorInVar[k][l] =
                        mapCoeff[i][*nColors][j][k][0] * endPointIn[0][l] +
                        mapCoeff[i][*nColors][j][k][1] * endPointIn[1][l];

                }
            }
            outLevVar[m] = i;
            e[m] = roundMult (i + 3, n, q, pMult, weight, colorInVar, endPointOutVar[m], indexVar[m]);

            if (e[m] < e[1 - m])
                m = 1 - m;
        }
    }
    m = 1 - m;
    for (i = 0; i < n; i++)
        index[i] = indexVar[m][i];
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            endPointOut[i][j] = endPointOutVar[m][i][j];
    *nColors = outLevVar[m] + 3;
    return(e[m]);
}

/* Center and deduplicate colors, fit and optionally clip a continuous ramp, then round it and restore the original point indices. */
// Address: 0x0018566a
// Status: matching
void __stdcall CodeRGBBlock(RGBBlock *block) {
    STATIC_ARR double q[MAX_PIXEL_PER_BLOCK][3];

    STATIC_ARR double qC[MAX_PIXEL_PER_BLOCK][3];

    STATIC_ARR double gC[3];

    STATIC_ARR double qNoRep[MAX_PIXEL_PER_BLOCK][3];

    STATIC_ARR double qCNoRep[MAX_PIXEL_PER_BLOCK][3];

    STATIC_ARR double pMult[MAX_PIXEL_PER_BLOCK];

    STATIC_ARR double weight[3];

    STATIC_ARR double range[2][3];

    STATIC_ARR double axis[3];

    STATIC_ARR double e[2];
    STATIC_ARR double endPointOut[2][2][3];
    STATIC double nRec;

    int indexMult[MAX_PIXEL_PER_BLOCK];

    int outIndexMult [MAX_PIXEL_PER_BLOCK];

    int index[INDEX_LOG_SIZE][MAX_PIXEL_PER_BLOCK];
    int indexStore[2][MAX_PIXEL_PER_BLOCK];

    int levelLimit[2];

    int i, j, n, l;

    int nNoRep;

    int indexLogEnd;
    int indexLogFull;
    int sameIndex;

    int m;
    int count;
    int allsame = 1;
    int clipFlag = 0;

    if (block == NULL)
        return;
    n = block->n;

    if (n == 0)
        return;

    nRec = 1/ (double) n;

    for (j = 0; j < 3; j++)
        weight[j] = (block->weight[j]<0)?0.:block->weight[j];

    for (j = 0; j < 3; j++) {
        for (gC[j] = 0., i = 0; i < n; i++) {
            allsame &=
                fabs(block->colorChannel[i][j] - block->colorChannel[0][j]) <
                ALL_SAME_THRESHOLD;
            gC[j] += (q[i][j] =  block->colorChannel[i][j] * weight[j]);
        }
    }

    if (allsame) {

        levelLimit[0] = block->inLevel;
        allSame(levelLimit, n, q, weight, block->endPoint, block->index );
        block->outLevel = levelLimit[0];
        return;
    }

    for (j = 0; j < 3; j++) {
        for (gC[j] /= (double) n, i = 0; i < n; i++)
            qC[i][j] = q[i][j] - gC[j];
        range[0][j] = - gC[j];
        range[1][j] = weight[j] - gC[j];
    }

    for (nNoRep = i = 0; i < n; i++) {
        for (j = 0; j < nNoRep; j ++) {
            if (qNoRep[j][0] == q[i][0] && qNoRep[j][1] == q[i][1] &&
                qNoRep[j][2] == q[i][2])
                break;
        }
        if (j == nNoRep) {
            qNoRep[j][0] = q[i][0];
            qNoRep[j][1] = q[i][1];
            qNoRep[j][2] = q[i][2];
            qCNoRep[j][0] = qC[i][0];
            qCNoRep[j][1] = qC[i][1];
            qCNoRep[j][2] = qC[i][2];
            pMult[j] = 1;
            nNoRep++;
        }
        else {
            qCNoRep[j][0] += qC[i][0];
            qCNoRep[j][1] += qC[i][1];
            qCNoRep[j][2] += qC[i][2];
            pMult[j]++;
        }
        indexMult[i] = j;
    }

    for (i = 0; i < nNoRep; i++) {
        pMult[i] *= nRec;
        qCNoRep[i][0] *= nRec;
        qCNoRep[i][1] *= nRec;
        qCNoRep[i][2] *= nRec;
    }

    if (nNoRep == 2) {
        block->outLevel = 2;
        mapAndRoundMult(&(block->outLevel), block->inLevel == 4, block->inLevel,  nNoRep, qNoRep,
            pMult, weight, qNoRep, block->endPoint, outIndexMult);

        for (i = 0; i < n ; i++)
            block->index[i] = outIndexMult[indexMult[i]];
        return;
    }

    indexLogFull = indexLogEnd = 0;
    getAxis(n, qC, axis);
    sortProjection(nNoRep, qNoRep, axis, index[0], 0);

    for (i = 0; i < 2; i++) {
        count = UNCLIPPED_ITERATION_LIMIT;

        do {

            levelLimit[i] =  block->inLevel - 1;

            if (i - 1 + count != UNCLIPPED_ITERATION_LIMIT) {
                e[i] = search43Mult (levelLimit + i, nNoRep, qCNoRep, pMult,
                    index[indexLogEnd], endPointOut[i], axis);

                m = i;
            }
            else {

                getDiameter(nNoRep, qNoRep, axis);
            }

            indexLogEnd = (indexLogEnd + 1) % INDEX_LOG_SIZE;
            indexLogFull |= (indexLogEnd == 0);

            for (l =0; l < 2; l++) {
                sortProjection(nNoRep, qNoRep, axis, index [indexLogEnd],l );

                for (j = indexLogEnd - 1; j >= 0; j--) {

                    if ((sameIndex =
                        sameOrder(nNoRep, index[j], index[indexLogEnd])))
                        break;
                }

                if (!sameIndex && indexLogFull)
                    for (j = indexLogEnd + 1; j < INDEX_LOG_SIZE; j++) {
                        if ((sameIndex =
                            sameOrder(nNoRep, index[j], index[indexLogEnd])))
                            break;
                    }
                if (!sameIndex || count == 0)
                    break;
            }
        }
        while (count-- != 0 && ! sameIndex);

        for (j = 0; j < nNoRep; j++)
            indexStore[i][j] = index[indexLogEnd][j];
    }

    if (m == 1)
        m = (e[0] < e[1] ? 0 : 1);

    for (clipFlag =0, i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            clipFlag = clipFlag || (endPointOut[m][i][j] < range[0][j]) ||
                (endPointOut[m][i][j] > range[1][j]);

    if (clipFlag) {

        for (i = 0; i < nNoRep; i++)
            index[0][i] = indexStore[m][i];

        count = CLIPPED_ITERATION_LIMIT;
        indexLogFull = indexLogEnd = 0;

        do {

            levelLimit[m] =  block->inLevel - 1;
            e[m] = searchClipped43Mult (levelLimit + m, nNoRep, qCNoRep, pMult,
                index[indexLogEnd],
                range, endPointOut[m], axis);

            indexLogEnd = (indexLogEnd + 1) % INDEX_LOG_SIZE;
            indexLogFull |= (indexLogEnd == 0);

            for (l =0; l < 2; l++) {
                sortProjection(nNoRep, qNoRep, axis, index [indexLogEnd],l );

                for (j = indexLogEnd - 1; j >= 0; j--) {

                    if ((sameIndex =
                        sameOrder(nNoRep, index[j], index[indexLogEnd])))
                        break;
                }

                if (!sameIndex && indexLogFull)
                    for (j = indexLogEnd + 1; j < INDEX_LOG_SIZE; j++) {
                        if ((sameIndex =
                            sameOrder(nNoRep, index[j], index[indexLogEnd])))
                            break;
                    }
                if (!sameIndex)
                    break;
            }

        }
        while (count-- != 0 && ! sameIndex);

    }

    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            endPointOut[1-m][i][j] = endPointOut[m][i][j] + gC[j];

    block->outLevel = levelLimit[m]+1;

    mapAndRoundMult(&(block->outLevel), block->inLevel == 4, block->inLevel,  nNoRep, qNoRep,
        pMult, weight, endPointOut[1-m], block->endPoint, outIndexMult);

    for (i = 0; i < n ; i++)
        block->index[i] = outIndexMult[indexMult[i]];

}


/* Find endpoints by iteratively clustering centered alpha values and testing
   moves between adjacent clusters, then round the ramp to eight-bit values.
   The original repeatedly initializes index[0], leaving other entries read
   before initialization in the first clustering pass. */
// Address: 0x00185ddd
// Status: matching
static double __stdcall quantizeAlpha(int level, int n,
    double alpha[MAX_PIXEL_PER_BLOCK], int endPointOut[2],
    int index[MAX_PIXEL_PER_BLOCK]) {

    STATIC_ARR double binBoundary[MAX_ALPHA_LEVELS -1];

    STATIC_ARR double alphaCentered[MAX_PIXEL_PER_BLOCK];

    STATIC_ARR double endPoint[2];

    STATIC_ARR double endPoint_[2];

    STATIC double qS;
    STATIC double kS, kq, k2;

    STATIC double e;
    STATIC double num;
    STATIC double den;

    STATIC double nD;
    STATIC double nR;

    int cluster[MAX_ALPHA_LEVELS];

    int clusterEnd[2][MAX_ALPHA_LEVELS];

    int newAlpha[MAX_ALPHA_LEVELS];

    int i, j, k, l;
    int count = ALPHA_ITERATION_LIMIT;

    int stable;
    int nClusters;

    if (n == 0)
        return (0.);

    nD = (double) n;
    nR = 1 / nD;

    for (qS = endPoint[0] = endPoint[1] = alpha[0], index[0] = 0,
        i = 1; i < n; i++) {
        if (endPoint[0] > alpha[i])
            endPoint[0] = alpha[i];
        if (endPoint[1] < alpha[i])
            endPoint[1] = alpha[i];
        qS += alpha[i];

        index[0] = 0;
    }

    qS *= nR;
    for (i = 0; i < n; i++)
        alphaCentered[i] = alpha[i] - qS;

    endPoint[0] -= qS;
    endPoint[1] -= qS;

    do  {

        stable = 1;

        for (i = 0; i < level - 1; i++) {
            binBoundary[i] = endPoint[0] + (endPoint[1] - endPoint[0]) /
                (double)(level - 1) * (0.5 + (double) i);
            cluster[i] = 0;
        }
        cluster[level - 1] = 0;

        for (i = 0; i < n; i++) {
            for (j = 0; j < level - 1; j++)
                if (alphaCentered[i] < binBoundary[j])
                    break;
            cluster[j]++;
            stable  &= (index[i] == j);
            index[i] = j;
        }

        for (nClusters = 0, j = 0; j < level; j++)
            nClusters += (cluster[j] != 0);

        if (nClusters == 1)
            break;

        kq = kS = k2 =0.;
        for(i = 0; i < n; i ++) {
            kq += alphaCentered[i] * (double)index[i];
            kS += (double)index[i];
            k2 += (double)index[i] * (double)index[i];
        }
        kS *= nR;
        k2 -= nD * kS * kS;

        {
            double k0  =    - kS;
            double k1  = (double) level - 1. - kS;
            double f00 = k2 + nD * k0 * k0;
            double f01 = k2 + nD * k0 * k1;
            double f11 = k2 + nD * k1 * k1;
            double f0011 = f00 * f11;
            double den_ =
                k2 * f0011 * f0011 *
                (double)(level - 1.) * (double)(level -1.);
            double num_ = 0;

            {
                double x0,  x1;
                double x0m, x1m;
                double x0M, x1M;

                x1m = - qS * k2;
                x1M = (1. - qS) * k2;

                x0 = k0 * kq;
                x1 = k1 * kq;

                x0m = x1m - x0;
                x0M = x1M - x0;

                x1m = (x1m - x1) * f00;
                x1M = (x1M - x1) * f00;

                x0 = (CLIP(0., x0m, x0M)) * f01;

                x0m *= f0011;
                x0M *= f0011;

                x1 = CLIP (x0, x1m, x1M);

                x0 = x1 * f01;
                x1 *= f11;

                x0 = CLIP(x0, x0m, x0M);

                x0m = x0 - x1;
                x0M = k0 * x1 - k1 * x0;

                num = k2 * x0m * x0m + nD * x0M * x0M -
                    kq * kq * den_;
                den = den_ * k2;

                endPoint_[0] = endPoint[0];
                endPoint_[1] = endPoint[1];

                endPoint[0] = (x0 / f0011 + k0 * kq) / k2;
                endPoint[1] = (x1 / f0011 + k1 * kq) / k2;
            }
        }
        if (count-- == 0)
            break;

        if (stable) {

            for (j = 0; j < level; j++)
                clusterEnd[0][j] = -1;

            for (i = 0; i < n; i++) {

                j = index[i];

                if (clusterEnd[0][j] == -1)
                    clusterEnd[0][j] = clusterEnd[1][j] = i;
                else {
                    if (alphaCentered[clusterEnd[0][j]] > alphaCentered[i])
                        clusterEnd[0][j]  = i;
                    if (alphaCentered[clusterEnd[1][j]] < alphaCentered[i])
                        clusterEnd[1][j]  = i;
                }
            }

            for (l = 0; l < 2; l++) {
                double f = (l == 0 ? 1. : -1);
                double kST = kS + f * nR;
                double  k2T_0 = k2 + 1. - f * 2. * kS - nR;
                for (j = l; j < level - 1 + l; j++) {

                    if (cluster[j] != 0 && (cluster[j] > 1 || nClusters > 2)) {
                        double kqT = kq + f * alphaCentered[clusterEnd[1-l][j]];
                        double k2T = k2T_0 + f * 2. * (double) j;

                        double k0  =    - kST;
                        double k1  = (double) level - 1.- kST;
                        double f00 = k2T + nD * k0 * k0;
                        double f01 = k2T + nD * k0 * k1;
                        double f11 = k2T + nD * k1 * k1;
                        double f0011 = f00 * f11;
                        double den_ =
                            k2T * f0011 * f0011 *
                            (double)(level - 1.) * (double)(level -1.);
                        double num_;

                        double x0,  x1;
                        double x0m, x1m;
                        double x0M, x1M;

                        x1m = - qS * k2T;
                        x1M = (1. - qS) * k2T;

                        x0 = k0 * kqT;
                        x1 = k1 * kqT;

                        x0m = x1m - x0;
                        x0M = x1M - x0;

                        x1m = (x1m - x1) * f00;
                        x1M = (x1M - x1) * f00;

                        x0 = (CLIP(0., x0m, x0M)) * f01;

                        x0m *= f0011;
                        x0M *= f0011;

                        x1 = CLIP (x0, x1m, x1M);

                        x0 = x1 * f01;
                        x1 *= f11;

                        x0 = CLIP(x0, x0m, x0M);

                        x0m = x0 - x1;
                        x0M = k0 * x1 - k1 * x0;

                        num_ = k2T * x0m * x0m + nD * x0M * x0M -
                            kqT * kqT * den_;
                        den_ = den_ * k2T;

                        if (num * den_  > num_ * den ) {
                            endPoint[0] = (x0 / f0011 + k0 * kqT) / k2T;
                            endPoint[1] = (x1 / f0011 + k1 * kqT) / k2T;
                            num = num_;
                            den = den_;
                            stable = 0;
                            break;
                        }
                    }
                }
                if (!stable)
                    break;
            }
        }

    } while (! stable);

    for (i = 0; i < 2; i++) {
        newAlpha [i] = (int)floor((endPoint[i]  + qS) * 255. + 0.5);
        newAlpha[i] = (newAlpha[i] < 0 ? 0 : (newAlpha[i] > 255 ? 255 : newAlpha[i]));
    }

    for (i = 2; i < level; i++)
        newAlpha[i] = ((level - i) * newAlpha[0] +  (i - 1) * newAlpha[1] +
            (level - 2) / 2) / (level - 1);

    endPointOut[0] = newAlpha [0];
    endPointOut[1] = newAlpha [1];

    for (e = 0., i = 0; i < n; i++) {
        for (k = 0, j = 1; j < level; j++)
            if (fabs((double)newAlpha[j] - alpha[i] * 255.) <
                fabs((double)newAlpha[k] - alpha[i] * 255.))
                k = j;
        index[i] = k;
        e += ((double)newAlpha[k] - alpha[i] * 255.) * ((double)newAlpha[k] - alpha[i] * 255.);
    }
    return (e);
}

/* Compare five ramps with different treatments of exact zero and one, then
   restore the selected indices to the original block order. An empty filtered
   set leaves its endpoint outputs uninitialized, as in the original. */
// Address: 0x001865ee
// Status: matching
void __stdcall CodeAlphaBlock(AlphaBlock *b) {

    STATIC_ARR double  e    [5];

    STATIC_ARR double alphaFiltered[5][MAX_PIXEL_PER_BLOCK];

    int     newLevel        [5] = {8,6,6,6,6};
    int     index       [5][MAX_PIXEL_PER_BLOCK];
    int     nFiltered       [5];
    int     endPointOut     [5][2];

    int     zeroMask        [5] = {0,0,1,0,1};
    int     oneMask     [5] = {0,0,0,1,1};
    int     mask[5];

    int     enforceZero;
    int     enforceOne;

    int i, j, k;

    for (i = 0; i < 5; i++)
        nFiltered[i] = 0;

    for (i = 0; i < b->n; i++) {
        alphaFiltered[0][nFiltered[0]] = b->alpha[i];
        nFiltered[0] += 1;
        alphaFiltered[1][nFiltered[1]] = b->alpha[i];
        nFiltered[1] += 1;
        if (b->alpha[i] != 0.) {
            alphaFiltered[2][nFiltered[2]] = b->alpha[i];
            nFiltered[2] += 1;
        }
        if (b->alpha[i] != 1.) {
            alphaFiltered[3][nFiltered[3]] = b->alpha[i];
            nFiltered[3] += 1;
        }
        if (b->alpha[i] != 0. && b->alpha[i] != 1.) {
            alphaFiltered[4][nFiltered[4]] = b->alpha[i];
            nFiltered[4] += 1;
        }
    }
    enforceZero = (b->need0 && nFiltered[0] != nFiltered[2]);
    enforceOne  = (b->need1 && nFiltered[0] != nFiltered[3]);

    mask[0] = 1;
    mask[1] = 1;
    mask[2] = (nFiltered[2] != nFiltered[1]);
    mask[3] = (nFiltered[3] != nFiltered[1]);
    mask[4] = (nFiltered[4] != nFiltered[1]);

    for (i = 0; i < 5; i++) {
        if (mask[i]) {
            e[i] = quantizeAlpha (newLevel[i], nFiltered[i], alphaFiltered[i],
                endPointOut[i], index [i]);

            mask[i] = 1;
            if (enforceZero && ! zeroMask[i])
                mask[i] &= (endPointOut[i][0] == 0 || endPointOut[i][1] == 0);
            if (enforceOne  && ! oneMask[i])
                mask[i] &= (endPointOut[i][0] == 255 || endPointOut[i][1] == 255);

            if (mask[i] && b->protectnonzero) {
                for (j = 0; j < nFiltered[i]; j++) {
                    if (alphaFiltered[i][j] != 0.0 &&
                        index[i][j] <= 1 &&
                        endPointOut[i][index[i][j]] == 0) {
                        if (!enforceZero || zeroMask[i]) {
                            if (endPointOut[i][0] == 0)
                                endPointOut[i][0] = 1;
                            else if (endPointOut[i][1] == 0)
                                endPointOut[i][1] = 1;
                        } else {
                            mask[i] = 0;
                        }
                        break;
                    }
                }
            }
        }
    }

    for (i = 0; i < 5; i++)
        if (mask[i])
            break;

    for (k = i++ ; i < 5; i++)
        if (mask[i] && e[i] < e[k])
            k = i;

    b->outLevel     = newLevel[k];
    b->endPoint[0]  = endPointOut[k][0];
    b->endPoint[1]  = endPointOut[k][1];
    for (i = j = 0; i < b->n; i++) {
        if (b->alpha[i] == 0. && zeroMask[k])
            b->index[i] = 6;
        else if (b->alpha[i] == 1. && oneMask[k])
            b->index[i] = 7;
        else
            b->index[i] = index[k][j++];
    }
}
