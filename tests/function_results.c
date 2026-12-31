/* Functions that return functions or rows of an array and use their own parameters. */
#include <stdio.h>

typedef int (*Step)(int);

static int add_one(int value) {
  return value + 1;
}

static int twice(int value) {
  return value * 2;
}

/* The names in the last brackets belong to the function that it returns. */
static int (*pick(int which, int value))(int value) {
  return which + value > 2 ? twice : add_one;
}

static int (*const *choose(Step *steps, int at))(int) {
  return steps + at;
}

static int (*nothing_given(void))(int which) {
  int which = 1;
  return which ? twice : add_one;
}

static int (*row(int (*rows)[3], int at))[3] {
  return rows + at;
}

static int apply(int (*step)(int at), int at) {
  return step(at);
}

/* Two levels: a function that gives a function that gives a function. */
static int (*(*later(int first))(int which, int value))(int) {
  return first ? pick : 0;
}

int (*declared(int, int which))(int);

int (*declared(int value, int which))(int) {
  return pick(which, value);
}

int main(void) {
  Step steps[] = {add_one, twice};
  int rows[2][3] = {{1, 2, 3}, {4, 5, 6}};
  printf("%d %d\n", pick(1, 1)(20), pick(2, 1)(20));
  printf("%d %d\n", (*choose(steps, 0))(7), (*choose(steps, 1))(7));
  printf("%d %d\n", nothing_given()(9), (*row(rows, 1))[2]);
  printf("%d %d\n", apply(pick(0, 9), 4), later(1)(0, 0)(4));
  printf("%d %d\n", declared(5, 5)(3), declared(0, 0)(3));
  return 0;
}
