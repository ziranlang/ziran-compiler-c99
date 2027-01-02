#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

static pthread_t initial;
static void *parent_base, *worker_base;

static void *bounds(pthread_t thread, int local, size_t minimum) {
  pthread_attr_t attr;
  void *base;
  size_t size, guard;
  assert(!pthread_getattr_np(thread, &attr));
  assert(!pthread_attr_getstack(&attr, &base, &size));
  assert(!pthread_attr_getguardsize(&attr, &guard));
  assert(base && guard && size >= minimum);
  if (local) {
    assert((uintptr_t)&attr - (uintptr_t)base < size);
  }
  assert(!pthread_attr_destroy(&attr));
  return base;
}

static void *worker(void *arg) {
  assert(bounds(pthread_self(), 1, 2097152) == worker_base);
  assert(bounds(initial, 0, 1) == parent_base);
  return arg;
}

int main(void) {
  pthread_attr_t attr;
  pthread_t thread;
  initial = pthread_self();
  parent_base = bounds(initial, 1, 1);
  assert(!pthread_attr_init(&attr));
  assert(!pthread_attr_setstacksize(&attr, 2097152));
  assert(!pthread_create(&thread, &attr, worker, NULL));
  worker_base = bounds(thread, 0, 2097152);
  assert(worker_base != parent_base);
  assert(!pthread_join(thread, NULL));
  assert(pthread_getattr_np(thread, &attr) == ESRCH);
  puts("pthread stack ok");
  return 0;
}
