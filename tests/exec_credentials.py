"""Compare Linux credential errors and process replacement in native and ZX programs."""
import os
from pathlib import Path
import subprocess
import tempfile

source = Path(__file__).resolve().with_suffix('.c')
sdk = source.parents[5]
with tempfile.TemporaryDirectory(prefix='exec-credentials-') as tmp:
    native = Path(tmp) / 'native'
    image = Path(tmp) / 'credentials.zx'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c99', '-Wall', '-Werror',
                    source, '-o', native], check=True)
    subprocess.run([sdk / 'build/ziran-compile', 'build', source, '-o', image], check=True)
    subprocess.run([sdk / 'spec/zx-spec/build/zx01-check', image], check=True)
    expected = subprocess.check_output([native], timeout=10)
    # An unrelated inherited runner descriptor must stay private across exec.
    with open(os.devnull) as private:
        actual = subprocess.check_output([sdk / 'build/ziran-run', image], timeout=10,
                                         pass_fds=(private.fileno(),),
                                         env=dict(os.environ, ZX_PRIVATE_FD=str(private.fileno())))
    if actual != expected or not actual.endswith(b'replaced'):
        raise RuntimeError(expected, actual)
    print('PASS native and ZX credentials and execvp', actual.decode().splitlines())
