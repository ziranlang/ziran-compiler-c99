/* Arrays whose rows have a length that only the running program knows. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void product(int n, int m, double c[n][m], const double a[n][n],
             double b[restrict n][m]);
double trace(int n, double a[*][*]);

void product(int n, int m, double c[n][m], const double a[n][n],
             double b[restrict n][m]) {
  for (int i = 0; i < n; i++) {
    for (int k = 0; k < n; k++) {
      for (int j = 0; j < m; j++) {
        c[i][j] += a[i][k] * b[k][j];
      }
    }
  }
}

double trace(int n, double a[n][n]) {
  double sum = 0;
  for (int i = 0; i < n; i++) {
    sum += a[i][i];
  }
  return sum;
}

static int calls;

static int next(int n) {
  calls++;
  return n;
}

/* A length is calculated once, also if what it comes from changes. */
static long keeps(int n, int a[static n][n + 1]) {
  long sum = sizeof a[0];
  n = 100;
  sum = sum * 1000 + (long)(&a[2][1] - &a[0][0]);
  int(*row)[next(n / 20)] = malloc(4 * sizeof *row);
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 5; j++) {
      row[i][j] = i * 10 + j;
    }
  }
  int(*last)[5] = row + 3;
  sum = sum * 1000 + (*last)[4] + (last - row);
  row++;
  row += 2;
  sum = sum * 1000 + row[-1][2] + (*row)[1];
  sum += (--row)[0][0];
  free(row - 2);
  return sum;
}

/* The operand of sizeof is evaluated if its type has a variable length, and only then.
 */
static long sizes(int n, int a[n][n + 1]) {
  int i = 0, fixed[3][4] = {{0}};
  long sum = (long)sizeof a[i++];
  sum = sum * 1000 + (long)sizeof *(calls++, a + i++) + (long)sizeof(a[i++][0]);
  return sum * 100 + (long)sizeof fixed[i++] + (long)sizeof a[i][n] + i;
}

static long cube(int x, int y, int z, short a[x][y][z]) {
  unsigned long sum = 0;
  for (int i = 0; i < x; i++) {
    for (int j = 0; j < y; j++) {
      for (int k = 0; k < z; k++) {
        sum = sum * 7 + (unsigned long)a[i][j][k];
      }
    }
  }
  return (long)(sum + sizeof a[0] + sizeof(short[x][y][z]));
}

static long locals(int n) {
  long total = 0;
  for (int k = 1; k < n; k++) {
    typedef int Row[k + 1];
    Row table[n], *end = table + n;
    int fixed[3][k];
    for (int i = 0; i < n; i++) {
      for (int j = 0; j <= k; j++) {
        table[i][j] = i * j + k;
      }
    }
    memset(fixed, 0, sizeof fixed);
    fixed[2][k - 1] = 5;
    total += (end - table) * 100 + end[-1][k] + ((int *)fixed)[3 * k - 1];
    total += (long)(sizeof table + sizeof(Row) + sizeof fixed);
    if (k % 3 == 0) {
      continue;
    }
    total += ((int(*)[k + 1]) & table[0][0])[1][k];
  }
  return total;
}

static int width(int n, ...) {
  va_list list;
  va_start(list, n);
  int *cells = va_arg(list, int *);
  va_end(list);
  return ((int(*)[n])cells)[1][1];
}

int main(void) {
  enum { N = 4, M = 3 };

  double a[N][N], b[N][M], c[N][M];
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      a[i][j] = i + 2 * j;
      if (j < M) {
        b[i][j] = i - j;
        c[i][j] = 1;
      }
    }
  }
  product(N, M, c, a, b);
  for (int i = 0; i < N; i++) {
    printf("%g %g %g\n", c[i][0], c[i][1], c[i][2]);
  }
  printf("%g\n", trace(N, a));
  int grid[6][7];
  for (int i = 0; i < 42; i++) {
    grid[i / 7][i % 7] = i;
  }
  printf("%ld", keeps(6, grid));
  printf(" %d\n", calls);
  printf("%ld", sizes(6, grid));
  printf(" %d\n", calls);
  short small[2][3][4];
  for (int i = 0; i < 24; i++) {
    small[i / 12][i / 4 % 3][i % 4] = (short)(i * 5 % 11);
  }
  printf("%ld\n", cube(2, 3, 4, small));
  printf("%ld\n", locals(12));
  printf("%d\n", width(5, &grid[0][0]));
  int n = 3;
  int size = (int)sizeof(int[next(n)][n]);
  printf("%d %d\n", size, calls);
  return 0;
}
