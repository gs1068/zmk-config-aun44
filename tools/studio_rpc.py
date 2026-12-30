"""ZMK Studio の RPC を USB か無線（BLE）で 1 回だけ呼ぶ（macOS 専用）。 枠と protobuf は手で組む。

パソコンにつながっている aun44 を探し、custom の口に名前で届ける。
"""

from __future__ import annotations

import time
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

SOF, ESC, EOF = 0xAB, 0xAC, 0xAD
"""zmk/app/src/studio/msg_framing.h"""
SERVICE = "00000000-0196-6107-c967-c5cfb1c2482a"
RPC_CHAR = "00000001-0196-6107-c967-c5cfb1c2482a"
"""zmk/app/src/studio/uuid.h"""
KEYBOARD_NAME = "aun44"
SERIAL_DIR = "/dev"
SERIAL_PORTS = "cu.usbmodem*"
SERIAL_RETRY_S = 2.0

WIRE_VARINT, WIRE_BYTES = 0, 2
REQ_ID, REQ_CUSTOM = 1, 100
"""zmk.studio.Request"""
CUSTOM_LIST, CUSTOM_CALL = 1, 2
"""zmk.custom.Request"""
CALL_INDEX, CALL_PAYLOAD = 1, 2
RESP_REQUEST = 1
"""zmk.studio.Response.request_response"""
LIST_SUBSYSTEMS = 1
INFO_INDEX, INFO_ID = 1, 2
VARINT_MORE = 0x80
VARINT_BITS = 7


def frame(data: bytes) -> bytes:
    out = bytearray([SOF])
    for b in data:
        if b in (SOF, ESC, EOF):
            out.append(ESC)
        out.append(b)
    out.append(EOF)
    return bytes(out)


def unframe(stream: bytes) -> list[bytes]:
    """届いた分から、閉じた枠の中身だけを返す。"""
    frames: list[bytes] = []
    cur: bytearray | None = None
    escaped = False
    for b in stream:
        if cur is None:
            if b == SOF:
                cur = bytearray()
        elif escaped:
            cur.append(b)
            escaped = False
        elif b == ESC:
            escaped = True
        elif b == EOF:
            frames.append(bytes(cur))
            cur = None
        else:
            cur.append(b)
    return frames


def varint(n: int) -> bytes:
    out = bytearray()
    while True:
        byte = n & (VARINT_MORE - 1)
        n >>= VARINT_BITS
        if n:
            out.append(byte | VARINT_MORE)
        else:
            out.append(byte)
            return bytes(out)


def key(number: int, wire: int) -> bytes:
    return varint(number << 3 | wire)


def field_varint(number: int, value: int) -> bytes:
    return key(number, WIRE_VARINT) + varint(value)


def field_bytes(number: int, value: bytes) -> bytes:
    return key(number, WIRE_BYTES) + varint(len(value)) + value


def fields(data: bytes) -> list[tuple[int, int | bytes]]:
    """protobuf を 1 段だけ読む。 varint と長さつきだけ（Studio の応答はこの 2 つ）。"""
    out: list[tuple[int, int | bytes]] = []
    i = 0
    while i < len(data):
        tag, i = _read_varint(data, i)
        number, wire = tag >> 3, tag & 7
        if wire == WIRE_VARINT:
            value, i = _read_varint(data, i)
            out.append((number, value))
        elif wire == WIRE_BYTES:
            size, i = _read_varint(data, i)
            out.append((number, data[i : i + size]))
            i += size
        else:
            msg = f"読めない型 {wire}"
            raise ValueError(msg)
    return out


def _read_varint(data: bytes, i: int) -> tuple[int, int]:
    value = shift = 0
    while True:
        b = data[i]
        i += 1
        value |= (b & (VARINT_MORE - 1)) << shift
        if not b & VARINT_MORE:
            return value, i
        shift += VARINT_BITS


def list_request(request_id: int) -> bytes:
    return field_varint(REQ_ID, request_id) + field_bytes(REQ_CUSTOM, field_bytes(CUSTOM_LIST, b""))


