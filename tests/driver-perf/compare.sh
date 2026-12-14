#!/usr/bin/env bash
# Compare a HuSIC working tree against v0.50 with the same HES workload.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
root=$(cd -- "$here/../.." && pwd)
base=${HUSIC_REFERENCE:-e18670d66a2bea8aaf7d0ebafa0cb9e4d57d104d}
gme_rev=f0d9517c5c3e0b712f553baa62e213336587d52e # Game_Music_Emu 0.6.4
out=${1:-"$PWD/driver-perf.csv"}
tmp=$(mktemp -d /tmp/husic-perf.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
mkdir "$tmp"/{base,new,gme}
git -C "$root" archive "$base" | tar -xf - -C "$tmp/base"
tar -C "$root" --exclude='*.o' --exclude='*.hes' --exclude='*.pce' \
    --exclude='*.lst' --exclude='*.sym' --exclude='src/huc/bin' \
    -cf - hescode include src/huc src/hmckc songs Makefile | tar -xf - -C "$tmp/new"

# Pin the emulation code. Optionally use a local clone (no network).
if [[ -n ${GME_CHECKOUT:-} ]]; then
    git -C "$GME_CHECKOUT" archive "$gme_rev" | tar -xf - -C "$tmp/gme"
else
    git -C "$tmp/gme" init -q
    git -C "$tmp/gme" fetch -q --depth=1 https://github.com/libgme/game-music-emu "$gme_rev"
    git -C "$tmp/gme" checkout -q --detach FETCH_HEAD
fi
diag=${HUSIC_DIAGNOSTICS:-}
profile_args=() profile_flags=() assembler_args=()
if [[ -n "$diag" ]]; then
    mkdir -p "$diag"
    diag=$(cd -- "$diag" && pwd)
    profile_args=(--pc)
    profile_flags=(-DHUSIC_PROFILE_PC)
    assembler_args=(DEBUG)
fi
python3 "$here/instrument.py" "$tmp/gme/gme/Hes_Cpu.cpp" "${profile_args[@]}"
(
    cd "$tmp/gme/gme"
    printf '#define USE_GME_HES\n' > gen_types.h
    "${CXX:-g++}" -std=c++14 -D"$(python3 -c 'import sys; print("BLARGG_" + sys.byteorder.upper() + "_ENDIAN=1")')" -DNDEBUG -O2 -DGEN_TYPES_H "${profile_flags[@]}" -I. "$here/hes-profile.cpp" \
        {Blip_Buffer,Classic_Emu,Data_Reader,Dual_Resampler,Effects_Buffer,Fir_Resampler,gme,Gme_File,M3u_Playlist,Multi_Buffer,Music_Emu,Hes_Apu,Hes_Cpu,Hes_Emu}.cpp \
        -o "$tmp/hes-profile"
)

for tree in base new; do
    (
        cd "$tmp/$tree"
        mkdir -p bin src/huc/bin
        make hmckc
        test -x bin/hmckc
        make -C src/huc/src/mkit/as clean
        make -C src/huc/src/mkit/as pceas CFLAGS='-O2 -fcommon' LDFLAGS=''
        cp src/huc/bin/pceas bin/
    ) >"$tmp/$tree.log" 2>&1 || { cat "$tmp/$tree.log" >&2; exit 1; }
done

report="$tmp/report.csv"
printf 'test,build,vblank_count,vblank_cycles,vblank_peak,timer_count,timer_cycles,timer_peak,pcm_sha256,psg_writes_sha256\n' >"$report"
status=0
for fixture in tests/test01 tests/test02 tests/test02_5b tests/test03 tests/test04 \
    tests/test05 tests/fmlfo songs/sample_panenv tests/noise-envelope/switch_e six-tracks six-tracks-120 six-tracks-240 wave-change; do
    name=${fixture##*/}
    [[ -z ${HUSIC_FIXTURE:-} || "$HUSIC_FIXTURE" == "$name" ]] || continue
    for tree in base new; do
        (
            cd "$tmp/$tree"
            work="measure/$name"
            mkdir -p "$work"
            case "$fixture" in
                six-tracks|wave-change) cp "$here/$fixture.mml" "$work/" ;;
                six-tracks-*) sed "s/t180/t${fixture##*-}/" "$here/six-tracks.mml" >"$work/$name.mml" ;;
                *) cp "$tmp/base/$fixture.mml" "$work/" ;;
            esac
            case "$name" in
                test02) cp "$tmp/base/tests/tone.pd4" "$work/" ;;
                test02_5b) cp "$tmp/base/tests/tone.pd8" "$work/" ;;
            esac
            cd "$work"
            sh ../../songs/make_hes.sh "$name.mml" "${assembler_args[@]}" >build.log 2>&1
            test -s "$name.hes" || { cat build.log >&2; exit 1; }
            counts=$("$tmp/hes-profile" "$name.hes" "$tmp/$tree-$name.pcm" "$tmp/$tree-$name.psg" 2>"$tmp/$tree-$name.pc") || {
                cat "$tmp/$tree-$name.pc" >&2
                exit 1
            }
            if [[ -n "$diag" ]]; then
                cp makehes.sym "$diag/$tree-$name.sym"
                cp "$tmp/$tree-$name."{pc,pcm,psg} "$diag/"
            fi
            IFS=, read -r _ vcount vcycles vpeak tcount tcycles tpeak <<< "$counts"
            (( vcount > 0 && vcycles > 0 && vpeak > 0 ))
            case "$name" in test02|test02_5b) (( tcount > 0 && tcycles > 0 && tpeak > 0 ));; esac
            hash=$(sha256sum "$tmp/$tree-$name.pcm")
            psg_hash=$(sha256sum "$tmp/$tree-$name.psg")
            printf '%s,%s%s,%s,%s\n' "$name" "$tree" "$counts" "${hash%% *}" "${psg_hash%% *}" >>"$report"
        )
    done
    if cmp -s "$tmp/base-$name.pcm" "$tmp/new-$name.pcm"; then
        echo "PCM matches: $name"
    else
        if cmp -s "$tmp/base-$name.psg" "$tmp/new-$name.psg"; then
            echo "PCM differs (same PSG write order and values; check timing): $name" >&2
        else
            echo "PCM and PSG writes differ: $name" >&2
        fi
        status=1
    fi
done
if [[ $(wc -l <"$report") == 1 ]]; then
    echo "No matching fixture" >&2; exit 2
fi
cp "$report" "$out"
echo "IRQ measurements: $out"
exit "$status"
