/* Shared by strto* and wcsto*. The portable C locale accepts ASCII digits. */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <float.h>

#ifndef ZIRAN_C99_REAL_PARTS
#define ZIRAN_C99_REAL_PARTS

/* Decimal to binary with one rounding. Short decimals are one exact operation. Any
 * other is a quotient of two whole numbers, whose bits are taken one by one. */
enum { __REAL_WORDS = 128 };

typedef struct {
  unsigned value[__REAL_WORDS], scale[__REAL_WORDS];
  int count, scales;
} __real_parts;

static inline void __words_scale(unsigned *words, int *count, unsigned factor,
                                 unsigned add) {
  unsigned long long carry = add;
  for (int i = 0; i < *count; i++) {
    carry += (unsigned long long)words[i] * factor;
    words[i] = (unsigned)carry;
    carry >>= 32;
  }
  if (carry && *count < __REAL_WORDS) {
    words[(*count)++] = (unsigned)carry;
  }
}

static inline void __words_shift(unsigned *words, int *count, int bits) {
  int whole = bits / 32, rest = bits % 32;
  if (*count + whole >= __REAL_WORDS) {
    return;
  }
  for (int i = *count; i-- > 0;) {
    words[i + whole] = words[i];
  }
  for (int i = 0; i < whole; i++) {
    words[i] = 0;
  }
  *count += whole;
  if (rest) {
    __words_scale(words, count, 1u << rest, 0);
  }
}

static inline int __words_bits(const unsigned *words, int count) {
  int bits = (count - 1) * 32;
  for (unsigned top = words[count - 1]; top; top >>= 1) {
    bits++;
  }
  return bits;
}

/* Takes B from A if A is not smaller, and says whether it did. */
static inline int __words_take(unsigned *a, int *count, const unsigned *b, int other) {
  if (*count < other) {
    return 0;
  }
  if (*count == other) {
    int i = other - 1;
    while (i && a[i] == b[i]) {
      i--;
    }
    if (a[i] < b[i]) {
      return 0;
    }
  }
  long long carry = 0;
  for (int i = 0; i < *count; i++) {
    carry += (long long)a[i] - (i < other ? b[i] : 0);
    a[i] = (unsigned)carry;
    carry = carry < 0 ? -1 : 0;
  }
  while (*count && !a[*count - 1]) {
    --*count;
  }
  return 1;
}

static inline void __real_start(__real_parts *parts, unsigned long long mantissa) {
  parts->value[0] = (unsigned)mantissa;
  parts->value[1] = (unsigned)(mantissa >> 32);
  parts->count = parts->value[1] ? 2 : 1;
  parts->scale[0] = 1;
  parts->scales = 1;
}

/* A mantissa and a power of ten that are both exact need one rounding. A float gets a
 * second one, which is wrong only in the middle between two floats. */
static inline int __decimal_exact(unsigned long long mantissa, int exponent, int bits,
                                  double *value) {
  if (mantissa >> 53 || exponent > 22 || exponent < -22) {
    return 0;
  }
  double x = (double)mantissa, scale = 1, power = 10;
  for (int n = exponent < 0 ? -exponent : exponent; n; n >>= 1) {
    if (n & 1) {
      scale *= power;
    }
    power *= power;
  }
  x = exponent < 0 ? x / scale : x * scale;
  if (bits < 53) {
    double near = (float)x, far = near + 2 * (x - near);
    if (x < FLT_MIN || x > FLT_MAX / 2 || (near != x && (float)far == far)) {
      return 0;
    }
    x = near;
  }
  *value = x;
  return 1;
}

