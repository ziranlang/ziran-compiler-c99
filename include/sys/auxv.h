#ifndef ZIRAN_C99_SYS_AUXV_H
#define ZIRAN_C99_SYS_AUXV_H
#include <errno.h>
#include <signal.h>
#include <unistd.h>

#define AT_PAGESZ 6
#define AT_MINSIGSTKSZ 51

/* Report the guest's page and signal frame requirements. Host addresses and
 * hardware capabilities do not describe this image. */
static inline unsigned long getauxval(unsigned long type) {
  switch (type) {
  case AT_PAGESZ:
    return getpagesize();
  case AT_MINSIGSTKSZ:
    return MINSIGSTKSZ;
  default:
    errno = ENOENT;
    return 0;
  }
}
#endif
