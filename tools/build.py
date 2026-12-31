"""ファームを Docker の中で組み、組んだ結果を検査する。

task build                          # build.yaml の全部
task build -- aun44_left aun44_right_NO_niceview
task build:diag -- ball             # 計測用（RIGHT=aun44_right_main で右の配列を選ぶ）
"""

from __future__ import annotations

import argparse
import re
import shlex
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build"
BUILD_YAML = ROOT / "build.yaml"

# Taskfile の RUN と揃える
WS = "/ws"
SRC = "/src"
DOCKER_OUT = "/out"

MERGED_CONF = re.compile(rf"^Merged configuration '{SRC}/([^']+)'", re.M)
SETTING = re.compile(r"^(CONFIG_\w+)=(.*)$", re.M)
CMAKE_SETTING = re.compile(r"^-D(CONFIG_\w+)=(.*)$")
UNSET = re.compile(r"^# (CONFIG_\w+) is not set$", re.M)
OFF = "n"
CDC_ACM_NODE = re.compile(r'compatible = "zephyr,cdc-acm-uart";(.*?)\n\t*\};', re.S)
MAX_USB_PORTS = 1


@dataclass(frozen=True)
class Target:
    name: str
    shield: str
    board: str
    snippets: tuple[str, ...] = ()
    cmake_args: tuple[str, ...] = ()
    # スニペットが入れ直してよい設定。 .conf の値と違っても落とさない
    overridden: tuple[str, ...] = ()


@dataclass(frozen=True)
class Requires:
    when: str
    then: str
    why: str


@dataclass(frozen=True)
class Forbids:
    when: str
    then: str
    why: str


REQUIRES = (
    Requires(
        "CONFIG_ZMK_RUNTIME_SENSOR_ROTATE",
        "CONFIG_ZMK_BEHAVIOR_LOCAL_IDS_IN_BINDINGS",
        "DYA Studio で変えたエンコーダーの割り当てを番号から引き直す。無いと回しても何も起きない",
    ),
    Requires(
        "CONFIG_AUN44_CHARGE_STATE",
        "CONFIG_ZMK_INPUT_SPLIT",
        "左の充電の状態を右へ中継する。無いと組めるのに右の画面に左の充電が出ない",
    ),
)

FORBIDS = (
    Forbids(
        "CONFIG_ZMK_STUDIO",
        "CONFIG_ZMK_STUDIO_LOCKING",
        "ロックが入ると &studio_unlock を押すまで編集できない。キットの購入者に踏ませない",
    ),
    Forbids(
        "CONFIG_PAW3222",
        "CONFIG_PM_DEVICE_RUNTIME",
        "ZMK は runtime PM のデバイスを寝る前に止めない。PAW3222 が Power down にならない",
    ),
)


APPLE_MIN_INTERVAL_MS = 15
APPLE_MIN_SPREAD_MS = 15
APPLE_MAX_LATENCY = 30
APPLE_MAX_QUIET_MS = 2000
APPLE_MAX_TIMEOUT_MS = 6000


def host_link(values: dict[str, str]) -> list[str]:
    """パソコンへ頼む接続の条件を Apple の決まり（Accessory Design Guidelines の BLE の章）で見る。
    外れると macOS に断られうる。"""
    if values.get("CONFIG_BT_GAP_AUTO_UPDATE_CONN_PARAMS") != "y":
        return []
    if values.get("CONFIG_ZMK_SPLIT") == "y" and values.get("CONFIG_ZMK_SPLIT_ROLE_CENTRAL") != "y":
        return []
    lo = int(values["CONFIG_BT_PERIPHERAL_PREF_MIN_INT"]) * 1.25
    hi = int(values["CONFIG_BT_PERIPHERAL_PREF_MAX_INT"]) * 1.25
    latency = int(values["CONFIG_BT_PERIPHERAL_PREF_LATENCY"])
    timeout = int(values["CONFIG_BT_PERIPHERAL_PREF_TIMEOUT"]) * 10
    quiet = hi * (latency + 1)
    spread = lo + APPLE_MIN_SPREAD_MS <= hi or lo == hi == APPLE_MIN_INTERVAL_MS
    rules = (
        (lo >= APPLE_MIN_INTERVAL_MS, f"最短の間隔 {lo} ms は 15 ms 以上"),
        (spread, f"最長の間隔 {hi} ms は最短 + 15 ms 以上"),
        (latency <= APPLE_MAX_LATENCY, f"休める回数 {latency} は 30 まで"),
        (quiet <= APPLE_MAX_QUIET_MS, f"最長の間隔 ×（休める回数 + 1）= {quiet} ms は 2 s まで"),
        (
            quiet * 3 < timeout <= APPLE_MAX_TIMEOUT_MS,
            f"監視の時間 {timeout} ms は 3 × {quiet} ms より長く 6 s まで",
        ),
    )
    head = "パソコンへの接続の条件が Apple の決まりから外れる"
    return [f"{head}: {why}" for ok, why in rules if not ok]


