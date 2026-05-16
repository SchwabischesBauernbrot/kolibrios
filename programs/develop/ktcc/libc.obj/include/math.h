/* Copyright (C) 1999 DJ Delorie, see COPYING.DJ for details */
/* Copyright (C) 1998 DJ Delorie, see COPYING.DJ for details */
/* Copyright (C) 1995 DJ Delorie, see COPYING.DJ for details */
#ifndef _MATH_H_
#define _MATH_H_

#include <stddef.h>

double DLLAPI(acos, double _x);
double DLLAPI(asin, double _x);
double DLLAPI(atan, double _x);
double DLLAPI(atan2, double _y, double _x);
double DLLAPI(ceil,double _x);
double DLLAPI(cos,double _x);
double DLLAPI(cosh,double _x);
double DLLAPI(exp,double _x);
double DLLAPI(fabs,double _x);
double DLLAPI(floor,double _x);
double DLLAPI(fmod,double _x, double _y);
double DLLAPI(frexp,double _x, int* _pexp);
double DLLAPI(ldexp,double _x, int _exp);
double DLLAPI(log,double _y);
double DLLAPI(log2,double _x);
double DLLAPI(log10,double _x);
double DLLAPI(modf,double _x, double* _pint);
double DLLAPI(pow,double _x, double _y);
double DLLAPI(round,double _x);
double DLLAPI(sin,double _x);
double DLLAPI(sinh,double _x);
double DLLAPI(sqrt,double _x);
double DLLAPI(tan,double _x);
double DLLAPI(tanh,double _x);
double DLLAPI(acosh,double);
double DLLAPI(asinh,double);
double DLLAPI(atanh,double);
double DLLAPI(hypot,double, double);
long double DLLAPI(modfl, long double _x, long double* _pint);
double DLLAPI(pow10, double _x);
double DLLAPI(pow2,double _x);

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
