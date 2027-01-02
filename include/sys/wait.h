#ifndef ZIRAN_C99_SYS_WAIT_H
#define ZIRAN_C99_SYS_WAIT_H

#include <__id_types.h>
#include <signal.h>
#include <fcntl.h>
#include <__clock_wait.h>
#include <errno.h>
#include <sys/resource.h>
#include <ziran_value.h>

#define WNOHANG 1
#define WUNTRACED 2
#define WSTOPPED WUNTRACED
#define WEXITED 4
#define WCONTINUED 8
#define WNOWAIT 0x01000000

typedef enum { P_ALL, P_PID, P_PGID, P_PIDFD } idtype_t;

#define CLD_EXITED 1
#define CLD_KILLED 2
#define CLD_DUMPED 3
#define CLD_TRAPPED 4
#define CLD_STOPPED 5
#define CLD_CONTINUED 6

static inline int waitid(idtype_t type, id_t id, siginfo_t *info, int options) {
  zx_value handle = zxv_null();
  if (type == P_PIDFD) {
    struct __c_description *d = __c_get_fd((int)id);
    if (!d || !d->endpoint || d->endpoint->kind != __C_PIDFD) {
      return __c_path_error(EBADF);
    }
    handle = d->endpoint->process_handle;
  }
  for (;;) {
    int poll = __ztask_live && !(options & WNOHANG);
    zx_value reply = __c_child_call(zxv_record(
        "child", zxv_string("waitid"), "type", zxv_number(type), "id", zxv_number(id),
        "handle", handle, "options", zxv_number(options | (poll ? WNOHANG : 0))));
    if (__c_info_status(reply)) {
      return -1;
    }
    pid_t pid = (pid_t)__c_info_field(reply, 1);
    if (pid || !poll) {
      if (info) {
        memset(info, 0, sizeof *info);
        info->si_pid = pid;
        info->si_signo = pid ? SIGCHLD : 0;
        info->si_uid = (uid_t)__c_info_field(reply, 2);
        info->si_code = (int)__c_info_field(reply, 3);
        info->si_status = (int)__c_info_field(reply, 4);
      }
      return 0;
    }
    if (ztask_io_pause(NULL, NULL) < 0) {
      return -1;
    }
  }
}

/* Linux wait words carry the terminating signal in bits 0..6. Both zero
 * (exit) and 127 (stop or continuation) fall outside the signal range. */
#define WTERMSIG(status) ((status) & 0x7f)
#define WIFEXITED(status) (WTERMSIG(status) == 0)
#define WIFSIGNALED(status) ((unsigned)(WTERMSIG(status) - 1) < 126u)
#define WEXITSTATUS(status) (((status) >> 8) & 0xff)
#define WIFSTOPPED(status) (((status) & 0xff) == 0x7f)
#define WSTOPSIG(status) WEXITSTATUS(status)
#define WIFCONTINUED(status) ((status) == 0xffff)
#define WCOREDUMP(status) ((status) & 0x80)

static inline pid_t __c_wait_once(pid_t pid, int *status, int options,
                                  struct rusage *usage) {
  zx_value request = zxv_record("child", zxv_string(usage ? "wait4" : "waitpid"), "pid",
                                zxv_number(pid), "options", zxv_number(options));
  zx_value reply = zxv_call1(zxv_value_service("process"), request);
  int error = (int)zxv_as_number(zxv_get(reply, zxv_number(0)));
  if (error) {
    errno = error;
    return -1;
  }
  pid_t result = (pid_t)zxv_as_number(zxv_get(reply, zxv_number(1)));
  if (result > 0 && status) {
    *status = (int)zxv_as_number(zxv_get(reply, zxv_number(2)));
  }
  if (result > 0 && usage) {
    __c_usage_fields(zxv_get(reply, zxv_number(3)), usage);
  }
  return result;
}

static inline pid_t wait4(pid_t pid, int *status, int options, struct rusage *usage) {
  while (__ztask_live && !(options & WNOHANG)) {
    pid_t result = __c_wait_once(pid, status, options | WNOHANG, usage);
    if (result) {
      return result;
    }
    if (ztask_io_pause(NULL, NULL) < 0) {
      return -1;
    }
  }
  return __c_wait_once(pid, status, options, usage);
}

static inline pid_t waitpid(pid_t pid, int *status, int options) {
  return wait4(pid, status, options, NULL);
}

static inline pid_t wait(int *status) {
  return waitpid(-1, status, 0);
}

#endif
