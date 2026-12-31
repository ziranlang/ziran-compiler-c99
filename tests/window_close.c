#include <zx.h>

// A headless runner has no window to accept either kind of close request.
int main(void) {
  if (!zxv_equal(zxv_request_close(), zx_bool(0)) ||
      !zxv_equal(zxv_close(), zx_bool(0)))
    return 1;
  zxv_print(zx("C99 headless window close passed"));
  return 0;
}
