#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define CHECK(x)                                                                       \
  do {                                                                                 \
    if (!(x)) {                                                                        \
      printf("line %d errno %d\n", __LINE__, errno);                                   \
      return 1;                                                                        \
    }                                                                                  \
  } while (0)

static int exchange(int family) {
  int server = socket(family, SOCK_STREAM | SOCK_NONBLOCK, 0);
  if (family == AF_INET6 && server < 0 && errno == EAFNOSUPPORT) {
    return 0;
  }
  CHECK(server >= 0);
  struct sockaddr_storage address = {0};
  struct sockaddr *addr = (void *)&address;
  addr->sa_family = family;
  socklen_t n =
      family == AF_INET ? sizeof(struct sockaddr_in) : sizeof(struct sockaddr_in6);
#ifdef ZIRAN_C99_SYS_SOCKET_H
  CHECK(listen(server, 1) == -1 && errno == EACCES);
  CHECK(bind(server, addr, n) == -1 && errno == EACCES);
  CHECK(connect(server, addr, n) == -1 && errno == EACCES);
#endif
  if (family == AF_INET) {
    ((struct sockaddr_in *)addr)->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  } else {
    ((struct sockaddr_in6 *)addr)->sin6_addr = in6addr_loopback;
  }
  int one = 1;
  CHECK(!setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one));
  CHECK(!bind(server, addr, n) && !getsockname(server, addr, &n));
  CHECK(!listen(server, 1));
  CHECK(accept(server, NULL, NULL) == -1 && errno == EAGAIN);
  int client = socket(family, SOCK_STREAM, IPPROTO_TCP);
  CHECK(client >= 0 && !connect(client, addr, n));
  struct pollfd watch = {server, POLLIN, 0};
  CHECK(poll(&watch, 1, 1000) == 1 && (watch.revents & POLLIN));
  int peer = accept4(server, addr, &n, SOCK_CLOEXEC);
  CHECK(peer >= 0 && addr->sa_family == family && !close(server));
  int alias = dup(peer);
  CHECK(alias >= 0 && !close(peer));
  CHECK(!fcntl(alias, F_SETFL, O_NONBLOCK));
  char buf[4];
  CHECK(read(alias, buf, sizeof buf) == -1 && errno == EAGAIN);
  CHECK(write(client, "\0\377AB", 4) == 4 && !shutdown(client, SHUT_WR));
  watch.fd = alias;
  CHECK(poll(&watch, 1, 1000) == 1 && (watch.revents & POLLIN));
  CHECK(!fcntl(alias, F_SETFL, 0));
  CHECK(recv(alias, buf, 4, MSG_WAITALL) == 4 && !memcmp(buf, "\0\377AB", 4));
  CHECK(read(alias, buf, 1) == 0);
  CHECK(!close(alias) && !close(client));
  return 0;
}

int main(void) {
  CHECK(!exchange(AF_INET));
  CHECK(!exchange(AF_INET6));
  puts("tcp loopback ok");
  return 0;
}
