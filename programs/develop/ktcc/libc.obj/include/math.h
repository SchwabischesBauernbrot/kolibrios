/* Copyright (C) 1999 DJ Delorie, see COPYING.DJ for details */
/* Copyright (C) 1998 DJ Delorie, see COPYING.DJ for details */
/* Copyright (C) 1995 DJ Delorie, see COPYING.DJ for details */
#ifndef _MATH_H_
#define _MATH_H_

#include <stddef.h>

double LIBC_DLLAPI(acos, double _x);
double LIBC_DLLAPI(asin, double _x);
double LIBC_DLLAPI(atan, double _x);
double LIBC_DLLAPI(atan2, double _y, double _x);
double LIBC_DLLAPI(ceil,double _x);
double LIBC_DLLAPI(cos,double _x);
double LIBC_DLLAPI(cosh,double _x);
double LIBC_DLLAPI(exp,double _x);
double LIBC_DLLAPI(fabs,double _x);
double LIBC_DLLAPI(floor,double _x);
double LIBC_DLLAPI(fmod,double _x, double _y);
double LIBC_DLLAPI(frexp,double _x, int* _pexp);
double LIBC_DLLAPI(ldexp,double _x, int _exp);
double LIBC_DLLAPI(log,double _y);
double LIBC_DLLAPI(log2,double _x);
double LIBC_DLLAPI(log10,double _x);
double LIBC_DLLAPI(modf,double _x, double* _pint);
double LIBC_DLLAPI(pow,double _x, double _y);
double LIBC_DLLAPI(round,double _x);
double LIBC_DLLAPI(sin,double _x);
double LIBC_DLLAPI(sinh,double _x);
double LIBC_DLLAPI(sqrt,double _x);
double LIBC_DLLAPI(tan,double _x);
double LIBC_DLLAPI(tanh,double _x);
double LIBC_DLLAPI(acosh,double);
double LIBC_DLLAPI(asinh,double);
double LIBC_DLLAPI(atanh,double);
double LIBC_DLLAPI(hypot,double, double);
long double LIBC_DLLAPI(modfl, long double _x, long double* _pint);
double LIBC_DLLAPI(pow10, double _x);
double LIBC_DLLAPI(pow2,double _x);

#define M_E        2.7182818284590452354
#define M_LOG2E    1.4426950408889634074
#define M_LOG10E   0.43429448190325182765
#define M_LN2      0.69314718055994530942
#define M_LN10     2.30258509299404568402
#define M_PI       3.14159265358979323846
#define M_PI_2     1.57079632679489661923
#define M_PI_4     0.78539816339744830962
#define M_1_PI     0.31830988618379067154
#define M_2_PI     0.63661977236758134308
#define M_2_SQRTPI 1.12837916709551257390
#define M_SQRT2    1.41421356237309504880
#define M_SQRT1_2  0.70710678118654752440
#define PI         M_PI
#define PI2        M_PI_2

struct exception {
    int type;
    const char* name;
    double arg1;
    double arg2;
    double retval;
    int err;
};

#endif /* _MATH_H_ */