static inline double __real_round(__real_parts *parts, int exponent, int binary,
                                  int more, int bits) {
  /* The places of the value before its point decide early about far too large and far
   * too small ones, which would not fit the words. */
  int lowest = bits == 53 ? -1074 : -149, highest = bits == 53 ? 1024 : 128,
      length = __words_bits(parts->value, parts->count), at = binary ? exponent : 0;
  double decimal = length * 0.30103 + exponent;
  if (binary ? length + exponent > highest + 1 : decimal > 311) {
    errno = ERANGE;
    return 1.0 / 0.0;
  }
  if (binary ? length + exponent < lowest - 1 : decimal < -326) {
    errno = ERANGE;
    return 0;
  }
  for (int n = binary ? 0 : exponent < 0 ? -exponent : exponent; n > 0; n -= 9) {
    unsigned factor = 1;
    for (int i = 0; i < 9 && i < n; i++) {
      factor *= 10;
    }
    if (exponent < 0) {
      __words_scale(parts->scale, &parts->scales, factor, 0);
    } else {
      __words_scale(parts->value, &parts->count, factor, 0);
    }
  }
  /* Bring the quotient between a half and one, times two to the power AT. */
  int shift = __words_bits(parts->value, parts->count) -
              __words_bits(parts->scale, parts->scales) + 1;
  at += shift;
  if (shift > 0) {
    __words_shift(parts->scale, &parts->scales, shift);
  } else {
    __words_shift(parts->value, &parts->count, -shift);
  }
  unsigned long long taken = 0;
  __words_shift(parts->value, &parts->count, 1);
  if (__words_take(parts->value, &parts->count, parts->scale, parts->scales)) {
    taken = 1;
  } else {
    at--;
    __words_shift(parts->value, &parts->count, 1);
    taken = __words_take(parts->value, &parts->count, parts->scale, parts->scales);
  }
  int places = at - lowest < bits ? at - lowest : bits;
  if (places < 0) {
    errno = ERANGE;
    return 0;
  }
  for (int i = 0; i < places; i++) {
    __words_shift(parts->value, &parts->count, 1);
    taken = taken << 1 | (unsigned)__words_take(parts->value, &parts->count,
                                                parts->scale, parts->scales);
  }
  unsigned long long mantissa = taken >> 1;
  if ((taken & 1) && (more || parts->count || (mantissa & 1))) {
    mantissa++;
  }
  double value = (double)mantissa;
  int power = at - places;
  for (; power >= 32 && value <= DBL_MAX; power -= 32) {
    value *= 4294967296.0;
  }
  for (; power <= -32; power += 32) {
    value /= 4294967296.0;
  }
  for (; power > 0; power--) {
    value *= 2;
  }
  for (; power < 0; power++) {
    value /= 2;
  }
  if (value > (bits == 53 ? DBL_MAX : FLT_MAX)) {
    value = 1.0 / 0.0;
  }
  if (value > DBL_MAX || value < (bits == 53 ? DBL_MIN : FLT_MIN)) {
    errno = ERANGE;
  }
  return value;
}
#endif

static inline int __convert(_digit)(int c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'z') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'Z') {
    return c - 'A' + 10;
  }
  return 36;
}

static inline unsigned long __convert(_integer)(const __unit *text, __unit **end,
                                                int base, int unsign) {
  const __unit *p = text;
  if (end) {
    *end = (__unit *)text;
  }
  if (base < 0 || base == 1 || base > 36) {
    return 0;
  }
  while (isspace(*p)) {
    p++;
  }
  int negative = *p == '-';
  if (negative || *p == '+') {
    p++;
  }
  if ((!base || base == 16) && *p == '0' && (p[1] == 'x' || p[1] == 'X') &&
      __convert(_digit)(p[2]) < 16) {
    base = 16;
    p += 2;
  }
  if (!base) {
    base = *p == '0' ? 8 : 10;
  }
  unsigned long limit = unsign ? ULONG_MAX : (unsigned long)LONG_MAX + negative;
  unsigned long cutoff = limit / base, remainder = limit % base, n = 0;
  int overflow = 0;
  while (__convert(_digit)(*p) < base) {
    unsigned digit = __convert(_digit)(*p++);
    if (n > cutoff || (n == cutoff && digit > remainder)) {
      overflow = 1;
    } else {
      n = n * base + digit;
    }
    if (end) {
      *end = (__unit *)p;
    }
  }
  if (overflow) {
    errno = ERANGE;
    return unsign || !negative ? limit : (unsigned long)LONG_MIN;
  }
  return negative ? 0UL - n : n;
}

static inline long __convert(tol)(const __unit *s, __unit **end, int base) {
  return (long)__convert(_integer)(s, end, base, 0);
}

static inline unsigned long __convert(toul)(const __unit *s, __unit **end, int base) {
  return __convert(_integer)(s, end, base, 1);
}

static inline long long __convert(toll)(const __unit *s, __unit **end, int base) {
  return __convert(tol)(s, end, base);
}

static inline unsigned long long __convert(toull)(const __unit *s, __unit **end,
                                                  int base) {
  return __convert(toul)(s, end, base);
}

static inline int __convert(_match)(const __unit *s, const char *word) {
  while (*word) {
    if (tolower(*s++) != *word++) {
      return 0;
    }
  }
  return 1;
}

/* The digits of a real number: MANTISSA has the first ones, and scaled by a power of
 * BASE they give the value. MORE says that other digits than 0 come after those. */
