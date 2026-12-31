#ifndef ZIRAN_C99_MEDIA_NDK_IMAGE_READER_H
#define ZIRAN_C99_MEDIA_NDK_IMAGE_READER_H
#include <android/native_window.h>
#include <media/NdkImage.h>
#include <string.h>
#include <time.h>

/* A CPU image queue inside the image: RGBA8888 frames in shared memory, one
 * producer window and one consumer. Other formats and GPU only usage need a
 * device provider and are refused. The API 28 CPU producer replaces an
 * unacquired frame on post. Acquired frames remain locked until released. */
#define __AIMAGE_LIMIT 64
#define __AIMAGE_SLOTS (__AIMAGE_LIMIT + 2)

enum { __AIMAGE_FREE, __AIMAGE_DRAWING, __AIMAGE_QUEUED, __AIMAGE_ACQUIRED };

typedef struct AImageReader {
  ANativeWindow window;
  int32_t limit;
  int drawing, pending;
  int state[__AIMAGE_SLOTS];
  int64_t stamp[__AIMAGE_SLOTS];
  AHardwareBuffer *buffer[__AIMAGE_SLOTS];
  AImage *image[__AIMAGE_LIMIT];
} AImageReader;

static inline int __aimage_lock(void *queue, ANativeWindow_Buffer *out) {
  AImageReader *r = queue;
  if (r->drawing >= 0) {
    return -EINVAL;
  }
  int i = 0;
  while (i < r->limit + 2 && r->state[i] != __AIMAGE_FREE) {
    ++i;
  }
  if (i == r->limit + 2) {
    return -EBUSY;
  }
  if (!r->buffer[i]) {
    AHardwareBuffer_Desc d = {(uint32_t)r->window.width, (uint32_t)r->window.height, 1,
                              AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM,
                              AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN |
                                  AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN};
    int status = AHardwareBuffer_allocate(&d, &r->buffer[i]);
    if (status) {
      return status;
    }
  }
  void *bits;
  int status = AHardwareBuffer_lock(r->buffer[i], AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN,
                                    -1, NULL, &bits);
  if (status) {
    return status;
  }
  AHardwareBuffer_Desc d;
  AHardwareBuffer_describe(r->buffer[i], &d);
  r->state[i] = __AIMAGE_DRAWING;
  r->drawing = i;
  memset(out, 0, sizeof *out);
  out->width = r->window.width;
  out->height = r->window.height;
  out->stride = (int32_t)d.stride;
  out->format = r->window.format;
  out->bits = bits;
  return 0;
}

static inline int __aimage_post(void *queue) {
  AImageReader *r = queue;
  int i = r->drawing;
  if (i < 0) {
    return -EINVAL;
  }
  struct timespec now;
  if (clock_gettime(CLOCK_MONOTONIC, &now)) {
    return -errno;
  }
  int status = AHardwareBuffer_unlock(r->buffer[i], NULL);
  if (status) {
    return status;
  }
  r->stamp[i] = (int64_t)now.tv_sec * 1000000000 + now.tv_nsec;
  r->state[i] = __AIMAGE_QUEUED;
  if (r->pending >= 0) {
    r->state[r->pending] = __AIMAGE_FREE;
  }
  r->pending = i;
  r->drawing = -1;
  return 0;
}

static inline media_status_t AImageReader_newWithUsage(int32_t width, int32_t height,
                                                       int32_t format, uint64_t usage,
                                                       int32_t maxImages,
                                                       AImageReader **out) {
  if (!out || width < 1 || height < 1 || maxImages < 1 || maxImages > __AIMAGE_LIMIT) {
    return AMEDIA_ERROR_INVALID_PARAMETER;
  }
  if (format != AIMAGE_FORMAT_RGBA_8888 || !__ahb_cpu_access(usage) ||
      !(usage & AHARDWAREBUFFER_USAGE_CPU_READ_MASK)) {
    return AMEDIA_ERROR_UNSUPPORTED;
  }
  AImageReader *r = calloc(1, sizeof(AImageReader));
  if (!r) {
    return AMEDIA_ERROR_UNKNOWN;
  }
  r->window.width = width;
  r->window.height = height;
  r->window.format = format;
  r->window.queue = r;
  r->window.lock = __aimage_lock;
  r->window.post = __aimage_post;
  r->limit = maxImages;
  r->pending = -1;
  r->drawing = -1;
  *out = r;
  return AMEDIA_OK;
}

