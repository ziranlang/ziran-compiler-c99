#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/random.h>
#include <sys/syscall.h>
#include <unistd.h>

int main(void) {
  unsigned char bytes[34] = {0};
  void *buffer = bytes + 1;
  if (syscall(SYS_getrandom, buffer, (size_t)32, 0u) != 32 || bytes[0] || bytes[33] ||
      !memcmp(bytes + 1, bytes + 17, 16)) {
    return 1;
  }
  if (syscall(SYS_getrandom, NULL, (size_t)0, GRND_NONBLOCK) != 0) {
    return 2;
  }
  if (syscall(SYS_getrandom, NULL, (size_t)1, 0u) != -1 || errno != EFAULT) {
    return 3;
  }
  if (syscall(SYS_getrandom, buffer, (size_t)1, 0x80000000u) != -1 || errno != EINVAL) {
    return 4;
  }
  puts("getrandom ok");
  return 0;
}