def call_request(request_id: int, index: int, payload: bytes) -> bytes:
    call = field_varint(CALL_INDEX, index) + field_bytes(CALL_PAYLOAD, payload)
    return field_varint(REQ_ID, request_id) + field_bytes(
        REQ_CUSTOM, field_bytes(CUSTOM_CALL, call)
    )


def _sub(data: bytes, number: int) -> bytes | None:
    return next((v for n, v in fields(data) if n == number and isinstance(v, bytes)), None)


def subsystem_index(response: bytes, identifier: str) -> int | None:
    """list_custom_subsystems の応答から、名前の口の番号を引く。"""
    rr = _sub(response, RESP_REQUEST)
    custom = _sub(rr, REQ_CUSTOM) if rr else None
    listing = _sub(custom, LIST_SUBSYSTEMS) if custom else None
    for n, info in fields(listing or b""):
        if n != LIST_SUBSYSTEMS or not isinstance(info, bytes):
            continue
        parsed = dict(fields(info))
        if parsed.get(INFO_ID) == identifier.encode():
            index = parsed.get(INFO_INDEX, 0)
            return index if isinstance(index, int) else None
    return None


def is_response(data: bytes) -> bool:
    return any(n == RESP_REQUEST for n, _ in fields(data))


@dataclass
class _Link:
    """CoreBluetooth の呼び戻しが書き込む状態。"""

    rx: bytearray = field(default_factory=bytearray)
    peripheral: Any = None
    char: Any = None
    ready: bool = False
    failed: str = ""


def _delegate(link: _Link) -> Any:  # noqa: ANN401, C901  PyObjC の型は無い・呼び戻しの数だけ数えられる
    """呼び戻しの名前は Objective-C のセレクタで決まっている（N802 は外してある）。"""
    import CoreBluetooth as CB  # noqa: N817, PLC0415  macOS だけにある
    from Foundation import NSObject  # noqa: PLC0415

    service, rpc = CB.CBUUID.UUIDWithString_(SERVICE), CB.CBUUID.UUIDWithString_(RPC_CHAR)

    class Delegate(NSObject):  # type: ignore[misc]
        def centralManagerDidUpdateState_(self, manager: Any) -> None:  # noqa: ANN401
            if manager.state() != CB.CBManagerStatePoweredOn:
                link.failed = "Bluetooth が使えない"
                return
            found = [
                p
                for p in manager.retrieveConnectedPeripheralsWithServices_([service])
                if (p.name() or "").startswith(KEYBOARD_NAME)
            ]
            if not found:
                link.failed = "aun44 がつながっていない"
                return
            link.peripheral = found[0]
            found[0].setDelegate_(self)
            manager.connectPeripheral_options_(found[0], None)

        def centralManager_didConnectPeripheral_(self, _m: Any, p: Any) -> None:  # noqa: ANN401
            p.discoverServices_([service])

        def centralManager_didFailToConnectPeripheral_error_(
            self,
            _m: Any,  # noqa: ANN401
            _p: Any,  # noqa: ANN401
            err: Any,  # noqa: ANN401
        ) -> None:
            link.failed = f"つながらない: {err}"

        def peripheral_didDiscoverServices_(self, p: Any, _err: Any) -> None:  # noqa: ANN401
            for s in p.services() or []:
                if s.UUID() == service:
                    p.discoverCharacteristics_forService_([rpc], s)
                    return
            link.failed = "Studio の RPC が無い"

        def peripheral_didDiscoverCharacteristicsForService_error_(
            self,
            p: Any,  # noqa: ANN401
            s: Any,  # noqa: ANN401
            _err: Any,  # noqa: ANN401
        ) -> None:
            for c in s.characteristics() or []:
                if c.UUID() == rpc:
                    link.char = c
                    p.setNotifyValue_forCharacteristic_(True, c)

        def peripheral_didUpdateNotificationStateForCharacteristic_error_(
            self,
            _p: Any,  # noqa: ANN401
            _c: Any,  # noqa: ANN401
            err: Any,  # noqa: ANN401
        ) -> None:
            if err is not None:
                link.failed = f"受けられない: {err}"
            else:
                link.ready = True

        def peripheral_didUpdateValueForCharacteristic_error_(
            self,
            _p: Any,  # noqa: ANN401
            c: Any,  # noqa: ANN401
            _err: Any,  # noqa: ANN401
        ) -> None:
            if c.value() is not None:
                link.rx.extend(bytes(c.value()))

    return Delegate.alloc().init()


