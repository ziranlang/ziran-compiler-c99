/* Reading real numbers gives the nearest double and float, like the host does. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void show(const char *text) {
  char *end;
  double value;
  float single;
  unsigned long long bits;
  unsigned half;
  errno = 0;
  value = strtod(text, &end);
  printf("%.24s %d %d", text, (int)(end - text), errno == ERANGE);
  single = strtof(text, NULL);
  memcpy(&bits, &value, sizeof bits);
  memcpy(&half, &single, sizeof half);
  printf(" %016llx %08x\n", bits, half);
}

int main(void) {
  static const char *const texts[] = {
      "0.1",
      "-0.1212",
      "3.14159265358979",
      " +.5x",
      "1.",
      ".",
      "-0",
      "0e99999",
      "1e5",
      "1e",
      "1e23",
      "8.5e22",
      "9007199254740993",
      "9007199254740992.99999999999999999999999",
      "9007199254740993.00000000000000000000000000000000000000001",
      "123456789012345678901234567890",
      "0.00000000000000000000000000000012345678901234567",
      "1.7976931348623157e308",
      "1.7976931348623158e308",
      "1.7976931348623159e308",
      "1e400",
      "2.2250738585072014e-308",
      "2.2250738585072011e-308",
      "4.9e-324",
      "2.4703282292062328e-324",
      "2.4703282292062327e-324",
      "1e-400",
      "1.17549436e-38",
      "3.4028235e38",
      "3.4028236e38",
      "1.4e-45",
      "7e-46",
      "16777217",
      "16777217.0000000000000000001",
      "0x1.8p1",
      "0x.1p-3",
      "0x1p-1074",
      "0x1.00000000000008p0",
      "0x1.000000000000080001p0",
      "0x1.fffffep127"};
  static char tie[1200];
  unsigned i;
  for (i = 0; i < sizeof texts / sizeof *texts; i++) {
    show(texts[i]);
  }
  /* The middle between two doubles, written with more places than any double has. */
  strcpy(tie, "1.00000000000000011102230246251565404236316680908203125");
  memset(tie + strlen(tie), '0', 900);
  show(tie);
  tie[strlen(tie) - 1] = '1';
  show(tie);
  return 0;
}
