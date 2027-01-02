#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

int main(void) {
  time_t epoch = 0;
  time_t leap_day = 951827696; /* 2000-02-29 12:34:56 UTC */
  struct tm local = {0};
  struct tm utc = {0};
  if (localtime_r(&epoch, &local) != &local) {
    return 1;
  }
  if (gmtime_r(&leap_day, &utc) != &utc) {
    return 2;
  }

  /* Both caller buffers must survive a conversion using static storage. */
  struct tm *expected = localtime(&epoch);
  if (!expected || local.tm_year != expected->tm_year ||
      local.tm_mon != expected->tm_mon || local.tm_mday != expected->tm_mday ||
      local.tm_hour != expected->tm_hour || local.tm_min != expected->tm_min ||
      local.tm_sec != expected->tm_sec || local.tm_wday != expected->tm_wday ||
      local.tm_yday != expected->tm_yday || local.tm_isdst != expected->tm_isdst) {
    return 3;
  }
  if (utc.tm_year != 100 || utc.tm_mon != 1 || utc.tm_mday != 29 || utc.tm_hour != 12 ||
      utc.tm_min != 34 || utc.tm_sec != 56 || utc.tm_wday != 2 || utc.tm_yday != 59 ||
      utc.tm_isdst != 0) {
    return 4;
  }
  time_t limit = INT64_MAX;
  errno = 0;
  if (localtime_r(&limit, &local) || errno != EOVERFLOW) {
    return 5;
  }
  limit = INT64_MIN;
  errno = 0;
  if (gmtime_r(&limit, &utc) || errno != EOVERFLOW) {
    return 6;
  }
  puts("time_r ok");
  return 0;
}
