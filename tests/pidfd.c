#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <stdio.h>
#include <sys/epoll.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>

#define CHECK(x)                                                                       \
  do {                                                                                 \
    if (!(x)) {                                                                        \
      printf("failed line %d errno %d\n", __LINE__, errno);                            \
      return 1;                                                                        \
    }                                                                                  \
  } while (0)

int main(void) {
  int input[2], output[2], local[2];
  CHECK(pipe2(input, O_CLOEXEC) == 0 && pipe2(output, O_CLOEXEC) == 0);
  CHECK(pipe2(local, O_CLOEXEC) == 0);
  posix_spawn_file_actions_t a;
  CHECK(!posix_spawn_file_actions_init(&a));
  CHECK(!posix_spawn_file_actions_adddup2(&a, input[0], 0));
  CHECK(!posix_spawn_file_actions_adddup2(&a, output[1], 1));
  pid_t pid;
  char *args[] = {"sh", "-c", "read x; echo ok; read y; exit 43", NULL};
  char *env[] = {NULL};
  CHECK(!posix_spawn(&pid, "/bin/sh", &a, NULL, args, env));
  CHECK(!posix_spawn_file_actions_destroy(&a));
  CHECK(!close(input[0]) && !close(output[1]));
#ifdef ZIRAN_C99_SYS_SYSCALL_H
  CHECK(syscall(SYS_pidfd_open, getpid(), 0) == -1 && errno == ECHILD);
  CHECK(syscall(99999) == -1 && errno == ENOSYS);
#endif
  CHECK(syscall(SYS_pidfd_open, pid, 1) == -1 && errno == EINVAL);
  for (int i = 0; i < 128; ++i) {
    int temporary = (int)syscall(SYS_pidfd_open, pid, 0);
    CHECK(temporary >= 0 && !close(temporary));
  }
  int fd = (int)syscall(SYS_pidfd_open, pid, 0);
  CHECK(fd >= 0 && fcntl(fd, F_GETFD) == FD_CLOEXEC);
  siginfo_t info = {0};
  info.si_pid = -1;
  CHECK(!waitid(P_PIDFD, fd, &info, WEXITED | WNOHANG) && !info.si_pid);
  CHECK(waitid(P_PID, getpid(), &info, WEXITED | WNOHANG) == -1 && errno == ECHILD);
  int queue = epoll_create1(EPOLL_CLOEXEC);
  struct epoll_event event = {0};
  event.events = EPOLLIN;
  event.data.fd = fd;
  CHECK(queue >= 0 && !epoll_ctl(queue, EPOLL_CTL_ADD, fd, &event));
  CHECK(epoll_wait(queue, &event, 1, 0) == 0);
  int alias = dup(fd);
  CHECK(alias >= 0 && !close(fd));
  struct pollfd fds[] = {{alias, POLLIN, 0},
                         {output[0], POLLIN, 0},
                         {local[0], POLLIN, 0},
                         {input[1], POLLOUT, 0}};
  CHECK(poll(fds, 4, 0) == 1 && (fds[3].revents & POLLOUT));
  CHECK(poll(fds, 3, 5) == 0);
  int timer = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
  struct itimerspec delay = {{0, 0}, {0, 5000000}};
  CHECK(timer >= 0 && !timerfd_settime(timer, 0, &delay, NULL));
  struct pollfd timed[] = {{timer, POLLIN, 0}, {alias, POLLIN, 0}};
  CHECK(poll(timed, 2, -1) == 1 && timed[0].revents == POLLIN);
  CHECK(!close(timer));
  CHECK(write(input[1], "x\n", 2) == 2);
  CHECK(poll(fds, 3, 2000) == 1 && (fds[1].revents & POLLIN));
  char buf[3];
  CHECK(read(output[0], buf, 3) == 3);
  CHECK(write(input[1], "y\n", 2) == 2);
  CHECK(epoll_wait(queue, &event, 1, 2000) == 1 && event.data.fd == fd &&
        (event.events & EPOLLIN));
  CHECK(epoll_wait(queue, &event, 1, 0) == 1);
  CHECK(poll(fds, 1, -1) == 1 && (fds[0].revents & POLLIN));
  CHECK(write(local[1], "z", 1) == 1);
  CHECK(poll(fds, 3, 0) == 3 && (fds[1].revents & POLLHUP));
  CHECK(!waitid(P_PIDFD, alias, &info, WEXITED | WNOWAIT));
  CHECK(info.si_pid == pid && info.si_uid == getuid() && info.si_signo == SIGCHLD &&
        info.si_code == CLD_EXITED && info.si_status == 43);
  CHECK(!waitid(P_PGID, 0, &info, WEXITED | WNOWAIT) && info.si_pid == pid);
  CHECK(!waitid(P_ALL, 0, &info, WEXITED) && info.si_pid == pid &&
        info.si_status == 43);
  CHECK(waitpid(pid, NULL, 0) == -1 && errno == ECHILD);
  CHECK(waitid(P_PIDFD, alias, &info, WEXITED) == -1 && errno == ECHILD);
  CHECK(poll(fds, 1, 0) == 1 && (fds[0].revents & POLLHUP));
#ifdef ZIRAN_C99_SYS_SYSCALL_H
  CHECK(syscall(SYS_pidfd_open, pid, 0) == -1 && errno == ECHILD);
#endif
  CHECK(epoll_wait(queue, &event, 1, 0) == 1 && (event.events & EPOLLHUP));
  CHECK(!close(alias));
  CHECK(epoll_wait(queue, &event, 1, 0) == 0 && !close(queue));
  CHECK(poll(fds, 1, 0) == 1 && fds[0].revents == POLLNVAL);
  CHECK(close(alias) == -1 && errno == EBADF);
  CHECK(!close(input[1]) && !close(output[0]) && !close(local[0]) && !close(local[1]));
  puts("pidfd ok");
  return 0;
}
