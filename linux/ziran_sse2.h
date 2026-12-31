#ifndef __ziran_sse2
#define __ziran_sse2

/* Integer intrinsics supported by Ziran on x86-64. The operation numbers are
 * the MX_ values in machine/unit.h. Do not advertise the full system headers. */
typedef long long __m128i __attribute__((vector_size(16)));
typedef long long __m128i_u __attribute__((vector_size(16), aligned(1)));

#define _mm_loadu_si128(p) (*(const __m128i_u *)(p))
#define _mm_set1_epi8(x) __builtin_ziran_vector(__m128i, 0, 0, (int)(x))
#define _mm_setzero_si128() __builtin_ziran_vector(__m128i, 2, 0)
#define _mm_cmpeq_epi8(x, y) __builtin_ziran_vector(__m128i, 3, 0, (x), (y))
#define _mm_or_si128(x, y) __builtin_ziran_vector(__m128i, 4, 0, (x), (y))
#define _mm_and_si128(x, y) __builtin_ziran_vector(__m128i, 5, 0, (x), (y))
#define _mm_add_epi64(x, y) __builtin_ziran_vector(__m128i, 8, 0, (x), (y))
#define _mm_movemask_epi8(x) __builtin_ziran_vector(int, 9, 0, (x))
#define _mm_shuffle_epi32(x, n) __builtin_ziran_vector(__m128i, 10, (n), (x))
#define _mm_add_epi8(x, y) __builtin_ziran_vector(__m128i, 32, 0, (x), (y))
#define _mm_sub_epi8(x, y) __builtin_ziran_vector(__m128i, 33, 0, (x), (y))
#define _mm_cmpgt_epi8(x, y) __builtin_ziran_vector(__m128i, 34, 0, (x), (y))
#define _mm_cmplt_epi8(x, y) _mm_cmpgt_epi8((y), (x))
#define _mm_sad_epu8(x, y) __builtin_ziran_vector(__m128i, 35, 0, (x), (y))
#define _mm_cvtsi128_si32(x) __builtin_ziran_vector(int, 36, 0, (x))

#endif
