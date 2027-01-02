#ifndef ZIRAN_C99_PTHREAD_THREADS_H
#define ZIRAN_C99_PTHREAD_THREADS_H

#include <stdlib.h>
#include <string.h>

/* File-scope thread objects use their initialized static bytes as a template.
 * Keep the instance alive through pthread key destruction, then discard it
 * before the scheduler can reuse this slot. */
struct __c_tls_object {
  struct __c_tls_object *next;
  const void *initial;
  void *value;
};
struct __c_tls_object *__c_thread_objects[ZTASK_SLOTS];

static inline void *__c_thread_object(const void *initial, unsigned size,
                                      unsigned align) {
  struct __c_tls_object **head = &__c_thread_objects[__ztask_current];
  for (struct __c_tls_object *p = *head; p; p = p->next) {
    if (p->initial == initial) {
      return p->value;
    }
  }
  struct __c_tls_object *p = __c_malloc(sizeof *p + (size_t)size + align - 1);
  if (!p) {
    abort();
  }
  unsigned char *start = (unsigned char *)(p + 1);
  p->value = start + (-(uintptr_t)start & (align - 1));
  memcpy(p->value, initial, size);
  p->initial = initial;
  p->next = *head;
  *head = p;
  return p->value;
}

static inline void __c_thread_cleanup(void) {
  for (int n = 0; n < PTHREAD_DESTRUCTOR_ITERATIONS; ++n) {
    int called = 0;
    for (int i = 0; i < PTHREAD_KEYS_MAX; ++i) {
      struct __c_key_slot *k = &__c_thread_keys[i];
      void *value = k->value[__ztask_current];
      k->value[__ztask_current] = NULL;
      if (value && k->destroy) {
        k->destroy(value);
        called = 1;
      }
    }
    if (!called) {
      break;
    }
  }
  for (int i = 0; i < PTHREAD_KEYS_MAX; ++i) {
    __c_thread_keys[i].value[__ztask_current] = NULL;
  }
  __c_cleanup_top = NULL;
  while (__c_thread_objects[__ztask_current]) {
    struct __c_tls_object *p = __c_thread_objects[__ztask_current];
    __c_thread_objects[__ztask_current] = p->next;
    __c_free(p);
  }
}

static inline struct ztask_slot *__c_thread_find(pthread_t id) {
  for (int i = 1; i < ZTASK_SLOTS; ++i) {
    if (id < 0 && -__ztask_pool[i].id == id) {
      return &__ztask_pool[i];
    }
  }
  return NULL;
}

/* Keep the reservation with the slot across yields. Slot zero belongs to
 * the original execution, whose stack is already active at first create. */
pthread_attr_t __c_thread_attrs[ZTASK_SLOTS];

static inline void __c_thread_bounds(pthread_attr_t *attr, zx_value bounds) {
  pthread_attr_init(attr);
  attr->stack = (void *)(uintptr_t)zxv_as_number(zxv_get(bounds, zxv_number(0)));
  attr->size = (size_t)zxv_as_number(zxv_get(bounds, zxv_number(1)));
  attr->guard = (size_t)zxv_as_number(zxv_get(bounds, zxv_number(2)));
}

static inline int pthread_getattr_np(pthread_t thread, pthread_attr_t *attr) {
  if (!attr) {
    return EINVAL;
  }
  if (thread > 0 && thread == gettid()) {
    if (__ztask_current) {
      *attr = __c_thread_attrs[0];
    } else {
      __c_thread_bounds(attr, zxv_fiber_stack(zxv_undefined(), zxv_number(0)));
    }
    return 0;
  }
  struct ztask_slot *s = __c_thread_find(thread);
  if (!s || s->finished) {
    return ESRCH;
  }
  *attr = __c_thread_attrs[s - __ztask_pool];
  attr->detached = s->detached;
  return 0;
}

static inline int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                                 void *(*run)(void *), void *arg) {
  if (attr && (attr->stack || attr->guard != 16384 || attr->size < PTHREAD_STACK_MIN ||
               attr->inherit != PTHREAD_INHERIT_SCHED)) {
    return ENOTSUP;
  }
  int id = ztask_start(run, arg, attr && attr->detached, __c_thread_cleanup);
  if (!id) {
    return EAGAIN;
  }
  if (!__ztask_current) {
    __c_thread_bounds(&__c_thread_attrs[0],
                      zxv_fiber_stack(zxv_undefined(), zxv_number(0)));
  }
  struct ztask_slot *s = __c_thread_find(-id);
  int slot = s - __ztask_pool;
  zx_value key = zxv_number(slot);
  size_t size = attr ? attr->size : 1024 * 1024 - 32768;
  __c_thread_bounds(&__c_thread_attrs[slot],
                    zxv_fiber_stack(zxv_get(__ztask_fibers, key), zxv_number(size)));
  if (!__c_thread_attrs[slot].stack) {
    zxv_set(__ztask_fibers, key, zxv_undefined());
    s->id = 0;
    --__ztask_live;
    return EAGAIN;
  }
  *thread = -id;
  return 0;
}

static inline int pthread_join(pthread_t thread, void **result) {
  if (thread == pthread_self()) {
    return EDEADLK;
  }
  struct ztask_slot *s = __c_thread_find(thread);
  if (!s) {
    return ESRCH;
  }
  if (s->detached || s->joining) {
    return EINVAL;
  }
  s->joining = 1;
  while (!s->finished) {
    ztask_park(s, 0, NULL);
  }
  if (result) {
    *result = s->result;
  }
  s->id = 0;
  return 0;
}

static inline int pthread_detach(pthread_t thread) {
  struct ztask_slot *s = __c_thread_find(thread);
  if (!s) {
    return ESRCH;
  }
  if (s->detached || s->joining) {
    return EINVAL;
  }
  s->detached = 1;
  if (s->finished) {
    s->id = 0;
  }
  return 0;
}
#endif
