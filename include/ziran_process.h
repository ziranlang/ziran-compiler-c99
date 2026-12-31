#ifndef ZIRAN_C99_PROCESS_H
#define ZIRAN_C99_PROCESS_H
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <ziran_value.h>

/* Explicit process paths only. Never resolve a failed image lookup here. */
static inline int __c_process_path_request(const char *operation, const char *path,
                                           mode_t mode, zx_value *out) {
  if (!path) {
    errno = EINVAL;
    return -1;
  }
  zx_value request =
      zxv_record("file", zxv_string(operation), "path", zxv_string(path));
  if (!strcmp(operation, "mkdir")) {
    zxv_set(request, zxv_string("mode"), zxv_number(mode));
  } else if (!strcmp(operation, "rm")) {
    zxv_set(request, zxv_string("recursive"), zxv_boolean(1));
    zxv_set(request, zxv_string("force"), zxv_boolean(1));
  }
  zx_value reply = zxv_call1(zxv_value_service("process"), request);
  if (!zxv_property_has(reply, zxv_string("value"))) {
    zx_value error = zxv_get(reply, zxv_string("error"));
    zx_value number = zxv_get(error, zxv_string("errno"));
    errno = zxv_is_number(number) ? -(int)zxv_as_number(number) : EIO;
    return -1;
  }
  if (out) {
    *out = zxv_get(reply, zxv_string("value"));
  }
  return 0;
}

static inline int ziran_process_mkdir(const char *path, mode_t mode) {
  return __c_process_path_request("mkdir", path, mode, NULL);
}

static inline int ziran_process_unlink(const char *path) {
  return __c_process_path_request("unlink", path, 0, NULL);
}

static inline int ziran_process_rmdir(const char *path) {
  return __c_process_path_request("rmdir", path, 0, NULL);
}

/* For caller-owned trees with stable parents. A missing tree is success. */
static inline int ziran_process_remove_all(const char *path) {
  return __c_process_path_request("rm", path, 0, NULL);
}

static inline int ziran_process_stat(const char *path, struct stat *out, int follow) {
  if (!out) {
    errno = EINVAL;
    return -1;
  }
  zx_value value;
  if (__c_process_path_request(follow ? "stat" : "lstat", path, 0, &value)) {
    return -1;
  }
  struct stat info;
#define __C_PROCESS_FIELD(field, key)                                                  \
  do {                                                                                 \
    zx_value member = zxv_get(value, zxv_string(key));                                 \
    if (!zxv_is_number(member)) {                                                      \
      errno = EIO;                                                                     \
      return -1;                                                                       \
    }                                                                                  \
    info.field = zxv_as_number(member);                                                \
  } while (0)
  __C_PROCESS_FIELD(st_dev, "dev");
  __C_PROCESS_FIELD(st_ino, "ino");
  __C_PROCESS_FIELD(st_nlink, "nlink");
  __C_PROCESS_FIELD(st_mode, "mode");
  __C_PROCESS_FIELD(st_uid, "uid");
  __C_PROCESS_FIELD(st_gid, "gid");
  __C_PROCESS_FIELD(st_size, "size");
  __C_PROCESS_FIELD(st_atim.tv_sec, "atimeSec");
  __C_PROCESS_FIELD(st_atim.tv_nsec, "atimeNs");
  __C_PROCESS_FIELD(st_mtim.tv_sec, "mtimeSec");
  __C_PROCESS_FIELD(st_mtim.tv_nsec, "mtimeNs");
  __C_PROCESS_FIELD(st_ctim.tv_sec, "ctimeSec");
  __C_PROCESS_FIELD(st_ctim.tv_nsec, "ctimeNs");
#undef __C_PROCESS_FIELD
  *out = info;
  return 0;
}

/* Resolve a host path for process file actions. The ordinary realpath()
 * stays in the image filesystem. The caller owns the returned UTF-8 string. */
static inline char *ziran_process_realpath(const char *path) {
  if (!path) {
    errno = EINVAL;
    return NULL;
  }
  zx_value request =
      zxv_record("file", zxv_string("realpath"), "path", zxv_string(path));
  zx_value reply = zxv_call1(zxv_value_service("process"), request);
  zx_value value = zxv_get(reply, zxv_string("value"));
  if (!zxv_is_string(value)) {
    zx_value error = zxv_get(reply, zxv_string("error"));
    zx_value number = zxv_get(error, zxv_string("errno"));
    errno = zxv_is_number(number) ? -(int)zxv_as_number(number) : EIO;
    return NULL;
  }
  char *result = zxv_utf8(value);
  if (!result) {
    errno = ENOMEM;
  }
  return result;
}

/* Read a command-line host path through EOF. On success, free(*out) even
 * when *length is zero. On failure, leave both outputs unchanged. */
static inline int ziran_process_read_file(const char *path, unsigned char **out,
                                          size_t *length) {
  if (!path || !out || !length) {
    errno = EINVAL;
    return -1;
  }
  zx_value request = zxv_record("file", zxv_string("read"), "path", zxv_string(path),
                                "byteString", zxv_boolean(1));
  zx_value reply = zxv_call1(zxv_value_service("process"), request);
  zx_value value = zxv_get(reply, zxv_string("value"));
  if (!zxv_is_bytes(value)) {
    zx_value error = zxv_get(reply, zxv_string("error"));
    zx_value number = zxv_get(error, zxv_string("errno"));
    errno = zxv_is_number(number) ? -(int)zxv_as_number(number) : EIO;
    return -1;
  }
  double size = zxv_length(value);
  if (size > SIZE_MAX) {
    errno = EOVERFLOW;
    return -1;
  }
  /* zxv_utf8 copies byte strings verbatim, including bytes after NUL. */
  unsigned char *bytes = (unsigned char *)zxv_utf8(value);
  if (!bytes) {
    errno = ENOMEM;
    return -1;
  }
  *out = bytes;
  *length = (size_t)size;
  return 0;
}
#endif
