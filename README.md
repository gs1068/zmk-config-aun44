<h1 align="center">aun44</h1>

<p align="center">
  <b>阿吽44</b> — 薄くて、持ち歩ける。 トラックボール内蔵の分割キーボード<br>
  A low-profile wireless split keyboard with a thumb trackball
</p>

<p align="center">
  <a href="https://github.com/gs1068/zmk-config-aun44/releases/latest"><img src="https://img.shields.io/github/v/release/gs1068/zmk-config-aun44" alt="Release"></a>
  <a href="https://github.com/gs1068/zmk-config-aun44/actions/workflows/build.yml"><img src="https://github.com/gs1068/zmk-config-aun44/actions/workflows/build.yml/badge.svg" alt="Build"></a>
  <a href="https://github.com/gs1068/zmk-config-aun44/actions/workflows/test.yml"><img src="https://github.com/gs1068/zmk-config-aun44/actions/workflows/test.yml/badge.svg" alt="Test"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="License: MIT"></a>
</p>

| nice!view あり | nice!view なし |
|:-:|:-:|
| ![nice!view を付けた aun44](guide/v1/docs/img/3d-hero.jpg) | ![nice!view を付けない aun44](guide/v1/docs/img/3d-hero-main.jpg) |

**aun44** は、打鍵感より**薄さと持ち運びやすさ**を選んだ分割キーボードのキットです。
44 キーの格子配列に、右手の親指で転がす 19 mm のトラックボールを載せ、ZMK で左右とも無線で動きます。
左右は裏面同士を磁石で貼り合わせて持ち運べます。

## 画面（右の nice!view）

| 起動するたびに、どれか 1 つ | | | |
|:-:|:-:|:-:|:-:|
| <img src="docs/img/splash-ball.gif" width="200" alt="ボール"> | <img src="docs/img/splash-breakout.gif" width="200" alt="44 キー崩し"> | <img src="docs/img/splash-slot.gif" width="200" alt="スロット"> | <img src="docs/img/splash-particles.gif" width="200" alt="粒"> |
| <img src="docs/img/splash-keys.gif" width="200" alt="キー"> | <img src="docs/img/splash-glitch.gif" width="200" alt="起動ログ"> | <img src="docs/img/splash-jackpot.gif" width="200" alt="花火"> | |

| ふだん（レイヤー・接続先・左右の電池） |
|:-:|
| <img src="docs/img/status.png" width="400" alt="ふだんの画面"> |

| スリープ（キーで解除） | 重ねてスリープ | 重ねている間 | 離して解除 |
|:-:|:-:|:-:|:-:|
| <img src="docs/img/screen-sleep.png" width="200" alt="スリープ"> | <img src="docs/img/splash-meet.gif" width="200" alt="重ねたとき"> | <img src="docs/img/splash-rest.gif" width="200" alt="重ねている間"> | <img src="docs/img/splash-part.gif" width="200" alt="離して解除"> |

## 始める

