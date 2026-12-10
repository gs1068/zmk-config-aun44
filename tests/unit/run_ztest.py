"""C の計算のテスト（ztest）を PC の上（native_sim）で組んで走らせる。"""

from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from west_env import ZMK_APP, plain_zephyr_modules

HERE = Path(__file__).resolve().parent
BUILD = Path(os.environ.get("TEST_BUILD_DIR", "/ws/build/tests")) / "unit"
BOARD = "native_sim/native/64"
PASSED = "PROJECT EXECUTION SUCCESSFUL"


def cases() -> list[Path]:
    return sorted(p for p in HERE.iterdir() if (p / "CMakeLists.txt").exists())


def run(case: Path, modules: str) -> bool:
    build = BUILD / case.name
    build.mkdir(parents=True, exist_ok=True)
    log = build.with_suffix(".log")
    args = ["west", "build", "-p", "always", "-b", BOARD, "-d", str(build), str(case),
            "--", f"-DZEPHYR_MODULES={modules}"]  # fmt: skip
    with log.open("w") as out:
        if subprocess.run(
            args, stdout=out, stderr=subprocess.STDOUT, cwd=ZMK_APP, check=False
        ).returncode:
            print(f"FAILED: {case.name} が組めない（{log}）")
            return False
    result = subprocess.run(
        [str(build / "zephyr" / "zephyr.exe")], capture_output=True, text=True, check=False
    )
    print(result.stdout)
    ok = PASSED in result.stdout
    print(f"{'PASS' if ok else 'FAILED'}: {case.name}")
    return ok


def main() -> None:
    modules = plain_zephyr_modules()
    results = [run(case, modules) for case in cases()]
    if not results or not all(results):
        sys.exit(1)


if __name__ == "__main__":
    main()
