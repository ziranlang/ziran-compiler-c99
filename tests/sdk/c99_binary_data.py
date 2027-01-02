"""Exercise paired byte initializers, exact odd tails and implicit terminators."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[6]


def literal(data):
    return '"' + ''.join(f'\\{value:03o}' for value in data) + '"'


def main():
    # Include every possible unit, including zeros and unpaired surrogates.
    payload = b''.join(i.to_bytes(2, 'little') for i in range(65536))
    with tempfile.TemporaryDirectory() as directory:
        src, image = Path(directory) / 'binary.c', Path(directory) / 'binary.zx'
        src.write_text('''
static const unsigned char data[131072] = ''' + literal(payload) + ''';
static unsigned char odd[257] = ''' + literal(bytes(range(256)) + b'\xfe') + ''';
static const unsigned char padded[] = ''' + literal(bytes(reversed(range(256)))) + ''';
int main(void) {
    for (unsigned i = 0; i < 65536; ++i)
        if (data[2*i] != (i & 255) || data[2*i+1] != (i >> 8)) return 1;
    for (unsigned i = 0; i < 256; ++i)
        if (odd[i] != i || padded[i] != 255-i) return 2;
    return odd[256] != 254 || padded[256] != 0;
}
''')
        subprocess.run([ROOT / 'build/ziran-compile', 'build', src, '--target', 'zx', '-o', image],
                       cwd=ROOT, check=True)
        src.unlink()
        assert image.stat().st_size < len(payload) + 16384, image.stat().st_size
        for command in ('spec/zx-spec/build/zx01-check', 'build/zx-core', 'build/ziran-run'):
            subprocess.run([ROOT / command, image], cwd=ROOT, check=True)
        print('PASS all unit values, odd high byte and zero terminator', image.stat().st_size)


if __name__ == '__main__':
    main()
