#include <stdio.h>

int main(void) {
  for (int i = 0; i < 3; i++) {
    __builtin_ia32_pause();
  }
  puts("resumed");
  return 0;
}