@dataclass(frozen=True)
class Diag:
    name: str
    left: bool = False
    kconfig: tuple[str, ...] = ()
    overlays: tuple[str, ...] = field(default=())
    overrides: tuple[str, ...] = ()

    def target(self, right: str, board: str) -> Target:
        shield = "aun44_left" if self.left else right
        args = tuple(f"-D{k}=y" for k in self.kconfig) + tuple(f"-D{o}" for o in self.overrides)
        if self.overlays:
            files = ";".join(f"{SRC}/{o}" for o in self.overlays)
            args += (f"-DEXTRA_DTC_OVERLAY_FILE={files}",)
        # 本番の .conf が切っている CONSOLE を、スニペットが入れる
        return Target(
            f"aun44_{self.name}",
            shield,
            board,
            ("zmk-usb-logging",),
            args,
            overridden=("CONFIG_CONSOLE", *(o.split("=")[0] for o in self.overrides)),
        )


DIAG = {
    d.name: d
    for d in (
        Diag(
            "left_trace",
            left=True,
            kconfig=("CONFIG_AUN44_CHARGE_TRACE",),
            overlays=("tools/diag/left_log.overlay",),
        ),
        Diag("right_trace", kconfig=("CONFIG_AUN44_CHARGE_TRACE",)),
        Diag("right_sleep", kconfig=("CONFIG_AUN44_SLEEP_TRACE",)),
        Diag(
            "left_sleep",
            left=True,
            kconfig=("CONFIG_AUN44_SLEEP_TRACE",),
            overlays=("tools/diag/left_log.overlay",),
        ),
        Diag(
            "right_idle",
            kconfig=("CONFIG_AUN44_SLEEP_TRACE", "CONFIG_AUN44_SPLIT_IDLE_ON_USB"),
        ),
        Diag(
            "right_wake",
            kconfig=("CONFIG_AUN44_SLEEP_TRACE",),
            overrides=("CONFIG_ZMK_IDLE_SLEEP_TIMEOUT=60000",),
        ),
        Diag("right_ball"),
        # 完全に眠らせず、重ねずに置いて残量の減りを見る（眠るまでの間の電流の目安）
        Diag(
            "right_drain",
            overrides=(
                "CONFIG_ZMK_IDLE_SLEEP_TIMEOUT=43200000",
                "CONFIG_ZMK_DISPLAY_TICK_PERIOD_MS=20",
            ),
        ),
        Diag(
            "left_drain",
            left=True,
            overlays=("tools/diag/left_log.overlay",),
            overrides=("CONFIG_ZMK_IDLE_SLEEP_TIMEOUT=43200000",),
        ),
    )
}
DIAG_GROUPS = {
    "trace": ("left_trace", "right_trace"),
    "ball": ("right_ball",),
    "sleep": ("right_sleep", "left_sleep"),
    "idle": ("right_idle",),
    "wake": ("right_wake",),
    "drain": ("right_drain", "left_drain"),
}


def production_targets() -> list[Target]:
    matrix = yaml.safe_load(BUILD_YAML.read_text(encoding="utf-8"))
    targets = []
    for entry in matrix["include"]:
        snippet = entry.get("snippet")
        targets.append(
            Target(
                name=entry.get("artifact-name", entry["shield"]),
                shield=entry["shield"],
                board=entry["board"],
                snippets=(snippet,) if snippet else (),
                cmake_args=tuple(shlex.split(entry.get("cmake-args", ""))),
            )
        )
    return targets


def west_command(t: Target) -> str:
    snippets = " ".join(f"-S {s}" for s in t.snippets)
    return " ".join(
        [
            f"west build -p -s zmk/app -d {WS}/build/{t.name} -b {t.board} {snippets}",
            f"-- -DZMK_CONFIG={SRC}/config -DSHIELD={t.shield} -DZMK_EXTRA_MODULES={SRC}",
            # overlay を 2 つ以上渡すと区切りの ; がシェルに解釈される
            *(shlex.quote(arg) for arg in t.cmake_args),
        ]
    )


