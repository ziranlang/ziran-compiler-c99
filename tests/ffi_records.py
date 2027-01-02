"""Exercise generated repr(C) declarations against separately compiled C providers."""
from pathlib import Path
import subprocess
import tempfile

SDK = Path(__file__).resolve().parents[5]
CALLER = '''
typedef unsigned char r_ffi_u8;
typedef struct r_ffi_1 { const unsigned char *data; unsigned len; } Text;
typedef struct r_ffi_2 { unsigned text, end; } Run;
typedef struct r_ffi_3 { Text input; double scale; } Request;
Run scan(Request, const r_ffi_u8 *, unsigned (*)(Text));
static unsigned emit(Text t) { return t.data[0] + t.len; }
int main(void) {
    const unsigned char bytes[] = {5, 7};
    Request request = {{bytes, 2}, 3.0};
    Run result = scan(request, bytes, emit);
    return result.text != 7 || result.end != 21;
}
'''
PROVIDER = '''
typedef struct { const char *bytes; unsigned count; } Text;
typedef struct Range { unsigned start, stop; } Run;
typedef struct { Text source; double factor; } Request;
Run scan(Request req, const char *p, unsigned (*send)(Text)) {
    return (Run){send(req.source), p[1] * req.factor};
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix='ffi-records-') as tmp:
        caller, provider, image = (Path(tmp) / name for name in ('caller.c', 'provider.c', 'test.zx'))

        def check(left, right, accept=False, *flags):
            caller.write_text(left)
            provider.write_text(right)
            result = subprocess.run([SDK / 'build/ziran-compile', 'build', caller, provider,
                                     *flags, '-o', image], cwd=SDK, capture_output=True, text=True, timeout=30)
            if accept:
                assert result.returncode == 0, result.stderr
                subprocess.run([SDK / 'build/ziran-run', image], cwd=SDK, check=True, timeout=30)
            else:
                assert result.returncode > 0 and "incompatible declaration of 'scan'" in result.stderr, (
                    left, right, result.stderr)

        check(CALLER, PROVIDER, True)
        for old, new in [('double factor', 'unsigned long factor'),
                         ('unsigned count', 'float count'),
                         ('unsigned count', 'unsigned long count'),
                         ('const char *bytes', 'const int *bytes'),
                         ('const char *bytes', 'char *bytes'),
                         ('unsigned (*send)', 'float (*send)'),
                         ('unsigned start, stop', 'unsigned start, stop, extra')]:
            check(CALLER, PROVIDER.replace(old, new))
        for kind, alias in [('unsigned char', 'r_ffi_u8'), ('signed char', 'r_ffi_i8'),
                            ('char', 'r_ffi_char'), ('void', 'r_ffi_void')]:
            decl = (f'typedef {kind} {alias}; int scan(const {alias} *); '
                    'int main(void){return scan(0);}')
            check(decl, 'int scan(const char *p){return p != 0;}', True)
            check(decl, 'int scan(char *p){return p != 0;}', True)
            check(decl, 'int scan(const char **p){return p != 0;}', True)
            check(decl, 'struct S {int n;}; int scan(struct S *p){return p != 0;}', True)
            check(decl, 'int scan(int (*p)(void)){return 0;}')
            check(decl, 'int scan(long p){return 0;}')
            check(decl, 'int scan(int *p, int extra){return 0;}')
            check(decl, 'struct S {int n;}; int scan(struct S p){return 0;}')
            check(decl, 'long scan(int *p){return 0;}')
            check(decl.replace(' *);', ' *, unsigned);').replace('scan(0)', 'scan(0, 1)'),
                  'int scan(int *p, unsigned long n){return 0;}')
            result = (f'typedef {kind} {alias}; {alias} *scan(void); '
                      'int main(void){return scan() != 0;}')
            check(result, 'int *scan(void){return 0;}', True)
            check(result, 'long scan(void){return 0;}')
        # Shared arrays need the same stride, and mutation must preserve high bits.
        shared = """
#include <stddef.h>
#include <stdint.h>
typedef struct r_ffi_9 { unsigned long a, b; } Pair;
void scan(Pair *);
int main(void) {
    Pair state[2] = {{1, 2}, {3, 0x100000000UL}};
    scan(state);
    return sizeof(sizeof(0)) != 8 || sizeof(size_t) != 8 || SIZE_MAX != UINT64_MAX ||
           state[1].b != 0x100000003UL || state[0].b != 2;
}
"""
        update = """
#include <stddef.h>
typedef struct { size_t start, end; } Range;
void scan(Range *state) { state[1].end += state[1].start; }
"""
        check('#include <stddef.h>\n#include <stdint.h>\n'
              'int scan(void); int main(void){return sizeof(size_t) != 4 || '
              'sizeof(sizeof(0)) != 4 || SIZE_MAX != UINT32_MAX || scan();}',
              'int scan(void){return 0;}', True)
        check(shared, update)
        check(shared, update, True, '-DZIRAN_C_SIZE_T_64')
        # Ordinary C still checks anonymous field names and byte pointer types.
        for tag in ('', 'r_ffi_', 'r_ffi_1x'):
            left = 'typedef struct ' + tag + ' { int a; } T; int scan(T); int main(void){T t={1}; return scan(t);}'
            check(left, 'typedef struct ' + tag + ' { int b; } T; int scan(T t){return t.b;}')
        check('int scan(const unsigned char *); int main(void){return scan(0);}',
              'int scan(const char *p){return !p;}')
        print('PASS repr(C) layout, callback and C declaration checks')


if __name__ == '__main__':
    main()
