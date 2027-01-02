#!/usr/bin/env python3
"""Run against built hmckc and original 0.50 hmckc (Linux or Windows)."""
import argparse
import pathlib
import re
import subprocess
import tempfile

def compile_mml(compiler, source, includes=None, multi=None):
    with tempfile.TemporaryDirectory() as tmp:
        root = pathlib.Path(tmp)
        (root / "test.mml").write_bytes(source.encode("ascii"))
        for name, body in (includes or {}).items():
            (root / name).write_bytes(body.encode("ascii"))
        args = ["-m1", "-i", "test.mml"] if not multi else [
            "-m1", "-i", "-u", "test.mml", *multi
        ]
        p = subprocess.run([str(compiler), *args], cwd=root,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           timeout=15)
        outputs = {}
        if p.returncode == 0:
            for name in ("test.h", "effect.h", "define.inc"):
                # Source line comments are not compiled data. Preserve all
                # noncomment assembler lines and compare their exact contents.
                raw = (root / name).read_bytes()
                if name == "define.inc":
                    raw = re.sub(rb"(?ms)^HUSIC_PLAYER_TITLES equ 1\r?\nPLAYER_TITLES \.macro\r?\n.*?^\s*\.endm\r?\n", b"", raw)
                outputs[name] = re.sub(rb";[^\r\n]*", b"", raw)
                outputs[name] = b"\n".join(x.strip() for x in
                    outputs[name].splitlines() if x.strip())
        else:
            assert not (root / "test.h").exists(), p.stdout
            assert not (root / "effect.h").exists(), p.stdout
        return p.returncode, outputs, p.stdout

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("candidate", type=lambda p: pathlib.Path(p).resolve())
    ap.add_argument("baseline", type=lambda p: pathlib.Path(p).resolve())
    args = ap.parse_args()
    count = 0
    def equivalent(name, candidate, expanded, includes=None):
        nonlocal count
        r1, out1, log1 = compile_mml(args.candidate, candidate, includes)
        r2, out2, log2 = compile_mml(args.baseline, expanded, includes)
        assert r1 == r2 == 0, (name, log1, log2)
        assert out1 == out2, name
        count += 1
        print("PASS", name)

    base = "#TITLE Test\nA t120 o3 l8 v15 P$bf cdef L r1\n"
    equivalent("ordinary hex untouched", base, base)
    equivalent("legacy single-letter and length suffix",
        "$b v15 o3 c\n$s v12 d\nA t120 l8 $b4$s$b$s8 L r1\n",
        "A t120 l8 v15 o3 c4v12 dv15 o3 cv12 d8 L r1\n")
    equivalent("named and nested macros, case and hex",
        "#define Kick = v15 o3 c\n#DEFINE pair ${Kick}8d8\nA t120 P$bf ${pair}${Kick}4 L r1\n",
        "A t120 P$bf v15 o3 c8d8v15 o3 c4 L r1\n")
    equivalent("shared include and multi-track",
        "#INCLUDE kit.inc\nAB t120 ${KICK}8 L r1\n",
        "AB t120 v15 o3 c8 L r1\n",
        {"kit.inc": "#DEFINE KICK v15 o3 c\n"})
    equivalent("comments and title not expanded",
        "#TITLE ${unknown}\n#DEFINE foo v15 c ; ${unknown}\nA t120 o3 ${foo}4 ; ${unknown}\n",
        "#TITLE ${unknown}\nA t120 o3 v15 c4\n")
    equivalent("CRLF and missing final newline",
        "$b v15 o3 c\r\nA t120 $b4",
        "A t120 v15 o3 c4")
    equivalent("identical repeated definitions",
        "#DEFINE hit v15 c\n#DEFINE hit v15 c\nA o3 ${hit}4\n",
        "A o3 v15 c4\n")
    equivalent("legacy macro definition does not affect effect hex",
        "$b v15 c\n@V0 = { $b $a $9 | 0 }\nA o3 @v0 $b4\n",
        "@V0 = { $b $a $9 | 0 }\nA o3 @v0 v15 c4\n")
    equivalent("block comments",
        "/* #DEFINE BAD z */\n#DEFINE hit v15 /*ignored*/ c\nA o3 ${hit}4\n",
        "A o3 v15 c4\n")

    for name, source, expected, includes in [
        ("undefined", "A ${missing}\n", b"undefined macro", None),
        ("malformed", "A ${oops\n", b"invalid braced reference", None),
        ("recursive", "#DEFINE a ${a}\nA ${a}\n", b"recursive macro", None),
        ("mutual recursion", "#DEFINE a ${b}\n#DEFINE b ${a}\nA ${a}\n", b"recursive macro", None),
        ("legacy recursion", "$b $b\nA $b\n", b"recursive macro", None),
        ("conflicting", "$b c\n$b d\nA $b\n", b"conflicting macro definition", None),
        ("empty", "#DEFINE hit ; comment\nA ${hit}\n", b"empty macro body", None),
        ("invalid identifier", "#DEFINE 1bad c\n", b"expected macro name", None),
        ("include diagnostic", "#INCLUDE bad.inc\n", b"bad.inc", {"bad.inc":"A ${unknown}\n"}),
        ("size limit", "#DEFINE a " + "c"*1000 + "\nA " + "${a}"*17 + "\n", b"expanded line too long", None),
        ("track limit", "#DEFINE a " + "c"*1000 + "\n" + ("A " + "${a}"*16 + "\n")*3, b"expanded track too long", None),
    ]:
        r, _, log = compile_mml(args.candidate, source, includes)
        assert r != 0 and expected in log, (name, r, log)
        assert b"MML macro:" in log, log
        count += 1
        print("PASS", name)

    # Different songs must not inherit each other's definitions.
    result, _, log = compile_mml(args.candidate,
        "#DEFINE hit c\nA o3 ${hit}4\n",
        {"second.mml": "A ${hit}\n"}, multi=["second.mml"])
    assert result != 0 and b"second.mml" in log and b"undefined macro" in log
    count += 1
    print("PASS multi-song isolation")
    print(f"{count} tests passed")

if __name__ == "__main__":
    main()
