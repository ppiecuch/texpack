#!/usr/bin/env python3
"""
texpack test script

Usage:
    python test.py [variant ...]

Variants:
    1-5           fixed sizes: 5, 15, 30, 50, 80 sprites
    rand          random subset (20 sprites, reproducible seed)
    full          all sprites in data/
    algo          one variant per algorithm (1-4) using all sprites
    single_page   default mode — no -W/-H, expects exactly 1 atlas
    constrained_w -W 2048 only, single-page, expects 1 atlas
    constrained_h -H 2048 only, single-page, expects 1 atlas
    multi_page    -W 256 -H 256, small bin, expects > 1 atlas
    scale_to_fit  -W 512 -H 512 --scale-to-fit, expects 1 atlas
    pow2          power-of-two dimensions (no -n), single-page
    all           run every variant above

Output goes to tests/output/<variant>/.

Examples:
    python test.py full
    python test.py single_page scale_to_fit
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


def run(
    name: str,
    sprites: list[Path],
    algo: int | None = None,
    extra_args: list[str] | None = None,
    expected_atlas_count: int | None = None,
    expected_atlas_count_gt: int | None = None,
):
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

    ok = result.returncode == 0
    if not ok:
        print(f"  ERROR (exit {result.returncode})")
        if result.stderr:
            print(result.stderr[:400])
        return False

    atlases = sorted(out_subdir.glob("atlas*.png"))
    print(f"  -> {len(atlases)} atlas(es) in {out_subdir.relative_to(SCRIPT_DIR)}")

    if expected_atlas_count is not None and len(atlases) != expected_atlas_count:
        print(f"  FAIL: expected {expected_atlas_count} atlas(es), got {len(atlases)}")
        ok = False
    if expected_atlas_count_gt is not None and len(atlases) <= expected_atlas_count_gt:
        print(f"  FAIL: expected > {expected_atlas_count_gt} atlas(es), got {len(atlases)}")
        ok = False
    return ok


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


def variant_single_page():
    """No -W/-H: single-page mode, auto bin size — must produce exactly 1 atlas."""
    sprites = all_sprites()
    return run("single_page", sprites, algo=None,
               extra_args=["-n"],  # native size so we can observe actual dims
               expected_atlas_count=1)


def variant_constrained_w():
    """Only -W given: single-page, fixed width, find min height."""
    sprites = all_sprites()
    return run("constrained_w", sprites, algo=None,
               extra_args=["-W2048", "-n"],
               expected_atlas_count=1)


def variant_constrained_h():
    """Only -H given: single-page, find min width within height constraint."""
    sprites = all_sprites()
    return run("constrained_h", sprites, algo=None,
               extra_args=["-H2048", "-n"],
               expected_atlas_count=1)


def variant_multi_page():
    """Both -W and -H: multi-page mode. Small bin forces overflow to 2+ atlases."""
    sprites = all_sprites()
    return run("multi_page", sprites, algo=None,
               extra_args=["-W256", "-H256", "-n"],
               expected_atlas_count_gt=1)


def variant_scale_to_fit():
    """Both -W and -H with --scale-to-fit: sprites scaled down, single atlas."""
    sprites = all_sprites()
    return run("scale_to_fit", sprites, algo=None,
               extra_args=["-W512", "-H512", "--scale-to-fit"],
               expected_atlas_count=1)


def variant_pow2():
    """Default single-page mode with power-of-two dimensions (no -n flag)."""
    sprites = all_sprites()
    return run("pow2", sprites, algo=None,
               expected_atlas_count=1)


def main():
    if not TEXPACK.exists():
        sys.exit(f"texpack not found at {TEXPACK}")
    if not DATA_DIR.exists():
        sys.exit(f"data/ dir not found at {DATA_DIR}")

    args = sys.argv[1:] or ["all"]

    MODE_VARIANTS = ["single_page", "constrained_w", "constrained_h",
                     "multi_page", "scale_to_fit", "pow2"]

    if "all" in args:
        args = list(VARIANT_SIZES.keys()) + ["rand", "full", "algo"] + MODE_VARIANTS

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
        elif arg == "single_page":
            results[arg] = variant_single_page()
        elif arg == "constrained_w":
            results[arg] = variant_constrained_w()
        elif arg == "constrained_h":
            results[arg] = variant_constrained_h()
        elif arg == "multi_page":
            results[arg] = variant_multi_page()
        elif arg == "scale_to_fit":
            results[arg] = variant_scale_to_fit()
        elif arg == "pow2":
            results[arg] = variant_pow2()
        else:
            valid = "1 2 3 4 5 rand full algo single_page constrained_w constrained_h multi_page scale_to_fit pow2 all"
            print(f"Unknown variant: {arg}  (valid: {valid})")

    failed = [k for k, v in results.items() if not v]
    if failed:
        print(f"\nFAILED: {failed}")
        sys.exit(1)
    print(f"\nAll {len(results)} variant(s) passed.")


if __name__ == "__main__":
    main()
