"""計測用のファーム（task build:diag -- ball）のログから、ボールのセンサーの読みをまとめる。

task ball                  # 60 秒測る。その間ボールを転がす
task ball -- --seconds 90
"""

from __future__ import annotations

import argparse
import math
import re
import time
from dataclasses import dataclass
from itertools import pairwise
from pathlib import Path

import usb_log

LINE = re.compile(r"\[(\d+):(\d+):(\d+)\.(\d+),(\d+)\].*x=\s*(-?\d+)\s+y=\s*(-?\d+)")
STROKE_GAP_MS = 250
READ_MS = 15  # src/paw3222.c が読む間隔と同じ
HOLE_MS = READ_MS * 2.5
MIN_READS = 3
LIMIT_8BIT = 127
MS_PER_S = 1000
S_PER_MIN = 60
MIN_PER_H = 60


@dataclass(frozen=True)
class Read:
    ms: float
    x: int
    y: int

    @property
    def peak(self) -> int:
        return max(abs(self.x), abs(self.y))


def parse(line: str) -> Read | None:
    m = LINE.search(line)
    if m is None:
        return None
    h, minutes, s, ms, us, x, y = (int(g) for g in m.groups())
    seconds = (h * MIN_PER_H + minutes) * S_PER_MIN + s
    return Read(seconds * MS_PER_S + ms + us / MS_PER_S, x, y)


def record(port: str, seconds: float) -> list[Read]:
    reads: list[Read] = []
    end = time.monotonic() + seconds
    for line in usb_log.lines(port):
        if time.monotonic() >= end:
            break
        if (r := parse(line)) is not None:
            reads.append(r)
    return reads


def strokes(reads: list[Read]) -> list[list[Read]]:
    out: list[list[Read]] = [[reads[0]]]
    for prev, cur in pairwise(reads):
        if cur.ms - prev.ms > STROKE_GAP_MS:
            out.append([])
        out[-1].append(cur)
    return [s for s in out if len(s) >= MIN_READS]


def summarize(reads: list[Read]) -> None:
    if not reads:
        print("読みが無い。ボールを転がしたか、計測用のファームを焼いたか確かめる")
        return
    stuck = sum(1 for r in reads if r.peak >= LIMIT_8BIT)
    print(f"読み {len(reads)} 回・1 回の最大 {max(r.peak for r in reads)}")
    print(f"{LIMIT_8BIT} に張り付いた読み {stuck} 回")
    print()
    print(" 番  開始[s]  長さ[ms]  読み   合計x   合計y   道のり   最大  抜け")
    for i, s in enumerate(strokes(reads), 1):
        x = sum(r.x for r in s)
        y = sum(r.y for r in s)
        holes = sum(1 for a, b in pairwise(s) if b.ms - a.ms > HOLE_MS)
        print(
            f"{i:3d} {s[0].ms / MS_PER_S:8.2f} {s[-1].ms - s[0].ms:9.0f} {len(s):5d} "
            f"{x:7d} {y:7d} {math.hypot(x, y):8.0f} {max(r.peak for r in s):6d} {holes:5d}"
        )


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    ap.add_argument("--seconds", type=float, default=60, help="測る時間")
    ap.add_argument("--port", help="USB の口（既定は 1 つだけ見えているもの）")
    ap.add_argument("--csv", type=Path, help="読みを 1 行ずつ書き出す先")
    args = ap.parse_args()
    reads = record(args.port or usb_log.find_port(), args.seconds)
    if args.csv is not None:
        args.csv.write_text("ms,x,y\n" + "".join(f"{r.ms},{r.x},{r.y}\n" for r in reads))
    summarize(reads)


if __name__ == "__main__":
    main()
