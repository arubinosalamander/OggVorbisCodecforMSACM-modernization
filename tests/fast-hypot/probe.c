#include <math.h>
#include <float.h>
#include "../couple_hypot_impl.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t state = 0x6f56434du;
static uint32_t next_u32(void) {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}
static float random_float(void) {
  int exponent = (int)(next_u32() % 277u) - 149;
  float mantissa = 0.5f + (float)(next_u32() & 0x00ffffffu) / 33554432.0f;
  float value = ldexpf(mantissa, exponent);
  return (next_u32() & 1u) ? value : -value;
}
static int check_pair(float a, float b, unsigned long long *normal,
                      unsigned long long *fallback) {
  float s = a*a + b*b;
  double expected;
  if (s >= FLT_MIN && s <= FLT_MAX) {
    expected = sqrt(s);
    ++*normal;
  } else {
    expected = sqrt((double)a*a + (double)b*b);
    ++*fallback;
  }
  {
    double actual = couple_hypot(a, b);
    if (memcmp(&actual, &expected, sizeof(actual)) != 0) {
      fprintf(stderr, "mismatch: a=%.9g b=%.9g s=%.9g actual=%.17g expected=%.17g\n",
              (double)a, (double)b, (double)s, actual, expected);
      return 0;
    }
  }
  return 1;
}
int main(void) {
  float values[320];
  unsigned count = 0;
  int e;
  unsigned i, j;
  unsigned long long normal = 0, fallback = 0;
  const unsigned long long random_pairs = 500000;
  values[count++] = 0.0f;
  values[count++] = FLT_MIN;
  values[count++] = -FLT_MIN;
  values[count++] = FLT_MAX;
  values[count++] = -FLT_MAX;
  values[count++] = 1.0e30f;
  values[count++] = -1.0e30f;
  values[count++] = 1.0e-30f;
  values[count++] = -1.0e-30f;
  values[count++] = sqrtf(FLT_MAX);
  values[count++] = sqrtf(FLT_MIN);
  for (e = -149; e <= 127; e += 2) {
    float v = ldexpf(1.0f, e);
    if (v != 0.0f && count + 2 < sizeof(values)/sizeof(values[0])) {
      values[count++] = v;
      values[count++] = -v;
    }
  }
  for (i = 0; i < count; ++i)
    for (j = 0; j < count; ++j)
      if (!check_pair(values[i], values[j], &normal, &fallback))
        return 1;
  for (i = 0; i < random_pairs; ++i)
    if (!check_pair(random_float(), random_float(), &normal, &fallback))
      return 1;
  printf("PASS: boundary_pairs=%u random_pairs=%llu normal_float_path=%llu double_fallback=%llu\n",
         count*count, random_pairs, normal, fallback);
  return 0;
}