class _Session:
    def __init__(self, timeout: float) -> None:
        import CoreBluetooth as CB  # noqa: N817, PLC0415

        self.link = _Link()
        self.deadline = time.monotonic() + timeout
        self.delegate = _delegate(self.link)
        self.manager = CB.CBCentralManager.alloc().initWithDelegate_queue_(self.delegate, None)
        self.write_type = CB.CBCharacteristicWriteWithResponse

    def run_until(self, done: Callable[[], bool]) -> None:
        from Foundation import NSDate, NSRunLoop  # noqa: PLC0415

        link = self.link
        while not done() and not link.failed:
            if time.monotonic() > self.deadline:
                link.failed = "時間切れ"
                break
            NSRunLoop.currentRunLoop().runUntilDate_(NSDate.dateWithTimeIntervalSinceNow_(0.05))
        if link.failed:
            raise RuntimeError(link.failed)

    def request(self, body: bytes) -> bytes:
        link = self.link
        link.rx.clear()
        link.peripheral.writeValue_forCharacteristic_type_(frame(body), link.char, self.write_type)

        def answers() -> list[bytes]:
            return [f for f in unframe(bytes(link.rx)) if is_response(f)]

        self.run_until(lambda: bool(answers()))
        return answers()[0]

    def close(self) -> None:
        if self.link.peripheral is not None:
            self.manager.cancelPeripheralConnection_(self.link.peripheral)


class _Serial:
    """USB のとき。 ZMK は RPC の通り道を出力先（USB か BLE）に合わせて 1 つだけ開く。"""

    def __init__(self, port: str, timeout: float) -> None:
        import serial  # noqa: PLC0415

        self.port = serial.Serial(port, 115200, timeout=0.1)
        self.deadline = time.monotonic() + timeout

    def request(self, body: bytes) -> bytes:
        """口を開いた直後の 1 通目は捨てられることがある。 答えが無ければ送り直す。"""
        self.port.reset_input_buffer()
        rx = bytearray()
        while time.monotonic() < self.deadline:
            self.port.write(frame(body))
            retry_at = min(time.monotonic() + SERIAL_RETRY_S, self.deadline)
            while time.monotonic() < retry_at:
                rx.extend(self.port.read(512))
                answers = [f for f in unframe(bytes(rx)) if is_response(f)]
                if answers:
                    return answers[0]
        msg = "時間切れ"
        raise RuntimeError(msg)

    def close(self) -> None:
        self.port.close()


def _open(timeout: float) -> _Serial | _Session:
    for port in sorted(str(p) for p in Path(SERIAL_DIR).glob(SERIAL_PORTS)):
        link = _Serial(port, timeout)
        try:
            link.request(list_request(1))
        except (RuntimeError, OSError):
            link.close()
            continue
        return link
    session = _Session(timeout)
    try:
        session.run_until(lambda: session.link.ready)
    except RuntimeError:
        session.close()
        raise
    return session


def call(identifier: str, payload: bytes, timeout: float = 10.0) -> None:
    """aun44 の custom の口 `identifier` に payload を届ける。 届かなければ RuntimeError。"""
    link = _open(timeout)
    try:
        index = subsystem_index(link.request(list_request(1)), identifier)
        if index is None:
            msg = f"{identifier} の口が無い（ファームが古い）"
            raise RuntimeError(msg)
        link.request(call_request(2, index, payload))
    finally:
        link.close()
