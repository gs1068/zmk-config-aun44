"""ビルドガイドの全部の版を site/ に並べて書き出す（`task guide:build`・Pages）。"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GUIDE = ROOT / "guide"
SITE = ROOT / "site"
CONFIG = "mkdocs.yml"
LATEST = "latest"
EDITION = re.compile(r"v(\d+)")
DESCRIPTION = "ビルドガイドの全部の版を site/ に並べて書き出す"


@dataclass(frozen=True, slots=True)
class Edition:
    name: str
    number: int

    @property
    def config(self) -> Path:
        return GUIDE / self.name / CONFIG

    @property
    def docs(self) -> Path:
        return GUIDE / self.name / "docs"

    @property
    def images(self) -> Path:
        return self.docs / "img"


def editions() -> list[Edition]:
    found = []
    for path in GUIDE.iterdir():
        match = EDITION.fullmatch(path.name)
        if match and (path / CONFIG).is_file():
            found.append(Edition(path.name, int(match.group(1))))
    return sorted(found, key=lambda e: e.number)


def latest() -> Edition:
    return editions()[-1]


def _versions(all_editions: list[Edition]) -> str:
    """Material の `extra.version.provider: mike` が読む形。"""
    newest = all_editions[-1]
    entries = [
        {"version": e.name, "title": e.name, "aliases": [LATEST] if e == newest else []}
        for e in reversed(all_editions)
    ]
    return json.dumps(entries, ensure_ascii=False, indent=1) + "\n"


def _redirect(target: Edition) -> str:
    url = f"{target.name}/"
    return (
        '<!doctype html>\n<meta charset="utf-8">\n'
        f'<meta http-equiv="refresh" content="0; url={url}">\n'
        f'<link rel="canonical" href="{url}">\n'
        f'<a href="{url}">{target.name}</a>\n'
    )


def build(*, quiet: bool) -> None:
    all_editions = editions()
    for e in all_editions:
        command = ["mkdocs", "build", "--strict", "-f", str(e.config), "-d", str(SITE / e.name)]
        subprocess.run([*command, "--quiet"] if quiet else command, check=True)
    (SITE / "versions.json").write_text(_versions(all_editions), encoding="utf-8")
    (SITE / "index.html").write_text(_redirect(all_editions[-1]), encoding="utf-8")


def serve() -> None:
    subprocess.run(["mkdocs", "serve", "-f", str(latest().config)], check=True)


def main() -> None:
    parser = argparse.ArgumentParser(description=DESCRIPTION)
    parser.add_argument("--quiet", action="store_true", help="MkDocs の進み具合を出さない")
    parser.add_argument("--serve", action="store_true", help="いちばん新しい版を手元で表示する")
    args = parser.parse_args()
    if args.serve:
        serve()
        return
    build(quiet=args.quiet)


if __name__ == "__main__":
    main()
