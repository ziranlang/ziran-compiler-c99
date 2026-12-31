"""Exercise explicit host paths without exposing them to image libc."""
import os
from pathlib import Path
import subprocess
import tempfile

source = Path(__file__).resolve().with_suffix('.c')
root = source.parents[5]
driver = root / 'build/ziran-compile'
os.environ['ZIRAN_ROOT'] = str(root)
with tempfile.TemporaryDirectory(prefix='process-directory-') as directory:
    tmp = Path(directory)
    os.environ['TMPDIR'] = directory
    image = tmp / 'directory.zx'
    subprocess.run([driver, 'build', source, '--target', 'zx', '-o', image],
                   cwd=root, check=True)
    subprocess.run([root / 'spec/zx-spec/build/zx01-check', image], check=True)
    file = tmp / 'data'
    file.write_bytes(b'abc')
    os.utime(file, ns=(1700000000123456789,) * 2)
    link = tmp / 'link'
    link.symlink_to(file)
    tree = tmp / 'tree'
    cleanup = tmp / 'cleanup'
    nested = cleanup / '001'
    nested.mkdir(parents=True)
    (nested / 'db').write_bytes(b'data')
    protected = tmp / 'protected'
    protected.mkdir()
    (protected / 'keep').touch()
    (nested / 'link').symlink_to(protected)
    subprocess.run([driver, 'run', image, '--', tmp, tree, tree / '001', file,
                    link, cleanup], cwd=root, check=True, timeout=20)
    assert (protected / 'keep').is_file()
    assert file.read_bytes() == b'abc'
    assert not tree.exists() and not cleanup.exists() and not link.is_symlink()
