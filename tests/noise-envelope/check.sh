#!/usr/bin/env bash
# Compare reference and new HES PCM, and check new note transitions under libgme.
# Dependencies: GCC, Make, FFmpeg with libgme, Python 3, Git.
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
reference=${1:-94c7f916c0df631e77a129cd632c56117886f764}
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
mkdir "$tmp/base" "$tmp/new"
git -C "$root" archive "$reference" | tar -xf - -C "$tmp/base"
tar -C "$root" --exclude="*.o" --exclude="*.hes" --exclude="*.pce" --exclude="*.lst" --exclude="*.sym" \
    -cf - hescode include src/huc src/hmckc songs tests Makefile | tar -xf - -C "$tmp/new"
for tree in base new; do
  (
    cd "$tmp/$tree"
    mkdir -p bin src/huc/bin
    make hmckc
    make -C src/huc/src/mkit/as clean
    make -C src/huc/src/mkit/as pceas CFLAGS='-O2 -fcommon' LDFLAGS=''
    cp src/huc/bin/pceas bin/
  ) >"$tmp/$tree.log" 2>&1 || { cat "$tmp/$tree.log"; exit 1; }
done
render() (
  cd "$1"
  local f=$2 out=$3
  rm -f effect.h "$f.hes" makehes.pce
  sh "$4" "$f.mml" >"$out.log" 2>&1
  test -s "$f.hes" || { cat "$out.log"; exit 1; }
  ffmpeg -nostdin -v error -y -f libgme -i "$f.hes" -t 10 -f s16le "$out"
  test -s "$out"
)
for f in test01 test02 test02_5b test03 test04 test05 fmlfo; do
  for tree in base new; do
    render "$tmp/$tree/tests" "$f" "$tmp/$tree-$f.pcm" ../songs/make_hes.sh
  done
  cmp "$tmp/base-$f.pcm" "$tmp/new-$f.pcm"
  echo "PCM matches: $f"
done
# Also cover pan-envelope bytecode, which changed unintentionally in the old branch.
for tree in base new; do
  render "$tmp/$tree/songs" sample_panenv "$tmp/$tree-pan.pcm" ./make_hes.sh
done
cmp "$tmp/base-pan.pcm" "$tmp/new-pan.pcm"
echo 'PCM matches: sample_panenv'
(
  cd "$tmp/new/tests/noise-envelope"
  sed 's/^E /F /' switch_e.mml > switch_f.mml
  sed 's/^        26/        | 26/; s/-2 | 0 }/-2 0 0 0 0 0 0 0 0 0 0 0 }/' switch_e.mml > loop.mml
  sed 's/^E /A /' switch_e.mml > bad_track.mml
  sed 's/@@n1/@@n2/' switch_e.mml > undefined.mml
  sed 's/26 0 /33 0 /' switch_e.mml > bad_value.mml
  sed 's/-2 | 0 }/-2 | }/' switch_e.mml > empty_loop.mml
  for f in bad_track undefined bad_value empty_loop; do
    if ../../bin/hmckc -i "$f.mml" > "$tmp/$f.log" 2>&1; then
      echo "Unexpected compiler success: $f"; exit 1
    fi
    grep -q 'Error' "$tmp/$f.log"
    echo "Rejected: $f"
  done
  for f in switch_e switch_f loop; do
    render "$PWD" "$f" "$tmp/$f.pcm" ../../songs/make_hes.sh
  done
  # PCE build smoke test; audible verification is HES only.
  sh ../../songs/make_pce.sh switch_e.mml > "$tmp/pce.log" 2>&1
  test -s switch_e.pce || { cat "$tmp/pce.log"; exit 1; }
)
python3 - "$tmp" <<'PYTHON'
from array import array
from math import cos, sin, pi, sqrt
from pathlib import Path
from sys import argv, byteorder

def tonal_score(samples, start, end):
    section = samples[round(start*44100):round(end*44100)]
    assert len(section) > 4000
    mean = sum(section) / len(section)
    centered = [s-mean for s in section]
    rms = sqrt(sum(s*s for s in centered) / len(section))
    assert rms > 100, 'unexpected silence'
    def energy(freq):
        step = 2*pi*freq/44100
        x = sum(s*cos(i*step) for i,s in enumerate(centered))
        y = sum(s*sin(i*step) for i,s in enumerate(centered))
        return sqrt(x*x+y*y)*2/(len(section)*rms)
    return max(map(energy, range(515, 531)))

for track in ('e', 'f'):
    pcm = array('h', (Path(argv[1]) / f'switch_{track}.pcm').read_bytes())
    if byteorder != 'little':
        pcm.byteswap()
    scores = [tonal_score(pcm[::2], a, b)
              for a,b in ((0.07,0.17),(0.25,0.35),(0.49,0.59))]
    assert scores[0] > 1.1 and scores[1] < 0.5 and scores[2] > 1.1, scores
    print(f'Track {track.upper()}: waveform → noise → waveform')
pcm = array('h', (Path(argv[1]) / 'loop.pcm').read_bytes())
if byteorder != 'little':
    pcm.byteswap()
scores = [tonal_score(pcm[::2], a, b)
          for a,b in ((0.25,0.35),(0.49,0.59),(0.68,0.78),(0.87,0.97))]
assert scores[0] < 0.5 and scores[1] > 1.1 and scores[2] < 0.5 and scores[3] > 1.1, scores
print('Noise envelope: loop repeats the noise/waveform transition')
PYTHON
