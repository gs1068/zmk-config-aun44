"""依存（west.yml）とビルドの組み合わせ（build.yaml）の規則。"""

from __future__ import annotations

import re
import subprocess

import pytest
import yaml
from conftest import ROOT, SHIELD, read

SHA = re.compile(r"^[0-9a-f]{40}$")

ZMK_BUILTIN_SHIELDS = {"settings_reset", "tester_xiao"}

# 戻すと、組めても実機で黙って動かない
BANNED = {
    "seeeduino_xiao_ble": "ZMK main ではボードの名前が xiao_ble//zmk",
    '"cormoran,pmw3610"': "センサーは PAW3222（pixart,paw3222）",
    "zip_temp_layer": "MOUSE は mouse_runtime_input_processor の一時レイヤー",
    "zip_xy_to_scroll_mapper": "SCROLL は scroll_runtime_input_processor",
    "inc_dec_kp": "エンコーダーは rsr_*（DYA Studio で変えられる）",
}


def west_projects() -> list[dict[str, str]]:
    manifest = yaml.safe_load(read(ROOT / "config" / "west.yml"))["manifest"]
    projects: list[dict[str, str]] = manifest["projects"]
    return projects


def build_matrix() -> list[dict[str, str]]:
    include: list[dict[str, str]] = yaml.safe_load(read(ROOT / "build.yaml"))["include"]
    return include


@pytest.mark.parametrize("project", west_projects(), ids=lambda p: p["name"])
def test_依存はコミットで固定する(project: dict[str, str]) -> None:
    assert SHA.match(project["revision"]), f"{project['name']} の revision を 40 桁のコミットにする"


def test_ボードは1種類() -> None:
    assert len({entry["board"] for entry in build_matrix()}) == 1


@pytest.mark.parametrize("entry", build_matrix(), ids=lambda e: e["shield"])
def test_build_yaml_のシールドが実在する(entry: dict[str, str]) -> None:
    shield = entry["shield"]
    assert shield in ZMK_BUILTIN_SHIELDS or (SHIELD / f"{shield}.overlay").exists()


def tracked_text_files(*, include_docs: bool = False) -> list[str]:
    out = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    ).stdout
    # 文書（*.md）は「使わない」と説明するために名前を書く
    me = "tests/repo/test_dependencies.py"
    binary = (".png", ".jpg", ".gif", ".uf2")
    skip = binary if include_docs else (*binary, ".md")
    # ディレクトリへのリンク（.claude/skills）は is_file で外す
    return [
        f for f in out.splitlines() if f != me and not f.endswith(skip) and (ROOT / f).is_file()
    ]


@pytest.mark.parametrize("name", sorted(BANNED))
def test_使わなくなった名前を戻さない(name: str) -> None:
    hits = [f for f in tracked_text_files() if name in read(ROOT / f)]
    assert not hits, f"{name}: {BANNED[name]}（{', '.join(hits)}）"


# 英数字の名前に付いた敬称だけ拾う（「たくさん」は拾わない）
HONORIFIC = re.compile(r"[A-Za-z0-9_-]\s?さん")


def test_個人名を書かない() -> None:
    hits = [f for f in tracked_text_files(include_docs=True) if HONORIFIC.search(read(ROOT / f))]
    assert not hits, f"個人名を書かない（{', '.join(hits)}）"


def test_依存は第三者の表示に載っている() -> None:
    """BSD-3（nrfx）と OFL（フォント）は、バイナリに表示を添えることを求める。"""
    notices = read(ROOT / "THIRD_PARTY_NOTICES.md")
    missing = [p["name"] for p in west_projects() if p["name"] not in notices]
    assert not missing, f"THIRD_PARTY_NOTICES.md に無い: {missing}"