| | |
|---|---|
| 📖 組み立てる | **[ビルドガイド v1](https://gs1068.github.io/zmk-config-aun44/v1/)** |
| 💾 ファームを入れる | **[ファームを書き直す](https://gs1068.github.io/zmk-config-aun44/v1/firmware/)**（`.uf2` は [Releases](https://github.com/gs1068/zmk-config-aun44/releases/latest)） |
| ⌨️ キーマップを変える | **[DYA Studio](https://studio.dya.cormoran.works/)**（再ビルド不要） |
| 🐛 不具合を知らせる | **[Issue](https://github.com/gs1068/zmk-config-aun44/issues/new/choose)**（[参加のしかた](.github/CONTRIBUTING.md)） |

### ビルドガイドの版

基板に刷ってある版（`aun44 L rev1` など）と同じ番号の版（v1）のガイドをお使いください。

- **v1** — [ビルドガイド](https://gs1068.github.io/zmk-config-aun44/v1/)（`guide/v1/`）

## キーマップ

![キーマップ](guide/v1/docs/img/keymap-base.svg)

## 仕様

| | |
|---|---|
| キー数 / 配列 | **44** / 6列×3行の格子（オーソリニア）＋ 親指行 |
| キーピッチ | **17.0 mm** |
| MCU | **Seeed XIAO nRF52840 Plus** ×2（キャステレーション直付け） |
| スイッチ | Kailh Choc V2 / Lofree 系（ホットスワップ） |
| トラックボール | **19 mm・右手親指**。PAW3222 をセンサー基板に載せ、FFC でメイン基板へ |
| エンコーダー | ALPS EC12E2440301（**左のみ**） |
| 画面 | nice!view（**右のみ**）。**左右の電池残量と充電中**を出す |
| ファーム | **ZMK**（DYA Studio に対応した fork `main+dya`・Zephyr 4.1） |

**中央は右。** トラックボールと画面が右にある。左の残量を受け取れるのは中央だけなので、画面も右に載る。
ペリフェラルはホストと直接通信できないので、**単体で使えるのは右だけ**。

## ドキュメント

| | |
|---|---|
| [ビルドガイド](https://gs1068.github.io/zmk-config-aun44/) | 組み立て・書き込み・つなぎ方・キーマップ・困ったとき（`guide/`） |
| [開発者向けの資料](docs/development.md) | ピン割り当て・画面・LED・手元でのビルドとテスト・実機での計測 |
| [書き方の決まり](docs/conventions.md) | 一次情報の置き場所・C / devicetree / Python の書き方・PR とリリース |
| [参加のしかた](.github/CONTRIBUTING.md) | Issue と PR |
| [AGENTS.md](AGENTS.md) | 作業の手引き（AI のコーディングエージェントと開発者向け） |

## AI の待ちを画面に出す（Claude Code）

Claude Code がツールの許可や質問の返事を待っている間、右の nice!view の下の段に「Claude 許可待ち」とリポジトリの名前を出し、LED を光らせます。電池の表示と 3 秒ごとに入れ替わり、複数のセッションが待っていると順に出ます。USB か Bluetooth でつながっている Mac で使えます。

`~/.claude/settings.json` の `hooks` で、次の 7 つのイベントから `tools/agent.py hook` を呼びます（PreToolUse と PostToolUse は `"matcher": "*"`）。

- Notification ・ UserPromptSubmit ・ PreToolUse ・ PostToolUse ・ Stop ・ SubagentStop ・ SessionEnd

```json
{ "type": "command", "command": "uv run --project ~/repositories/zmk-config-aun44 python ~/repositories/zmk-config-aun44/tools/agent.py hook" }
```

手で試すときは `uv run python tools/agent.py show aun44 allow`、消すときは `uv run python tools/agent.py clear` です。

## ディレクトリ

| | |
|---|---|
| `config/` | キーマップ（出荷時の既定）と `west.yml`（依存の版） |
| `boards/shields/aun44/` | 左右のシールド（ピン・物理配置・設定） |
| `src/` ・ `dts/` | aun44 独自の機能（LED・画面・ボールの加速と速さ・AI の待ちの知らせ）と、その devicetree の定義 |
| `tests/` | リポジトリの規則・C の計算・左右を BLE でつないだ模擬 |
| `tools/` | ビルドと計測の道具 |
| `guide/` | ビルドガイド（MkDocs）。 版ごとに `guide/v<N>/`（基板に刷ってある rev<N> と同じ番号） |
| `docs/` | 開発者向けの資料と README の絵（`docs/img/`・起動の演出は `task splash:preview`） |

## ライセンス

- このリポジトリのコード・ビルドガイド：[MIT](LICENSE)
- 配布する `.uf2` に含まれる第三者のソフトウェア（ZMK・Zephyr・nrfx・LVGL・フォントなど）：[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)（全文は `LICENSES/`）。 Releases にも添付しています

<p align="center"><sub>Designed by <a href="https://x.com/karakuri_plus">KARAKURI +</a></sub></p>
