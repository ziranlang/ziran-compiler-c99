/* Compare native and ZX in separate disposable processes. */
#define _GNU_SOURCE
#include <errno.h>
#include <grp.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static void result(int rc) {
  printf("%d %d\n", rc, rc < 0 ? errno : 0);
}

int main(void) {
  gid_t group = getgid();
  if (setuid(getuid()) || setgid(group)) {
    return 1;
  }
  result(setuid((uid_t)-1));
  result(setgid((gid_t)-1));
  result(setgroups(1, &group));
  result(getgroups(0, NULL));
  result(setgroups(0, NULL));
  result(getgroups(0, NULL));
  result(chroot("/"));
  char *args[] = {"sh", "-c",
                  "if [ -n \"$ZX_PRIVATE_FD\" ] && [ -e /proc/self/fd/$ZX_PRIVATE_FD "
                  "]; then exit 5; fi; printf '%s' \"$ZX_EXEC_TEST\"",
                  NULL};
  if (setenv("ZX_EXEC_TEST", "replaced", 1) || setenv("PATH", "/bin", 1)) {
    return 2;
  }
  if (execvp("nonexistent-zx-command", args) != -1 || errno != ENOENT) {
    return 3;
  }
  fflush(stdout);
  execvp("sh", args);
  perror("execvp");
  return 4;
}
