#ifndef ZIRAN_C99_INET_SOCKET_H
#define ZIRAN_C99_INET_SOCKET_H
#include <__host_info.h>

static inline int __c_tcp_cmd(struct __c_endpoint *e, const char *op, int arg) {
  return __c_info_status(e->process_call(zxv_record(
      "child", zxv_string(op), "handle", e->process_handle, "arg", zxv_number(arg))));
}

static inline int __c_tcp_copy(zx_value reply, void *dst, size_t cap) {
  if (__c_info_status(reply)) {
    return -1;
  }
  zx_value data = zxv_get(reply, zxv_number(1));
  size_t size = zxv_length(data);
  if (cap && size) {
    char *bytes = zxv_utf8(data);
    if (!bytes) {
      return __c_path_error(ENOMEM);
    }
    memcpy(dst, bytes, size < cap ? size : cap);
    free(bytes);
  }
  return size;
}

static inline ssize_t __c_tcp_io(struct __c_endpoint *e, void *data, size_t size,
                                 int flags, int writing) {
  if (!size) {
    return 0;
  }
  if (!data) {
    return __c_path_error(EFAULT);
  }
  if (size > 131072) {
    size = 131072;
  }
  if (!writing) {
    return __c_tcp_copy(
        e->process_call(zxv_record("child", zxv_string("tcp_read"), "handle",
                                   e->process_handle, "arg", zxv_number(flags), "size",
                                   zxv_number(size))),
        data, size);
  }
  zx_value reply = e->process_call(
      zxv_record("child", zxv_string("tcp_write"), "handle", e->process_handle, "arg",
                 zxv_number(flags), "data", zxv_bytes_from(data, size)));
  if (__c_info_status(reply)) {
    if (errno == EPIPE && !(flags & __C_NOSIGNAL)) {
      raise(SIGPIPE);
    }
    return -1;
  }
  return __c_info_field(reply, 1);
}
#endif
