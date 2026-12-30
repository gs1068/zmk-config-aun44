"""AI の知らせの中継（tools/agent.py）が、ファームの受け口と同じ形で送るか。"""

from __future__ import annotations

import re
import sys
from pathlib import Path

import pytest
from conftest import ROOT, defines, read

sys.path.insert(0, str(ROOT / "tools"))

import agent
import studio_rpc

NOTICE = ROOT / "src" / "agent_notice.c"
AGENT_H = ROOT / "src" / "status_agent.h"


def test_版と口の名前がファームと同じ() -> None:
    assert defines(NOTICE)["PAYLOAD_VERSION"] == agent.PAYLOAD_VERSION
    assert f"ZMK_RPC_CUSTOM_SUBSYSTEM({agent.SUBSYSTEM}," in read(NOTICE)


def test_枠と種類がファームと同じ() -> None:
    h = defines(AGENT_H)
    assert h["STATUS_AGENT_ENTRIES"] == agent.ENTRIES
    assert h["STATUS_AGENT_REPO_MAX"] - 1 == agent.REPO_MAX
    kinds = re.findall(r"STATUS_AGENT_(OTHER|ALLOW|TURN)", read(AGENT_H).split("enum")[1])
    assert [k.lower() for k in kinds] == ["other", "allow", "turn"]
    assert {agent.KINDS[k] for k in ("other", "allow", "turn")} == {0, 1, 2}


def test_待ちごとに種類と名前を詰める() -> None:
    many = [agent.Waiting("x" * 40, "allow")] + [agent.Waiting("tty-x", "turn")] * 5
    sent = agent.payload(many)
    assert sent[:2] == bytes([agent.PAYLOAD_VERSION, 6])
    assert sent[2:4] == bytes([agent.KINDS["allow"], agent.REPO_MAX])
    assert len(sent) == 2 + (2 + agent.REPO_MAX) + 3 * (2 + len("tty-x"))


def test_待ちが無いときは消すだけ() -> None:
    assert agent.payload([]) == bytes([agent.PAYLOAD_VERSION, 0])


def test_手を止めて待つ通知だけを数える() -> None:
    assert agent.kind_of({"notification_type": "permission_prompt"}) == "allow"
    assert agent.kind_of({"notification_type": "elicitation_dialog"}) == "turn"
    assert agent.kind_of({"message": "Claude needs your permission to use Bash"}) == "allow"
    idle = {"notification_type": "idle_prompt", "message": "Claude is waiting for your input"}
    assert agent.kind_of(idle) is None


def test_作業後の放置の通知では帯を出さない(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.setattr(agent, "SESSIONS", tmp_path / "sessions.json")
    base = {"session_id": "s", "cwd": "/r/aun44"}
    agent.update({**base, "hook_event_name": "Stop"})
    agent.update({**base, "hook_event_name": "Notification", "notification_type": "idle_prompt"})
    assert agent.waiting_now() == []
    agent.update(
        {**base, "hook_event_name": "Notification", "notification_type": "permission_prompt"}
    )
    assert agent.waiting_now() == [agent.Waiting("aun44", "allow")]
    agent.update({**base, "hook_event_name": "PostToolUse"})
    assert agent.waiting_now() == []


def test_枠の印を中身に含んでも元に戻る() -> None:
    data = bytes([0x01, studio_rpc.SOF, studio_rpc.ESC, studio_rpc.EOF, 0x02])
    assert studio_rpc.unframe(b"\x00" + studio_rpc.frame(data) + b"\x00") == [data]


def test_口の番号を名前で引ける() -> None:
    f = studio_rpc
    info = f.field_varint(f.INFO_INDEX, 7) + f.field_bytes(f.INFO_ID, b"aun44__agent")
    listing = f.field_bytes(f.LIST_SUBSYSTEMS, info)
    custom = f.field_bytes(f.LIST_SUBSYSTEMS, listing)
    rr = f.field_varint(f.REQ_ID, 1) + f.field_bytes(f.REQ_CUSTOM, custom)
    response = f.field_bytes(f.RESP_REQUEST, rr)
    assert f.subsystem_index(response, "aun44__agent") == 7
    assert f.subsystem_index(response, "other") is None


def test_UUID_は_ZMK_の定義と同じ形() -> None:
    assert re.fullmatch(r"0000000[01]-0196-6107-c967-c5cfb1c2482a", studio_rpc.SERVICE)
    assert studio_rpc.RPC_CHAR.startswith("00000001-")
