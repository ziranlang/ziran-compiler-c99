/* Check signed comparisons and unsigned distances, including unaligned loads. */
#ifdef __ZIRAN_SSE2__
#include <ziran_sse2.h>
#else
#include <emmintrin.h>
#endif
#include <stdio.h>

int main(void) {
  unsigned char data[273];
  for (int i = 0; i < 273; i++) {
    data[i] = (unsigned char)(i * 79);
  }
  unsigned total = 0;
  for (int i = 0; i < 256; i++) {
    __m128i x = _mm_loadu_si128((const __m128i *)(data + i));
    __m128i y = _mm_loadu_si128((const __m128i *)(data + i + 1));
    __m128i lt = _mm_cmplt_epi8(x, _mm_set1_epi8(-64));
    __m128i eq =
        _mm_cmpeq_epi8(_mm_and_si128(y, _mm_set1_epi8(-16)), _mm_set1_epi8(-16));
    __m128i bytes = _mm_add_epi8(x, _mm_sub_epi8(lt, eq));
    __m128i sums = _mm_sad_epu8(bytes, y);
    total += _mm_cvtsi128_si32(_mm_add_epi64(sums, _mm_shuffle_epi32(sums, 0xee)));
    total += _mm_movemask_epi8(_mm_or_si128(lt, eq));
    total += _mm_cvtsi128_si32(_mm_sad_epu8(x, _mm_setzero_si128()));
  }
  printf("%u\n", total);
  return 0;
}
