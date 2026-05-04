#!/usr/bin/env python3
"""
texpack test script

Usage:
    python test.py [variant ...]

Variants:
    1-5     fixed sizes: 5, 15, 30, 50, 80 sprites
    rand    random subset (20 sprites, reproducible seed)
    full    all sprites in data/
    algo    one variant per algorithm (1-4) using all sprites
    all     run every variant above

Output goes to tests/output/<variant>/.

Examples:
    python test.py full
    python test.py 1 2 3
    python test.py all
"""

import os
import sys
import random
import subprocess
import shutil
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
DATA_DIR   = SCRIPT_DIR / "data"
OUT_DIR    = SCRIPT_DIR / "output"

REPO_ROOT = SCRIPT_DIR.parent.parent
# Prefer the freshly-built binary; fall back to the pre-built one
_TEXPACK_CANDIDATES = [
    REPO_ROOT / "build-macx-clang-c14" / "texpack",
    REPO_ROOT / "build-macx-clang"     / "texpack",
    REPO_ROOT / "bin"                  / "texpack",
]
TEXPACK = next((p for p in _TEXPACK_CANDIDATES if p.exists()), _TEXPACK_CANDIDATES[-1])

ALGO_NAMES = {
    0: "auto",
    1: "matrix",
    2: "bp",
    3: "guillotine",
    4: "maxrects",
}

VARIANT_SIZES = {
    "1":  5,
    "2":  15,
    "3":  30,
    "4":  50,
    "5":  80,
}


def all_sprites():
    return sorted(DATA_DIR.glob("*.png"))


def run(name: str, sprites: list[Path], algo: int | None = None, extra_args: list[str] | None = None):
    out_subdir = OUT_DIR / name
    out_subdir.mkdir(parents=True, exist_ok=True)

    list_file = out_subdir / "input.lst"
    list_file.write_text("\n".join(str(p) for p in sprites) + "\n")

    output_stem = str(out_subdir / "atlas")
    cmd = [
        str(TEXPACK),
        f"--list={list_file}",
        f"--output={output_stem}",
        "-D",  # debug borders
    ]
    if algo is not None:
        cmd += [f"-A{algo}"]
    if extra_args:
        cmd += extra_args

    algo_label = ALGO_NAMES.get(algo, "default") if algo is not None else "default"
    print(f"[{name}]  algo={algo_label}  sprites={len(sprites)}")
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.stdout:
        for line in result.stdout.splitlines():
            print(f"  {line}")
    if result.returncode != 0:
        print(f"  ERROR (exit {result.returncode})")
        if result.stderr:
            print(result.stderr[:400])
    else:
        atlases = list(out_subdir.glob("atlas*.png"))
        print(f"  -> {len(atlases)} atlas(es) in {out_subdir.relative_to(SCRIPT_DIR)}")
    return result.returncode == 0


def variant_fixed(n: str):
    count = VARIANT_SIZES[n]
    sprites = all_sprites()[:count]
    return run(f"v{n}", sprites, algo=None)


def variant_rand():
    rng = random.Random(42)
    sprites = rng.sample(all_sprites(), 20)
    return run("rand", sprites, algo=None)


def variant_full():
    return run("full", all_sprites(), algo=None)


def variant_algo():
    sprites = all_sprites()
    ok = True
    for a in range(1, 5):
        ok &= run(f"algo_{ALGO_NAMES[a]}", sprites, algo=a)
    return ok


def main():
    if not TEXPACK.exists():
        sys.exit(f"texpack not found at {TEXPACK}")
    if not DATA_DIR.exists():
        sys.exit(f"data/ dir not found at {DATA_DIR}")

    args = sys.argv[1:] or ["all"]

    if "all" in args:
        args = list(VARIANT_SIZES.keys()) + ["rand", "full", "algo"]

    results = {}
    for arg in args:
        if arg in VARIANT_SIZES:
            results[arg] = variant_fixed(arg)
        elif arg == "rand":
            results[arg] = variant_rand()
        elif arg == "full":
            results[arg] = variant_full()
        elif arg == "algo":
            results[arg] = variant_algo()
        else:
            print(f"Unknown variant: {arg}  (valid: 1 2 3 4 5 rand full algo all)")

    failed = [k for k, v in results.items() if not v]
    if failed:
        print(f"\nFAILED: {failed}")
        sys.exit(1)
    print(f"\nAll {len(results)} variant(s) passed.")


if __name__ == "__main__":
    main()
