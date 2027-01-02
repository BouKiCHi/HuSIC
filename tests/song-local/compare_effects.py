"""Compare the PSG states of standalone ROMs with the isolated multi-song ROM.
Run in the directory with fxa.pce / fxb.pce / fx-local.pce.
"""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument('runner', type=Path, help='Mesen headless test_rom.py')
parser.add_argument('core', type=Path, help='MesenCore.dll')
args = parser.parse_args()
script = Path(__file__).with_name('trace.lua').read_text(encoding='utf-8')

def run(rom, target):
    with tempfile.TemporaryDirectory() as td:
        lua = Path(td) / 'trace.lua'
        lua.write_text(script.replace('TARGET', str(target)), encoding='utf-8')
        result = subprocess.run([sys.executable, str(args.runner.resolve()), str(args.core.resolve()), '--rom', rom, '--script', str(lua), '--timeout', '25'], capture_output=True, text=True)
        assert result.returncode == 0, result.stdout + result.stderr
    rows = [line[6:].split(',') for line in result.stdout.splitlines() if line.startswith('TRACE ')]
    assert len(rows) == 120, len(rows)
    # Wave writes are compared by test-isolated.lua. Ignore the rolling
    # checksum here because initial uploads may be counted differently.
    return [[v for j, v in enumerate(row) if j % 6 != 4] for row in rows]

for i, name in enumerate(('fxa','fxb')):
    a, b = run(name+'.pce', 0), run('fx-local.pce', i)
    assert a == b, f'{name}: PSG states differ'
    print(f'{name}: 120 identical PSG frames')
