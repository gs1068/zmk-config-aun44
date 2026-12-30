"""AI のエージェント（Claude Code）の待ちを aun44 の画面と LED へ届ける。 hooks から呼ぶ。

uv run --project <このリポジトリ> python tools/agent.py hook   # 入力の JSON を読んですぐ返る
uv run python tools/agent.py show aun44 allow               # 手で試す（allow / turn / other）
"""

from __future__ import annotations

import argparse
import fcntl
import json
import os
import re
import sys
import time
from collections.abc import Mapping
from dataclasses import dataclass
from pathlib import Path

import studio_rpc

STATE_DIR = Path.home() / ".cache" / "aun44-agent"
SESSIONS = STATE_DIR / "sessions.json"
SENT = STATE_DIR / "sent.bin"
LOCK = STATE_DIR / "lock"
LOG = STATE_DIR / "log.txt"
SUBSYSTEM = "aun44__agent"
PAYLOAD_VERSION = 2
ENTRIES = 4
"""src/status_agent.h の STATUS_AGENT_ENTRIES。"""
REPO_MAX = 23
"""src/status_agent.h の STATUS_AGENT_REPO_MAX（終端の 1 文字を除く）。"""
KINDS = {"other": 0, "allow": 1, "turn": 2}
"""src/status_agent.h の enum status_agent_kind。"""
STALE_S = 6 * 60 * 60
"""終わりの知らせ（SessionEnd）が来ないまま閉じたセッションを数えない。"""

WAITING_EVENTS = {"Notification"}
RESUME_EVENTS = {"UserPromptSubmit", "PreToolUse", "PostToolUse", "Stop", "SubagentStop"}
END_EVENTS = {"SessionEnd"}

PERMISSION = re.compile(r"permission to use (\w+)", re.IGNORECASE)
NOTIFICATION_KINDS = {"permission_prompt": "allow", "elicitation_dialog": "turn"}
"""手を止めて人を待つ通知だけ。 作業後の放置（idle_prompt）は返事が要らない時も出続ける"""


@dataclass(frozen=True)
class Waiting:
    repo: str
    kind: str


def kind_of(event: Mapping[str, object]) -> str | None:
    """Claude Code の通知から、何を待っているかを引く（待っていなければ None）。"""
    kind = NOTIFICATION_KINDS.get(str(event.get("notification_type", "")))
    if kind is None and PERMISSION.search(str(event.get("message", ""))):
        kind = "allow"
    return kind


def payload(waiting: list[Waiting]) -> bytes:
    out = bytearray([PAYLOAD_VERSION, min(len(waiting), 255)])
    for w in waiting[:ENTRIES]:
        repo = w.repo.encode("ascii", "replace")[:REPO_MAX]
        out += bytes([KINDS.get(w.kind, 0), len(repo)]) + repo
    return bytes(out)


def _load() -> dict[str, dict[str, object]]:
    try:
        data = json.loads(SESSIONS.read_text())
    except (OSError, ValueError):
        return {}
    return data if isinstance(data, dict) else {}


def update(event: dict[str, object]) -> None:
    """hooks の 1 回分を、セッションごとの待ちに反映する。"""
    name = str(event.get("hook_event_name", ""))
    session = str(event.get("session_id", ""))
    sessions = _load()
    now = time.time()
    kind = kind_of(event) if name in WAITING_EVENTS else None
    if name in END_EVENTS:
        sessions.pop(session, None)
    elif kind is not None or name in RESUME_EVENTS:
        repo = Path(str(event.get("cwd", ""))).name or "?"
        sessions[session] = {"repo": repo, "waiting": kind, "t": now}
    SESSIONS.write_text(json.dumps(sessions))


def waiting_now() -> list[Waiting]:
    now = time.time()
    out: list[tuple[float, Waiting]] = []
    for s in _load().values():
        t = s.get("t", 0)
        if s.get("waiting") and isinstance(t, (int, float)) and now - t < STALE_S:
            out.append((t, Waiting(str(s.get("repo")), str(s.get("waiting")))))
    return [w for _, w in sorted(out, key=lambda x: x[0])]


def push(data: bytes, *, force: bool = False) -> None:
    """前に送ったものと同じなら送らない（ツールを使うたびに無線をつながない）。"""
    with LOCK.open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not force and SENT.exists() and SENT.read_bytes() == data:
            return
        try:
            studio_rpc.call(SUBSYSTEM, data)
        except RuntimeError as e:
            _log(f"送れない: {e}")
            SENT.unlink(missing_ok=True)
            return
        SENT.write_bytes(data)


def _log(text: str) -> None:
    with LOG.open("a") as f:
        f.write(f"{time.strftime('%F %T')} {text}\n")


def _in_background() -> bool:
    """親は hooks にすぐ返り、子が送る。"""
    if os.fork() > 0:
        return False
    os.setsid()
    if os.fork() > 0:
        os._exit(0)
    return True


def main() -> None:
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("hook", help="Claude Code の hooks から。 標準入力の JSON を読む")
    show = sub.add_parser("show", help="手で 1 件出す")
    show.add_argument("repo")
    show.add_argument("kind", choices=sorted(KINDS), nargs="?", default="allow")
    sub.add_parser("clear", help="消す")
    args = ap.parse_args()
    STATE_DIR.mkdir(parents=True, exist_ok=True)

    if args.cmd == "show":
        push(payload([Waiting(args.repo, args.kind)]), force=True)
    elif args.cmd == "clear":
        push(payload([]), force=True)
    else:
        update(json.load(sys.stdin))
        if _in_background():
            push(payload(waiting_now()))
            os._exit(0)


if __name__ == "__main__":
    main()
