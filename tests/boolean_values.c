#include <stdio.h>
#include <ziran_value.h>

int main(void) {
  int n = 0;
  zx_value no = zxv_boolean(n++);
  zx_value yes = zxv_boolean(n++);
  zx_value comparison = zxv_boolean(++n == 3);
  zx_value skipped = zxv_boolean(n == 0 && ++n);
  printf("%d %d %d %d\n", zxv_same(no, zxv_boolean(0)), zxv_same(yes, zxv_boolean(1)),
         zxv_same(yes, zxv_boolean((int)0x80000000u)),
         zxv_same(no, zxv_boolean((unsigned char)256)));
  printf("%d %d %d %d\n", n, zxv_same(comparison, yes), zxv_same(skipped, no),
         zxv_same(zxv_boolean(n < 0), no));
  return 0;
}
