from pathlib import Path
import os
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
FIXTURES = Path(__file__).resolve().parent


def test():
    with tempfile.TemporaryDirectory(prefix="husic-batch-") as temp:
        work = Path(temp)
        for name in ("square.mml", "saw.mml", "low.mml", "high.mml",
                     "low.pd4", "high.pd4"):
            shutil.copy2(FIXTURES / name, work / name)

        def build(script, *args, ok=True):
            result = subprocess.run(
                ["cmd.exe", "/d", "/c", str(ROOT / "songs" / script), *args],
                cwd=work, capture_output=True)
            assert (result.returncode == 0) == ok, result.stdout + result.stderr
            if not ok:
                return None
            ext = ".hes" if "hes" in script else ".pce"
            data = (work / (Path(args[0]).stem + ext)).read_bytes()
            assert len(data) > 8192
            return data

        # Reuse actual fixture notes and waveforms; no copyrighted samples.
        (work / "missing.mml").write_text("A t75 W0 v16 L c1\n")
        (work / "five.mml").write_text(
            "#USE_5BITPCM\n" + (work / "low.mml").read_text())
        (work / "five2.mml").write_text(
            "#USE_5BITPCM\n" + (work / "high.mml").read_text())
        (work / "long.mml").write_text(
            "#TITLE Long test\nA t120 v20 L\n" +
            ("A " + "c#1d#1" * 50 + "\n") * 60)
        (work / "highenv.mml").write_text(
            "@V127 = { 12 | 8 }\nA t75 @v255 o3 L c1\n")
        for ext in ("pce", "hes"):
            script = f"make_{ext}.bat"
            single = build(script, "square.mml")
            assert single == build(script, "square.mml", "DEBUG")
            isolated = build(script, "square.mml", "saw.mml")
            assert isolated == build(f"make_{ext}_multi_isolated.bat", "square.mml", "saw.mml")
            shared = build(f"make_{ext}_share.bat", "square.mml", "saw.mml")
            assert shared == build(f"make_{ext}_multi.bat", "square.mml", "saw.mml")
            assert isolated != shared
            build(script, "square.mml", "missing.mml", ok=False)
            assert (work / f"square.{ext}").read_bytes() == shared
            build(script, "low.mml", "high.mml")
            build(script, "five.mml", "five2.mml")
            build(script, "low.mml", "five2.mml", ok=False)
            build(script, "long.mml", "saw.mml")
            build(script, "highenv.mml", "saw.mml")

        # A file whose name matches the assembler's normal output must work.
        shutil.copy2(work / "square.mml", work / "makepce.mml")
        shutil.copy2(work / "square.mml", work / "makehes.mml")
        pce = build("make_pce.bat", "makepce.mml", "saw.mml")
        other = build("make_pce.bat", "makehes.mml")
        build("make_hes.bat", "square.mml", "saw.mml")
        build("make_pce.bat", "square.mml")
        build("make_pce.bat", "makepce.mml", "missing.mml", ok=False)
        assert (work / "makepce.pce").read_bytes() == pce
        assert (work / "makehes.pce").read_bytes() == other
        print("PCE/HES build modes, bank overflow, local definitions, PCM format and output preservation passed.")


if __name__ == "__main__":
    if os.name != "nt":
        raise SystemExit("This test uses the Windows batch scripts.")
    test()
