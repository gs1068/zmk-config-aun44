"""USB で挿した XIAO に、右か左かを見分けて合う UF2 を書く。

task flash                                   # build/ の本番の版
task flash -- --right /tmp/x/aun44_right_input.uf2
"""

from __future__ import annotations

import argparse
import contextlib
import shutil
import sys
import time
from collections.abc import Callable
from pathlib import Path

import serial
from serial.tools import list_ports

ROOT = Path(__file__).resolve().parents[1]
RIGHT = ROOT / "build" / "aun44_right_WITH_niceview.uf2"
LEFT = ROOT / "build" / "aun44_left.uf2"

VOLUMES = Path("/Volumes")
BOOT = "XIAO-BOOT"
CURRENT = "CURRENT.UF2"
# 右にしか無いもの（画面のボールの表示と、ボールのセンサーの名前）。 1 語だと UF2 のブロックの境目で
# 割れるので複数で見る。 nice!view なしの右は画面の表示が無いので、センサーの名前で見分ける
RIGHT_MARKS = (b"SCROLL", b"POINT", b"trackball@0")

TOUCH_BAUD = 1200
BOOT_WAIT_S = 20.0
UNMOUNT_WAIT_S = 20.0
POLL_S = 0.5
SETTLE_S = 2.0


def boot_volumes() -> list[Path]:
    return sorted(VOLUMES.glob(f"{BOOT}*"))


def touch_all() -> int:
    ports = [p.device for p in list_ports.comports() if "usbmodem" in p.device]
    for device in ports:
        try:
            serial.Serial(device, TOUCH_BAUD).close()
        except serial.SerialException as e:
            print(f"  {device}: 開けない（{e}）")
    return len(ports)


def wait_for(cond: Callable[[], object], seconds: float) -> bool:
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        if cond():
            return True
        time.sleep(POLL_S)
    return False


def is_right(volume: Path) -> bool:
    data = (volume / CURRENT).read_bytes()
    return any(mark in data for mark in RIGHT_MARKS)


def flash(volume: Path, right: Path, left: Path) -> str:
    side, uf2 = ("右", right) if is_right(volume) else ("左", left)
    # 書き終えたブートローダーが再起動してボリュームが消え、cp がエラーを出す
    with contextlib.suppress(OSError):
        shutil.copyfile(uf2, volume / uf2.name)
    wait_for(lambda: not volume.exists(), UNMOUNT_WAIT_S)
    return f"{side}に {uf2.name} を書いた"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--right", type=Path, default=RIGHT, help="右に書く UF2")
    parser.add_argument("--left", type=Path, default=LEFT, help="左に書く UF2")
    args = parser.parse_args()
    for uf2 in (args.right, args.left):
        if not uf2.exists():
            sys.exit(f"{uf2} が無い（task build）")

    if not boot_volumes():
        if touch_all() == 0:
            sys.exit("XIAO が見えない。 USB で挿す")
        if not wait_for(boot_volumes, BOOT_WAIT_S):
            sys.exit(
                "ブートローダーに入らない。 古いファームなら、リセットを 2 回押してからもう一度"
            )
    time.sleep(SETTLE_S)
    for volume in boot_volumes():
        print(flash(volume, args.right, args.left))


if __name__ == "__main__":
    main()
