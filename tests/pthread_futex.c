#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <time.h>

static unsigned word;

static void *producer(void *arg) {
  __atomic_store_n(&word, 1, __ATOMIC_RELEASE);
  long woken = syscall(SYS_futex, &word, 129, 1);
  assert(woken == 0 || woken == 1);
  return arg;
}

int main(void) {
  struct timespec now = {0, 0};
  assert(syscall(SYS_futex, &word, 137, 0, &now, NULL, ~0u) == -1);
  assert(errno == ETIMEDOUT);
  assert(syscall(SYS_futex, &word, 128, 1, NULL) == -1 && errno == EAGAIN);
  assert(syscall(SYS_futex, &word, 137, 0, NULL, NULL, 0) == -1 && errno == EINVAL);
  pthread_t thread;
  assert(!pthread_create(&thread, NULL, producer, NULL));
  while (!__atomic_load_n(&word, __ATOMIC_ACQUIRE)) {
    long rc = syscall(SYS_futex, &word, 137, 0, NULL, NULL, ~0u);
    assert(!rc || errno == EAGAIN || errno == EINTR);
  }
  assert(!pthread_join(thread, NULL));
  assert(syscall(SYS_futex, &word, 129, 1) == 0);
  puts("futex ok");
}
