"""Verify the saved ZX Atomics.pause call, its execution and its C arity."""
import json
from pathlib import Path
import subprocess
import tempfile


ZIRAN = Path(__file__).resolve().parents[5] / 'ziran'


def has_pause(graph):
    for function in graph['functions']:
        for block in function['blocks']:
            operations = block['instructions']
            for i, op in enumerate(operations):
                if op.get('intrinsic') != 'BUILTIN' or op['operands'][1] != 174:
                    continue
                namespace, key, boxed, method, call = operations[i + 1:i + 6]
                assert namespace['intrinsic'] == 'CALL'
                assert namespace['operands'][1:] == [op['result']]
                assert key['op'] == 'text.const' and graph['text'][key['operands'][0]] == 'pause'
                assert boxed['op'] == 'box' and boxed['operands'] == [key['result']]
                assert method['intrinsic'] == 'GET'
                assert method['operands'][1:] == [namespace['result'], boxed['result']]
                return call['intrinsic'] == 'CALL' and call['operands'][1:] == [method['result']]
    return False


def main():
    with tempfile.TemporaryDirectory(prefix='c99-pause-') as directory:
        image = Path(directory) / 'pause.zx'
        source = Path(__file__).with_suffix('.c').resolve()
        options = ['--target', 'zx', '-o', image]
        subprocess.run([ZIRAN, 'build', source, *options], check=True)
        info = subprocess.check_output([ZIRAN, 'inspect', image, '--graph'])
        assert has_pause(json.loads(info)['graph'])
        assert subprocess.check_output([ZIRAN, 'run', image], text=True) == 'resumed\n'
        bad = Path(directory) / 'bad.c'
        bad.write_text('int main(void) { __builtin_ia32_pause(1); return 0; }\n')
        result = subprocess.run([ZIRAN, 'build', bad, *options], capture_output=True, text=True)
        assert result.returncode and "expected ')' before 1" in result.stderr, result.stderr
        print('Saved Atomics.pause call, execution and invalid arity passed')


if __name__ == '__main__':
    main()
