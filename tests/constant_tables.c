#include <stdio.h>
#include <stdint.h>
#include <limits.h>
#define A2(f, x) f(x), f((x) + 1)
#define A4(f, x) A2(f, x), A2(f, (x) + 2)
#define A8(f, x) A4(f, x), A4(f, (x) + 4)
#define MIX(x) (((x) * 2654435761u) >> 7 ^ ((x) << 3))
#define SIGNED(x) ((x) - 4) * 30000 / 7
#define WRAP(x) (uint8_t)((x) * 77 - 300)
#define PICK(x) ((x) > 3 && (x) != 6 ? ~(x) : -(x))
#define WIDE(x) ((int64_t)(x) << 33) - 1
#define HALF(x) ((x) - 3) * 1

enum { THREE = 3 };

typedef struct {
  const char *name;
  int type;
  double initial;
  float small;
  short nested;
} Row;

typedef struct {
  unsigned char kind;
  int64_t big;
  float ratio;
} Mixed;

static const uint32_t mix[8] = {A8(MIX, 0)};
static const int sig[8] = {A8(SIGNED, 0)};
static const unsigned char wrap[16] = {A8(WRAP, 0), A8(WRAP, 200)};
static const short pick[8] = {A8(PICK, 0)};
static const int64_t wide[4] = {A4(WIDE, 1)};
static const float floats[6] = {0.1f, -2.5f, 3, -THREE, (float)1, 1e30f};
static const double doubles[5] = {0.1, -0.0, 1e300, 7u, (double)0.1f};
static const double big[2] = {18446744073709551615u, INT64_MIN};
static const float bigf[4] = {16777217, 9007199791611905, -16777217, 4294967295u};
static const _Bool flags[20] = {1, 0, 5,     1, 0, 0, 1, 1, 0, 1,
                                1, 0, 5 > 3, 1, 0, 0, 1, 1, 0, 1};
static const Row rows[3] = {{"one", 1, 0.5, 1.25f, -1},
                            {NULL, -2, -0.0, 3, THREE},
                            {"three", 1 << 4, 1e-9, -0.1f, -7}};
static const Mixed mixed[3] = {{200, -5, 0.3f}, {'x', INT64_MAX, -1}, {0, 1, 2.0f}};
static const double grid[2][3] = {{1, 2.5, -3}, {4e-3, 5, 6}};
static const char *const names[4] = {"a", "bc", NULL, "def"};
static int changed[6] = {1, 2, 3, 4, 5, 6};
static const int parts[4] = {7 % 4, -7 / 2, 1 << 30, INT_MIN};

int main(void) {
  for (int i = 0; i < 8; i++) {
    printf("%u %d %d\n", mix[i], sig[i], pick[i]);
  }
  for (int i = 0; i < 16; i++) {
    printf("%d ", wrap[i]);
  }
  for (int i = 0; i < 4; i++) {
    printf("%lld %d %s ", (long long)wide[i], parts[i], names[i] ? names[i] : "-");
  }
  for (int i = 0; i < 6; i++) {
    printf("%.9f ", floats[i] > 1e20f ? 1.0 : (double)floats[i]);
  }
  for (int i = 0; i < 5; i++) {
    printf("%.17f %d ", doubles[i] > 1e20 ? 1.0 : doubles[i], 1 / doubles[i] < 0);
  }
  for (int i = 0; i < 4; i++) {
    printf("%.1f ", (double)bigf[i]);
  }
  printf("%.1f %.1f\n", big[0], big[1]);
  for (int i = 0; i < 20; i++) {
    printf("%d", flags[i]);
  }
  for (int i = 0; i < 3; i++) {
    printf(" %s %d %.10f %.9f %d | %d %lld %.9f", rows[i].name ? rows[i].name : "?",
           rows[i].type, rows[i].initial, (double)rows[i].small, rows[i].nested,
           mixed[i].kind, (long long)mixed[i].big, (double)mixed[i].ratio);
  }
  changed[2] += 10;
  for (int i = 0; i < 6; i++) {
    printf(" %d %.4f", changed[i], grid[i / 3][i % 3]);
  }
  puts("");
  return 0;
}
