"""Exercise function-local labels and large generated dispatch graphs in saved ZX."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile


def dispatch(count):
    # Visit every block once. Their source order alternates between forward
    # and backward edges. Every definition sits inside a different block.
    order = [i // 2 if i % 2 == 0 else count - 1 - i // 2 for i in range(count)]
    successors = dict(zip(order, order[1:]))
    lines = ['static unsigned last(void){goto L0; L0: return 19;}',
             'int main(void){unsigned L0=17;goto L0;']
    for i in range(count):
        target = f'L{successors[i]}' if i in successors else 'done'
        lines.append(f'{{L{i}: L0=L0*33u+{i}u; goto {target};}}')
    lines.append('done: return (L0+last())&255u;}')
    value = 17
    for i in order:
        value = (value * 33 + i) & 255
    return '\n'.join(lines), (value + 19) & 255


def check(sdk, work):
    compiler = sdk / 'build/ziran-compile'
    env = dict(os.environ, ZIRAN_ROOT=str(sdk))
    source, image = work / 'labels.c', work / 'labels.zx'

    def build(text):
        source.write_text(text)
        return subprocess.run([compiler, 'build', source, '--target', 'zx', '-o', image],
                              capture_output=True, timeout=90, env=env)

    for count in (1, 9, 8192):
        text, status = dispatch(count)
        result = build(text)
        assert result.returncode == 0, result.stderr[:300]
        source.unlink()
        subprocess.run([sdk / 'spec/zx-spec/build/zx01-check', image], check=True,
                       capture_output=True, timeout=30, env=env)
        run = subprocess.run([sdk / 'build/ziran-run', image], capture_output=True,
                             timeout=30, env=env)
        assert (run.returncode, run.stdout, run.stderr) == (status, b'', b''), (count, run)
        image.unlink()
        print(f'{count} nested labels matched in a verified, source-free ZX image')
    large, _ = dispatch(8192)
    for text, reason in [
            ('int main(void){goto missing;}', "no visible label 'missing'"),
            ('int other(void){outside:return 6;} int main(void){goto outside;}',
             "no visible label 'outside'"),
            (large.replace('done: return', 'L0: done: return'), "duplicate label 'L0'"),
            (large.replace('goto done;', 'goto unresolved;'), "no visible label 'unresolved'")]:
        result = build(text)
        assert result.returncode > 0 and reason.encode() in result.stderr, (reason, result.stderr[:300])
        assert not image.exists()
    print('Duplicate and missing labels rejected, including function boundary and late references')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sdk', type=Path, required=True)
    with tempfile.TemporaryDirectory(prefix='c99-labels-') as directory:
        check(parser.parse_args().sdk.resolve(strict=True), Path(directory))
