#!/usr/bin/env python3
"""Check native calls and managed memory accesses in C99 programs."""
import json
import os
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[6]
COMPILER = os.environ.get('ZIRAN_COMPILER', str(ROOT / 'build' / 'ziran-compile'))


def run(*command):
    env = dict(os.environ, ZIRAN_ROOT=str(ROOT))
    done = subprocess.run(list(map(str, command)), env=env, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(f'{" ".join(map(str, command))}\n{done.stdout}{done.stderr}')
    return done.stdout


# A C function that calls into the managed part of the library is typed itself, and its
# C caller calls it directly.
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    source, image = work / 'direct.c', work / 'direct.zx'
    source.write_text(r'''#include <stdio.h>
static int show(int value) { printf("%d\n", value); return value + 1; }
int main(void) { return show(41) != 42; }
''')
    run(COMPILER, 'build', source, '--target', 'zx', '-o', image)
    table = json.loads(run(COMPILER, 'inspect', image, '--details'))
    target = next(i for i, f in enumerate(table['functionTable']) if f['name'] == 'show')
    run(COMPILER, 'emit-native', image, '--functions-only', '-o', work / 'direct.ll')
    ir = (work / 'direct.ll').read_text()
    body = ir.split(f'define internal i32 @zx_t{target}(', 1)[1].split('\n}', 1)[0]
    assert '@zx_op_' not in body and '%regs' not in body, body
    assert re.search(rf'= call i32 @zx_t{target}\(', ir)
    run(COMPILER, 'build', source, '--target', 'native', '-o', work / 'direct')
    assert run(ROOT / 'build' / 'ziran-run', image) == run(work / 'direct') == '41\n'
print('PASS typed C calls to a function that prints')

# Each branch and the join need their own descriptor. Reuse it for the other
# accesses in the block, including a load after printf can change memory.
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    source, image = work / 'access.c', work / 'access.zx'
    source.write_text(r'''#include <stdio.h>
#include <stdlib.h>
#include <zx.h>
static int update(zx_value name, int *p, int flag) {
    if (!name) return 0;
    if (flag) { p[1] = p[0] + 1; p[2] = p[1] + 1; }
    else { p[1] = p[0] - 1; p[2] = p[1] - 1; }
    printf("%d %d %d\n", p[0], p[1], p[2]);
    return p[2];
}
int main(void) {
    int *p = malloc(3 * sizeof(int));
    p[0] = 4;
    int x = update(zx(1), p, 1), y = update(zx(2), p, 0);
    free(p);
    return x + y != 8;
}
''')
    run(COMPILER, 'build', source, '--target', 'zx', '-o', image)
    run(COMPILER, 'emit-native', image, '--functions-only', '-o', work / 'access.ll')
    ir = (work / 'access.ll').read_text()
    table = json.loads(run(COMPILER, 'inspect', image, '--details'))
    target = next(i for i, f in enumerate(table['functionTable']) if f['name'] == 'update')
    body = ir.split(f'define internal i32 @fn_zx_{target}(', 1)[1].split('\n}', 1)[0]
    loads = re.findall(r'%origin\d+ = load ptr, ptr %mem(\d+)', body)
    assert len(set(loads)) == 3 and all(loads.count(i) > 1 for i in set(loads)), loads
    run(COMPILER, 'build', source, '--target', 'native', '-o', work / 'access')
    assert run(ROOT / 'build' / 'ziran-run', image) == run(work / 'access') == '4 5 6\n4 3 2\n'
print('PASS managed C memory accesses across branches and a call')
