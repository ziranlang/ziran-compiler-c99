#include <assert.h>
#include <pthread.h>
#include <stdio.h>

static _Thread_local int counter = 7;
static _Thread_local unsigned char bytes[2] = {11, 12};
static pthread_key_t key;
static int cleaned;

static void destroy(void *ptr) {
  assert(ptr == &counter && counter == 8 && bytes[0] == 13);
  ++cleaned;
}

static void *work(void *parent) {
  assert(parent != &counter && counter == 7);
  assert(bytes[0] == 11 && bytes[1] == 12);
  counter++;
  bytes[0] = 13;
  assert(!pthread_setspecific(key, &counter));
  return NULL;
}

int main(void) {
  assert(!pthread_key_create(&key, destroy));
  counter = 23;
  bytes[0] = 14;
  for (int i = 0; i < 3; i++) {
    pthread_t t;
    assert(!pthread_create(&t, NULL, work, &counter));
    assert(!pthread_join(t, NULL));
    assert(counter == 23 && bytes[0] == 14 && cleaned == i + 1);
  }
  assert(!pthread_key_delete(key));
  puts("thread objects ok");
}
