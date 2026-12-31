#include <zx.h>

static Value decode(Value name) { return zxv_decode_component(name); }

int main(void) {
  Value scope = zx("c99-data-test"), key = zx("name");
  Value name = zx("A/B + café"), encoded = zxv_encode_component(name);
  if (!zxv_equal(encoded, zx("A%2FB%20%2B%20caf%C3%A9")) ||
      !zxv_equal(decode(encoded), name) ||
      zx_truth(zx_get(zx_protect(zxv_callback(decode), "%ff"), 0)))
    return 1;
  if (!zxv_equal(zxv_read_data(scope, key, zx("missing")), zx("missing")))
    return 2;
  zxv_write_data(scope, key, name);
  zxv_write_data(scope, zx("index"), zx(42));
  if (!zxv_equal(zxv_read_data(scope, key, zx("")), name) ||
      zx_number(zxv_read_data(scope, zx("index"), zx(0))) != 42)
    return 3;
  zxv_print(zx("C99 app data and URI components passed"));
  return 0;
}
