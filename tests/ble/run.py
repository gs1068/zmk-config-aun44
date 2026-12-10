"""BabbleSim で左右を BLE で繋ぎ、ログをスナップショットと照合する。"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import IO

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from west_env import plain_zephyr_modules

HERE = Path(__file__).resolve().parent
MODULE = HERE.parents[1]
ZMK_APP = Path(os.environ.get("ZMK_APP", "/ws/zmk/app"))
BSIM_OUT = Path(os.environ["BSIM_OUT_PATH"])
# Zephyr の FindBabbleSim がビルドのたびに見る。初回だけ渡すと 2 回目以降に落ちる。
os.environ.setdefault("BSIM_COMPONENTS_PATH", str(BSIM_OUT / "components"))
BUILD = Path(os.environ.get("TEST_BUILD_DIR", "/ws/build/tests"))

ROLES = ("central", "peripheral")
HOST = "host"
SIM_LENGTH_US = 45_000_000
"""最後の出来事は 38 秒目ごろのディープスリープ。"""

TIME = re.compile(r"^d_(\d+): @(\d\d):(\d\d):(\d\d)\.(\d{6})")


@dataclass(frozen=True)
class Case:
    path: Path

    @property
    def name(self) -> str:
        return self.path.name

    def exe(self, role: str) -> Path:
        return BUILD / self.name / role / "zephyr" / "zmk.exe"

    def host_args(self) -> list[str] | None:
        args = self.path / "host.args"
        return args.read_text().split() if args.exists() else None


def _west(args: list[str], out: IO[str]) -> subprocess.CompletedProcess[str]:
    """west はワークスペースの中でしか build を知らない。ZMK の app/ から呼ぶ。"""
    return subprocess.run(
        args, stdout=out, stderr=subprocess.STDOUT, cwd=ZMK_APP, text=True, check=False
    )


def host_exe() -> Path:
    return BUILD / HOST / "zephyr" / "zephyr.exe"


def build_host() -> None:
    log = BUILD / f"build-{HOST}.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    args = ["west", "build", "-p", "always", "-d", str(BUILD / HOST), "-b", "nrf52_bsim",
            str(ZMK_APP / "tests" / "ble" / "central"),
            "--", f"-DZEPHYR_MODULES={plain_zephyr_modules()}"]  # fmt: skip
    with log.open("w") as out:
        if _west(args, out).returncode != 0:
            sys.exit(f"FAILED: パソコン役がビルドできない（{log}）")


def build(case: Case, role: str) -> None:
    args = [
        "west", "build", "-p", "always",
        "-d", str(BUILD / case.name / role),
        # キーの模擬（kscan-mock）は ZMK のテスト用のボードの派生にある
        "-b", "nrf52_bsim//zmk_test_mock", str(ZMK_APP),
        "--",
        f"-DZMK_CONFIG={case.path}",
        f"-DZMK_EXTRA_MODULES={MODULE}",
    ]  # fmt: skip
    for suffix, var in ((".conf", "EXTRA_CONF_FILE"), (".overlay", "EXTRA_DTC_OVERLAY_FILE")):
        extra = case.path / f"{role}{suffix}"
        if extra.exists():
            args.append(f"-D{var}={extra}")
    log = BUILD / case.name / f"build-{role}.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    with log.open("w") as out:
        if _west(args, out).returncode != 0:
            sys.exit(f"FAILED: {case.name} の {role} がビルドできない（{log}）")


def simulate(case: Case) -> list[str]:
    sim_id = f"aun44_{case.name}"
    commands = {role: [str(case.exe(role))] for role in ROLES}
    host_args = case.host_args()
    if host_args is not None:
        commands[HOST] = [str(host_exe()), *host_args]

    # 出力はファイルへ。パイプにすると画面の絵でバッファが詰まり、模擬ごと止まる。
    logs = [BUILD / case.name / f"{role}.log" for role in commands]
    devices = []
    for number, (command, log) in enumerate(zip(commands.values(), logs, strict=True)):
        with log.open("w") as out:
            devices.append(
                subprocess.Popen(
                    [*command, f"-s={sim_id}", f"-d={number}"],
                    stdout=out,
                    stderr=subprocess.STDOUT,
                )
            )
    phy = subprocess.run(  # noqa: PLW1510 終了コードは下で読む
        ["./bs_2G4_phy_v1", f"-s={sim_id}", f"-D={len(devices)}", f"-sim_length={SIM_LENGTH_US}"],
        cwd=BSIM_OUT / "bin",
        capture_output=True,
        text=True,
    )
    crashed = [log.name for device, log in zip(devices, logs, strict=True) if device.wait() != 0]
    if crashed:
        sys.exit(f"FAILED: {case.name} の模擬の機器が異常終了した（{', '.join(crashed)}）")
    if phy.returncode != 0:
        sys.exit(f"FAILED: {case.name} の電波の模擬が落ちた\n{phy.stdout}{phy.stderr}")

    lines = [line for log in logs for line in log.read_text().splitlines()]
    return sorted(lines, key=_sim_time)


def _sim_time(line: str) -> tuple[int, int]:
    match = TIME.match(line)
    if match is None:
        return (sys.maxsize, 0)
    device, h, m, s, us = (int(g) for g in match.groups())
    return ((h * 60 + m) * 60 + s) * 1_000_000 + us, device


def run(case: Case, accept: bool) -> bool:
    for role in ROLES:
        build(case, role)
    if case.host_args() is not None:
        build_host()
    lines = simulate(case)

    merged = BUILD / case.name / "merged.log"
    merged.write_text("\n".join(lines) + "\n")
    filtered = subprocess.run(
        ["sed", "-E", "-n", "-f", str(case.path / "events.patterns"), str(merged)],
        capture_output=True,
        text=True,
        check=True,
    ).stdout
    (BUILD / case.name / "filtered.log").write_text(filtered)

    snapshot = case.path / "snapshot.log"
    if accept:
        snapshot.write_text(filtered)
        print(f"ACCEPTED: {case.name}")
        return True
    expected = snapshot.read_text() if snapshot.exists() else ""
    if filtered == expected:
        print(f"PASS: {case.name}")
        return True
    diff = subprocess.run(  # noqa: PLW1510 diff は差があると 1 を返す
        ["diff", "-u", str(snapshot), str(BUILD / case.name / "filtered.log")],
        capture_output=True,
        text=True,
    ).stdout
    print(f"FAILED: {case.name}\n{diff}")
    return False


def main() -> None:
    parser = argparse.ArgumentParser(
        description="BabbleSim で左右を繋いでスナップショットと照合する"
    )
    parser.add_argument("cases", nargs="*", help="テストケースの名前。省略で全部")
    parser.add_argument("--accept", action="store_true", help="結果をスナップショットに書く")
    args = parser.parse_args()

    names = args.cases or sorted(p.name for p in HERE.iterdir() if (p / "events.patterns").exists())
    if shutil.which("west") is None:
        sys.exit("west が無い。コンテナの中で動かす（task test）")
    results = [run(Case(HERE / name), args.accept) for name in names]
    sys.exit(0 if all(results) else 1)


if __name__ == "__main__":
    main()
