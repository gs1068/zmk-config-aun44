"""Mac の画面上のカーソルの動きを測り、レポートの間隔と 1 回の移動量をまとめる（macOS 専用）。

task cursor                  # 30 秒測る。その間ボールを転がす
task cursor -- --seconds 60
"""

from __future__ import annotations

import argparse
import math
import statistics
import time
from dataclasses import dataclass

import Quartz

POLL_S = 0.001
MOVING_GAP_MS = 100
STALL_MS = 30
ONE_POINT = 1.5  # 斜めの 1 点は √2
HIST_WIDTH = 60
BINS_MS = (5, 10, 15, 20, 30, 50, MOVING_GAP_MS)


@dataclass(frozen=True)
class Step:
    gap_ms: float
    dist: float


def cursor() -> tuple[float, float]:
    p = Quartz.CGEventGetLocation(Quartz.CGEventCreate(None))
    return p.x, p.y


def record(seconds: float) -> list[Step]:
    steps: list[Step] = []
    last_pos = cursor()
    last_t = time.perf_counter()
    end = last_t + seconds
    while (now := time.perf_counter()) < end:
        pos = cursor()
        if pos != last_pos:
            steps.append(Step((now - last_t) * 1000, math.dist(pos, last_pos)))
            last_pos, last_t = pos, now
        time.sleep(POLL_S)
    return steps


def summarize(steps: list[Step]) -> None:
    moving = [s for s in steps if s.gap_ms < MOVING_GAP_MS]
    if not moving:
        print("動きが無い。ボールを転がしたか確かめる")
        return
    gaps = [s.gap_ms for s in moving]
    print(f"レポート {len(moving)} 回（手を止めた {len(steps) - len(moving)} 回は除く）")
    print(
        f"間隔 ms: 中央 {statistics.median(gaps):.1f}  "
        f"平均 {statistics.mean(gaps):.1f}  "
        f"レート {1000 / statistics.mean(gaps):.0f} 回/秒"
    )
    lo = 0
    for hi in BINS_MS:
        n = sum(lo <= g < hi for g in gaps)
        print(f"  {lo:3d}〜{hi:3d} ms {n:5d}  {'#' * round(HIST_WIDTH * n / len(gaps))}")
        lo = hi
    stalls = [g for g in gaps if g >= STALL_MS]
    print(f"止まり（{STALL_MS} ms 以上）: {len(stalls)} 回 / {100 * len(stalls) / len(gaps):.1f}%")
    dists = [s.dist for s in moving]
    one_point = 100 * sum(d <= ONE_POINT for d in dists) / len(dists)
    print(
        f"1 回の移動 点: 中央 {statistics.median(dists):.1f}  "
        f"最大 {max(dists):.0f}  1 点だけ {one_point:.0f}%"
    )


def main() -> None:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("--seconds", type=float, default=30, help="測る秒数")
    args = ap.parse_args()
    print(f"{args.seconds:.0f} 秒測る。ボールを転がす", flush=True)
    summarize(record(args.seconds))


if __name__ == "__main__":
    main()
