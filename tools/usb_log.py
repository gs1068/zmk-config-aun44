"""計測用のファーム（zmk-usb-logging）の USB のログを読む。 task ball が使う。"""

from __future__ import annotations

import sys
from collections.abc import Iterator
from pathlib import Path

import serial

MEASURE_DIR = Path(__file__).resolve().parents[1] / "build" / "measure"

PORT_GLOB = "cu.usbmodem*"
PORT_DIR = Path("/dev")
BAUD = 115200
TIMEOUT_S = 1


def find_port() -> str:
    ports = sorted(str(p) for p in PORT_DIR.glob(PORT_GLOB))
    if not ports:
        sys.exit(f"USB の口が見つからない（{PORT_DIR / PORT_GLOB}）。計測用のファームを焼いて繋ぐ")
    if len(ports) > 1:
        sys.exit(f"USB の口が複数ある。--port で選ぶ: {', '.join(ports)}")
    return ports[0]


def lines(port: str) -> Iterator[str]:
    with serial.Serial(port, BAUD, timeout=TIMEOUT_S) as ser:
        while True:
            yield ser.readline().decode(errors="replace")
