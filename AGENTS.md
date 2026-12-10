# AGENTS.md

aun44（阿吽44）の ZMK ファームウェアを手伝う人（人でも AI のコーディングエージェントでも）に向けた手引き。

## 入口

```sh
task setup           # 初回と config/west.yml を変えたとき。 ZMK 一式を Docker のボリュームに用意する
task check           # 機械で見る決まりを全部（.pre-commit-config.yaml）
task check:changed   # main から変えたファイルだけ
task fmt             # C と Python を整形し直す
task build           # build.yaml の全部を build/ に組み、効いていない設定が無いか確かめる
task test            # C の計算の ztest と、左右を BLE で繋いだ模擬で右の画面を照合する
task flash           # USB で挿した XIAO に build/ の版を書く（リセット不要）
task pr -- --title '型(scope): 説明' --body-file <本文>   # PR をドラフトで作る
```

要るのは Docker と [Task](https://taskfile.dev/) と [uv](https://docs.astral.sh/uv/)。

## 置き場所

| 何を | どこに |
|---|---|
| キーマップ（出荷時の既定）・依存の版 | `config/`（`aun44.keymap`・`west.yml`） |
| 左右のシールド（ピン・物理配置・設定） | `boards/shields/aun44/` |
| aun44 独自の機能（LED・画面・ボール・電池持ち） | `src/` と `dts/bindings/`。 入り切りは `Kconfig`・`CMakeLists.txt` |
| 組むファームの組み合わせ | `build.yaml`。 計測用は `tools/build.py` の `DIAG` |
| テスト | `tests/repo/`（リポジトリの規則）・`tests/unit/`（ztest）・`tests/ble/`（BabbleSim） |
| ビルドガイド | `guide/v<N>/` |
| 書き方の決まり | `docs/conventions.md` |
| 構成・計測・踏んだ罠 | `docs/development.md` |
| 手順（変更を出す・書き込む・ログを読む） | `.agents/skills/`（`pull-request`・`flash`・`usb-log`） |

シールドの中の「自動生成」のブロックは、設計の側で基板と同じ元から生成したもの。 ここで書き換えると基板とずれるので、
直したいときはブロックの後ろ（「ファームの持ち物」）で上書きし、理由を添える。

`config/west.yml` の ZMK（DYA Studio に対応した fork `main+dya`）・Zephyr・モジュールは、DYA2 と同じ組み合わせでコミットに固定している。 1 つだけ上げると噛み合わなくなることがある。

ZMK・Zephyr・既存のモジュールに同じ働きがあれば、そちらを使う。 定番から外れる書き方は `tests/repo/test_upstream.py` の一覧に載せたものだけ通る。

コードは MIT。 QMK など GPL のコードは写さず、仕組みを参考にするだけにしている（ZMK と同じ考え方）。

## 確かめ方

- `task check` と、変えた範囲に応じて `task build`・`task test` が通れば、機械で見られる所は揃っている
- 組めても動くとは限らないので、機能を足したら実機で 1 回使って確かめ、その手順を PR の本文に添える
- 組めない・動かないときは、`docs/development.md` の「踏んだ罠」の表に同じ症状があることが多い
