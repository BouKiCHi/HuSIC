"""Group the PC profile's VBlank cycles by assembly routine."""
from bisect import bisect_right
from collections import defaultdict
from pathlib import Path
import re
import sys

sym, pc = map(Path, sys.argv[1:])
root = Path(__file__).resolve().parents[2]
main = (root / "hescode/main.s").read_text(errors="replace")
names = set(re.findall(r"^\s*\.proc\s+([^\s;]+)", main, re.M))
names.update("""_poke.2 addws subws eqzp gezp ltzp nezp asl asr _vsync_drv
              _timer_pcm _irq1 user_vsync _timer psg_driver _vsync_hndl""".split())
symbols = defaultdict(dict)
for line in sym.read_text(errors="replace").splitlines():
    match = re.fullmatch(r"([^\s]+)\s+([0-9a-f]{4})\s+([0-9a-f]{2})", line)
    if match:
        name, addr, bank = match.groups()
        if name in names:
            symbols[int(bank, 16)][int(addr, 16)] = name
starts = {bank: sorted(entries) for bank, entries in symbols.items()}
stats = defaultdict(lambda: [0, 0])
for line in pc.read_text().splitlines():
    addr, total, peak = line.split(",")
    if addr == "ffffffff":
        name = "IRQ entry"
    else:
        addr = int(addr, 16)
        bank, off = addr >> 16, addr & 0xffff
        entries = starts.get(bank, ())
        i = bisect_right(entries, off) - 1
        name = symbols[bank][entries[i]] if i >= 0 else "other"
    stats[name][0] += int(total)
    stats[name][1] += int(peak)
print("routine,total_vblank_cycles,worst_frame_cycles")
for name, (total, peak) in sorted(stats.items(), key=lambda row: -row[1][1]):
    print(f"{name},{total},{peak}")
