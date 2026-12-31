#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t handled;

static void observe(int number) {
  handled = number;
}

int main(void) {
  struct sigaction action = {0};
  sigset_t blocked, pending, current;
  action.sa_handler = observe;
  if (sigemptyset(&blocked) || sigaddset(&blocked, SIGUSR1) ||
      sigaction(SIGUSR1, &action, NULL) || sigprocmask(SIG_BLOCK, &blocked, NULL) ||
      raise(SIGUSR1)) {
    return 1;
  }
  pid_t parent = getpid();
  alarm(60);
  pid_t child = fork();
  if (child < 0) {
    perror("fork");
    return 2;
  }
  if (child == 0) {
    if (getpid() == parent || getppid() != parent || alarm(0) || sigpending(&pending) ||
        sigismember(&pending, SIGUSR1) || sigprocmask(SIG_BLOCK, NULL, &current) ||
        !sigismember(&current, SIGUSR1)) {
      _Exit(3);
    }
    if (sigprocmask(SIG_UNBLOCK, &blocked, NULL) || raise(SIGUSR1) ||
        handled != SIGUSR1) {
      _Exit(4);
    }
    _Exit(37);
  }
  int status = 0;
  if (waitpid(child, &status, 0) != child || !WIFEXITED(status) ||
      WEXITSTATUS(status) != 37) {
    printf("child status %d\n", status);
    return 5;
  }
  if (handled || !alarm(0) || sigpending(&pending) || !sigismember(&pending, SIGUSR1) ||
      sigprocmask(SIG_UNBLOCK, &blocked, NULL) || handled != SIGUSR1) {
    return 6;
  }
  if (waitpid(child, &status, WNOHANG) != -1 || errno != ECHILD) {
    return 7;
  }
  puts("fork identity, private state, signals, timers and reaping passed");
  return 0;
}