def build(t: Target, image: str, volume: str) -> Path:
    log = f"{DOCKER_OUT}/{t.name}.log"
    script = " && ".join(
        [
            f"cd {WS}",
            "west zephyr-export > /dev/null",
            f"{west_command(t)} > {log} 2>&1",
            f"cp {WS}/build/{t.name}/zephyr/zmk.uf2 {DOCKER_OUT}/{t.name}.uf2",
            f"cp {WS}/build/{t.name}/zephyr/zmk.elf {DOCKER_OUT}/{t.name}.elf",
            f"cp {WS}/build/{t.name}/zephyr/.config {DOCKER_OUT}/{t.name}.config",
            f"cp {WS}/build/{t.name}/zephyr/zephyr.dts {DOCKER_OUT}/{t.name}.dts",
        ]
    )
    cmd = ["docker", "run", "--rm", "-v", f"{volume}:{WS}", "-v", f"{ROOT}:{SRC}"]
    cmd += ["-v", f"{OUT}:{DOCKER_OUT}", image, "bash", "-euc", script]
    print(f"== {t.name}", flush=True)
    if subprocess.run(cmd, check=False).returncode != 0:
        sys.exit(f"FAILED: {t.name} が組めない（build/{t.name}.log）")
    return OUT / t.name


def written(t: Target, log: str) -> dict[str, str]:
    values: dict[str, str] = {}
    for rel in MERGED_CONF.findall(log):
        values.update(SETTING.findall((ROOT / rel).read_text(encoding="utf-8")))
    for arg in t.cmake_args:
        if m := CMAKE_SETTING.match(arg):
            values[m[1]] = m[2]
    return {name: value.strip() for name, value in values.items()}


def built(config: str) -> dict[str, str]:
    values = dict(SETTING.findall(config))
    values.update((name, OFF) for name in UNSET.findall(config))
    return values


def dropped(wanted: dict[str, str], got: dict[str, str], allowed: tuple[str, ...]) -> list[str]:
    """n を書いた設定は、依存で消えて無いのも n とみなす。"""
    return [
        f"{name} を {value} にしたが、組んだ結果は {got.get(name, '無い')}"
        "（依存が足りないか名前の誤り）"
        for name, value in wanted.items()
        if got.get(name, OFF) != value and name not in allowed
    ]


def enabled(config: str) -> set[str]:
    return {m[1] for m in re.finditer(r"^(CONFIG_\w+)=y$", config, re.M)}


def inspect(t: Target, base: Path) -> list[str]:
    log = base.with_suffix(".log").read_text(encoding="utf-8")
    config = base.with_suffix(".config").read_text(encoding="utf-8")
    problems = dropped(written(t, log), built(config), t.overridden)
    ports = sum(
        'status = "disabled"' not in node
        for node in CDC_ACM_NODE.findall(base.with_suffix(".dts").read_text(encoding="utf-8"))
    )
    if ports > MAX_USB_PORTS:
        problems.append(
            f"USB の口が {ports} 個ある（{MAX_USB_PORTS} 個まで）: 接続の一覧に同じ名前が並ぶ"
        )
    problems += host_link(built(config))
    on = enabled(config)
    problems += [
        f"{r.when} には {r.then} が要る: {r.why}"
        for r in REQUIRES
        if r.when in on and r.then not in on
    ]
    problems += [
        f"{f.when} と {f.then} を一緒に入れない: {f.why}"
        for f in FORBIDS
        if f.when in on and f.then in on
    ]
    return [f"{t.name}: {p}" for p in problems]


def the_board(targets: list[Target]) -> str:
    boards = {t.board for t in targets}
    if len(boards) != 1:
        sys.exit(f"build.yaml のボードが 1 種類でない: {', '.join(sorted(boards))}")
    return boards.pop()


def select(names: list[str], right: str, diag: bool) -> list[Target]:
    targets = production_targets()
    if diag:
        unknown = set(names) - set(DIAG_GROUPS)
        if unknown:
            sys.exit(f"計測用に無い: {', '.join(sorted(unknown))}（{', '.join(DIAG_GROUPS)}）")
        board = the_board(targets)
        wanted = [d for n in names or list(DIAG_GROUPS) for d in DIAG_GROUPS[n]]
        return [DIAG[n].target(right, board) for n in wanted]
    unknown = set(names) - {t.name for t in targets}
    if unknown:
        sys.exit(f"build.yaml に無い: {', '.join(sorted(unknown))}")
    return [t for t in targets if not names or t.name in names]


def main() -> None:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("names", nargs="*", help="組む名前（省略で全部）")
    ap.add_argument("--image", required=True)
    ap.add_argument("--volume", required=True)
    ap.add_argument("--diag", action="store_true", help=f"計測用を組む（{', '.join(DIAG_GROUPS)}）")
    ap.add_argument("--right", default="aun44_right", help="計測用の右の配列")
    args = ap.parse_args()

    OUT.mkdir(exist_ok=True)
    problems: list[str] = []
    for t in select(args.names, args.right, args.diag):
        problems += inspect(t, build(t, args.image, args.volume))
    if problems:
        sys.exit("\n".join(["FAILED: 組めたが設定に問題がある", *problems]))


if __name__ == "__main__":
    main()