static inline media_status_t AImageReader_new(int32_t width, int32_t height,
                                              int32_t format, int32_t maxImages,
                                              AImageReader **out) {
  return AImageReader_newWithUsage(
      width, height, format, AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, maxImages, out);
}

#define __AIMAGE_READER_GET(name, value)                                               \
  static inline media_status_t name(const AImageReader *r, int32_t *out) {             \
    if (!r || !out) {                                                                  \
      return AMEDIA_ERROR_INVALID_PARAMETER;                                           \
    }                                                                                  \
    *out = value;                                                                      \
    return AMEDIA_OK;                                                                  \
  }
__AIMAGE_READER_GET(AImageReader_getWidth, r->window.width)
__AIMAGE_READER_GET(AImageReader_getHeight, r->window.height)
__AIMAGE_READER_GET(AImageReader_getFormat, r->window.format)
__AIMAGE_READER_GET(AImageReader_getMaxImages, r->limit)
#undef __AIMAGE_READER_GET

/* The window is borrowed from the reader. */
static inline media_status_t AImageReader_getWindow(AImageReader *r,
                                                    ANativeWindow **out) {
  if (!r || !out) {
    return AMEDIA_ERROR_INVALID_PARAMETER;
  }
  *out = &r->window;
  return AMEDIA_OK;
}

static inline media_status_t AImageReader_acquireNextImage(AImageReader *r,
                                                           AImage **out) {
  if (!r || !out) {
    return AMEDIA_ERROR_INVALID_PARAMETER;
  }
  *out = NULL;
  int n = 0;
  while (n < r->limit && r->image[n]) {
    ++n;
  }
  if (n == r->limit) {
    return AMEDIA_IMGREADER_MAX_IMAGES_ACQUIRED;
  }
  int i = r->pending;
  if (i < 0) {
    return AMEDIA_IMGREADER_NO_BUFFER_AVAILABLE;
  }
  AImage *image = calloc(1, sizeof(AImage));
  if (!image) {
    return AMEDIA_ERROR_UNKNOWN;
  }
  void *data;
  if (AHardwareBuffer_lock(r->buffer[i], AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, -1, NULL,
                           &data)) {
    free(image);
    return AMEDIA_IMGREADER_CANNOT_LOCK_IMAGE;
  }
  r->pending = -1;
  r->state[i] = __AIMAGE_ACQUIRED;
  image->buffer = r->buffer[i];
  image->data = data;
  image->width = r->window.width;
  image->height = r->window.height;
  image->format = r->window.format;
  image->timestamp = r->stamp[i];
  image->owner = &r->image[n];
  image->slot = &r->state[i];
  r->image[n] = image;
  *out = image;
  return AMEDIA_OK;
}

static inline media_status_t AImageReader_acquireLatestImage(AImageReader *r,
                                                             AImage **out) {
  /* The CPU window keeps at most one pending frame, even with one slot free. */
  return AImageReader_acquireNextImage(r, out);
}

static inline media_status_t
AImageReader_acquireNextImageAsync(AImageReader *r, AImage **out, int *acquireFenceFd) {
  if (!acquireFenceFd) {
    return AMEDIA_ERROR_INVALID_PARAMETER;
  }
  media_status_t status = AImageReader_acquireNextImage(r, out);
  if (status == AMEDIA_OK) {
    /* CPU posts complete before the buffer enters the queue. */
    *acquireFenceFd = -1;
  }
  return status;
}

static inline media_status_t AImageReader_acquireLatestImageAsync(AImageReader *r,
                                                                  AImage **out,
                                                                  int *acquireFenceFd) {
  return AImageReader_acquireNextImageAsync(r, out, acquireFenceFd);
}

static inline void AImageReader_delete(AImageReader *r) {
  if (!r) {
    return;
  }
  for (int n = 0; n < r->limit; ++n) {
    if (r->image[n]) {
      AHardwareBuffer_unlock(r->image[n]->buffer, NULL);
      r->image[n]->buffer = NULL;
    }
  }
  if (r->drawing >= 0) {
    AHardwareBuffer_unlock(r->buffer[r->drawing], NULL);
  }
  for (int i = 0; i < __AIMAGE_SLOTS; ++i) {
    AHardwareBuffer_release(r->buffer[i]);
  }
  free(r);
}
#endif
