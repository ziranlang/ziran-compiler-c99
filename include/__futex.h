#ifndef ZIRAN_C99_FUTEX_H
#define ZIRAN_C99_FUTEX_H
#include <__clock_wait.h>
#include <stdint.h>

/* Cooperative tasks cannot switch between the word comparison and park.
 * Give each waiter its own key so a wake can select an exact count and mask
 * without disturbing pthread locks that happen to share the same address. */
struct __c_futex_waiter {
  const unsigned *address;
  unsigned mask;
};
struct __c_futex_waiter __c_futex_waiters[ZTASK_SLOTS];

static inline int __c_futex(unsigned *word, int op, unsigned value,
                            const struct timespec *time, unsigned mask) {
  if (!word) {
    return __c_path_error(EFAULT);
  }
  if (((uintptr_t)word & 3) || !mask) {
    return __c_path_error(EINVAL);
  }
  int cmd = op & ~(128 | 256);
  if (cmd == 1 || cmd == 10) {
    if (op & 256) {
      return __c_path_error(ENOSYS);
    }
    unsigned count = 0;
    for (int i = 0; i < ZTASK_SLOTS && count < value; ++i) {
      struct __c_futex_waiter *w = &__c_futex_waiters[i];
      if (w->address == word && (w->mask & mask) && __ztask_pool[i].waiting == w) {
        ztask_notify(w, 0);
        ++count;
      }
    }
    return count;
  }
  if (cmd != 9 && (cmd != 0 || (op & 256))) {
    return __c_path_error(ENOSYS);
  }
  if (time && (time->tv_sec < 0 || time->tv_nsec < 0 || time->tv_nsec >= 1000000000)) {
    return __c_path_error(EINVAL);
  }
  struct timespec end;
  if (!cmd && time) {
    if (clock_gettime(CLOCK_MONOTONIC, &end)) {
      return -1;
    }
    end.tv_nsec += time->tv_nsec;
    long carry = end.tv_nsec / 1000000000;
    end.tv_nsec %= 1000000000;
    if (time->tv_sec > INT64_MAX - end.tv_sec - carry) {
      time = NULL;
    } else {
      end.tv_sec += time->tv_sec + carry;
      time = &end;
    }
  }
  if (__atomic_load_n(word, __ATOMIC_RELAXED) != value) {
    return __c_path_error(EAGAIN);
  }
  struct __c_futex_waiter *w = &__c_futex_waiters[__ztask_current];
  w->address = word;
  w->mask = mask;
  int error = ztask_park(w, (op & 256) ? CLOCK_REALTIME : CLOCK_MONOTONIC, time);
  w->address = NULL;
  return error ? __c_path_error(error) : 0;
}
#endif
