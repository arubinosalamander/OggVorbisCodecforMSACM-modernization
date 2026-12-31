#ifndef OVCM_COUPLE_HYPOT_IMPL_H
#define OVCM_COUPLE_HYPOT_IMPL_H

#ifdef _WIN32
#include <float.h>
/* Preserve legacy float rounding except when the float sum loses range. */
static __inline double couple_hypot(float a, float b){
  float s = a*a + b*b;
  if (s >= FLT_MIN && s <= FLT_MAX)
    return sqrt(s);
  return sqrt((double)a*a + (double)b*b);
}
#else
#  define couple_hypot(a,b) hypot((double)(a),(double)(b))
#endif

#endif