static inline double __convert(_real)(const __unit *text, __unit **end, int bits) {
  const __unit *p = text;
  if (end) {
    *end = (__unit *)text;
  }
  while (isspace(*p)) {
    p++;
  }
  int negative = *p == '-';
  if (negative || *p == '+') {
    p++;
  }
  if (__convert(_match)(p, "inf")) {
    p += __convert(_match)(p + 3, "inity") ? 8 : 3;
    if (end) {
      *end = (__unit *)p;
    }
    return negative ? -1.0 / 0.0 : 1.0 / 0.0;
  }
  if (__convert(_match)(p, "nan")) {
    p += 3;
    if (*p == '(') {
      const __unit *q = p + 1;
      while (isalnum(*q) || *q == '_') {
        q++;
      }
      if (*q == ')') {
        p = q + 1;
      }
    }
    if (end) {
      *end = (__unit *)p;
    }
    return 0.0 / 0.0;
  }
  int hex =
      p[0] == '0' && (p[1] == 'x' || p[1] == 'X') &&
      (__convert(_digit)(p[2]) < 16 || (p[2] == '.' && __convert(_digit)(p[3]) < 16));
  if (hex) {
    p += 2;
  }
  int base = hex ? 16 : 10, exponent = 0, point = 0, digits = 0, kept = 0, more = 0;
  unsigned long long mantissa = 0;
  const __unit *first = p;
  for (;; p++) {
    if (!point && *p == '.') {
      point = 1;
      continue;
    }
    int digit = __convert(_digit)(*p);
    if (digit >= base) {
      break;
    }
    digits++;
    if (!kept && !digit) {
      first = p + 1;
      exponent -= point;
    } else if (kept < (hex ? 15 : 18)) {
      mantissa = mantissa * base + digit;
      exponent -= point;
      kept++;
    } else {
      more |= digit;
      exponent += !point;
    }
  }
  if (!digits) {
    return 0;
  }
  if (hex) {
    exponent *= 4;
  }
  if (tolower(*p) == (hex ? 'p' : 'e')) {
    const __unit *q = p + 1;
    int minus = *q == '-';
    if (minus || *q == '+') {
      q++;
    }
    if (isdigit(*q)) {
      int n = 0;
      while (isdigit(*q)) {
        if (n < 1000000) {
          n = n * 10 + (*q - '0');
        }
        q++;
      }
      exponent += minus ? -n : n;
      p = q;
    }
  }
  if (end) {
    *end = (__unit *)p;
  }
  if (!mantissa) {
    return negative ? -0.0 : 0;
  }
  double value = 0;
  if (!hex && !more && __decimal_exact(mantissa, exponent, bits, &value)) {
    return negative ? -value : value;
  }
  __real_parts parts;
  __real_start(&parts, mantissa);
  if (more && !hex) {
    /* No double needs more digits than this to tell which one is next to it. */
    int used = 0;
    parts.count = more = 0;
    for (const __unit *q = first;; q++) {
      int digit = __convert(_digit)(*q);
      if (digit >= 10) {
        if (*q != '.') {
          break;
        }
      } else if (used < 800) {
        __words_scale(parts.value, &parts.count, 10, digit);
        used++;
      } else {
        more |= digit;
      }
    }
    exponent -= used - kept;
  }
  value = __real_round(&parts, exponent, hex, more != 0, bits);
  return negative ? -value : value;
}

static inline double __convert(tod)(const __unit *s, __unit **end) {
  return __convert(_real)(s, end, 53);
}

static inline float __convert(tof)(const __unit *s, __unit **end) {
  return (float)__convert(_real)(s, end, 24);
}

static inline long double __convert(told)(const __unit *s, __unit **end) {
  return __convert(tod)(s, end);
}

#ifdef _GNU_SOURCE
#define __integer_locale(type, op)                                                     \
  static inline type __convert(op##_l)(const __unit *s, __unit **end, int base,        \
                                       locale_t loc) {                                 \
    return __convert(op)(s, end, base);                                                \
  }
__integer_locale(long, tol) __integer_locale(unsigned long, toul)
    __integer_locale(long long, toll) __integer_locale(unsigned long long, toull)
#undef __integer_locale

#define __real_locale(type, op)                                                        \
  static inline type __convert(op##_l)(const __unit *s, __unit **end, locale_t loc) {  \
    return __convert(op)(s, end);                                                      \
  }
        __real_locale(float, tof) __real_locale(double, tod)
            __real_locale(long double, told)
#undef __real_locale
#endif

#undef __convert
#undef __unit
