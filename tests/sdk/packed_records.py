"""Compare packed record layout, field access and by-value calls with native C."""
import os
from pathlib import Path
import subprocess
import tempfile

SDK = Path(__file__).resolve().parents[6]
COMPILER = SDK / 'build/ziran-compile'
HEAD = '''#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
typedef struct __attribute__((packed)) {
    unsigned char tag;
    float weight;
    unsigned short count;
} Packet;
struct Natural { unsigned char tag; float weight; unsigned short count; };
struct Tail { char head; unsigned int item; } __attribute__((__packed__));
struct Fields { char head; unsigned int item __attribute__((packed)), next; };
struct __attribute__((packed)) Outer { char start; struct Natural inner; Packet end; };
union __attribute__((packed)) Either { unsigned int word; unsigned char raw[5]; };
struct __attribute__((packed)) Flex { unsigned char tag; unsigned int tail[]; };
union __attribute__((aligned(16))) Block { char bytes[9]; };
struct Mixed { char tag; char data __attribute__((__aligned__(8))); };
union __attribute__((aligned(256))) Table { unsigned char first; };
extern const union Table tables[2];
Packet adjust(Packet p);
'''
CODE = '''#include "types.h"
int main(void) {
    printf("%d %d %d %d\\n", (int)_Alignof(union Table), (int)sizeof(union Table),
           (int)((uintptr_t)&tables[1] % 256), tables[1].first);
    Packet items[2] = {{49, 2.5f, 320}, {52, 4.75f, 71}};
    items[1] = adjust(items[1]);
    struct Outer outer = {8, {9, 5.5f, 310}, {7, 2.25f, 372}};
    outer.end = adjust(outer.end);
    struct Fields fields = {98, 0xaabbccdd, 121};
    fields.item ^= 0x55aa55aa;
    printf("%d %d %d %d %d %d %d %d %d %d\\n", (int)sizeof(Packet), (int)_Alignof(Packet),
           (int)offsetof(Packet, weight), (int)offsetof(Packet, count),
           (int)sizeof(struct Natural), (int)sizeof(struct Tail), (int)sizeof(struct Fields),
           (int)offsetof(struct Fields, next), (int)sizeof(struct Outer), (int)offsetof(struct Outer, end));
    printf("%d %d %d %d %d %d %d %d %d %u\\n", (int)sizeof(union Either), (int)_Alignof(union Either),
           (int)sizeof(struct Flex), (int)offsetof(struct Flex, tail), items[0].tag,
           (int)(items[1].weight * 4), items[1].count, (int)(outer.inner.weight * 2),
           outer.end.count, fields.item);
    struct Envelope { char tag; union Block blocks[2]; };
    printf("%d %d %d %d\\n", (int)sizeof(union Block), (int)_Alignof(union Block),
           (int)offsetof(struct Mixed, data), (int)offsetof(struct Envelope, blocks));
    return 0;
}
'''
HELPER = '''#include "types.h"
const union Table tables[2] = {{17}, {93}};
Packet adjust(Packet p) {
    p.weight = p.weight + 1.5f;
    p.count += p.tag;
    return p;
}
'''


def test(work):
    env = dict(os.environ, ZIRAN_ROOT=str(SDK))
    main, peer, header = [work / name for name in ('main.c', 'peer.c', 'types.h')]
    native, image = work / 'ref', work / 'packed.zx'
    header.write_text(HEAD)
    main.write_text(CODE)
    peer.write_text(HELPER)
    subprocess.run(['cc', '-std=c11', '-O2', main, peer, '-o', native], check=True)
    expected = subprocess.check_output([native])
    assert expected.splitlines()[0] == b'256 256 0 93', expected
    assert expected.splitlines()[1] == b'7 1 1 5 12 5 12 8 20 13', expected
    subprocess.run([COMPILER, 'build', main, peer, '--target', 'zx', '-o', image],
                   check=True, env=env, timeout=30)
    subprocess.run([SDK / 'spec/zx-spec/build/zx01-check', image],
                   stdout=subprocess.DEVNULL, check=True, timeout=30)
    for path in (main, peer, header):
        path.unlink()
    actual = subprocess.check_output([SDK / 'build/ziran-run', image], env=env, timeout=30)
    assert actual == expected, (actual, expected)
    for decl, error in [
        ('struct __attribute__((aligned(3))) X { int x; };', 'power of two'),
        ('struct __attribute__((aligned(2147483648ULL))) X { int x; };', 'portable address range'),
        ('struct __attribute__((packed)) X { int a:3; };', 'bit-field'),
        ('struct X { unsigned int a:4 __attribute__((packed)); };', 'bit-field'),
        ('struct X { int a; }; struct __attribute__((packed)) X x;', 'requires'),
        ('struct __attribute__((packed)) X { short a[]; int x; };', 'flexible array'),
        ('struct __attribute__((weak)) X { int x; };', 'unsupported C attribute'),
        ('int f(void) __attribute__((packed));', 'unsupported C attribute'),
        ('struct X { char x; int a __attribute__((packed(1))); };', "expected ')'"),
    ]:
        main.write_text(decl + '\nint main(void) {return 0;}\n')
        result = subprocess.run([COMPILER, 'check', main], capture_output=True, text=True, env=env, timeout=30)
        assert result.returncode > 0 and error in result.stderr, (decl, result.stderr[:300])
    print('PASS packed records, fields, union, nesting, flexible array, two C inputs and nine rejections')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(prefix='c99-packed-') as directory:
        test(Path(directory))
