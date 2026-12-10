# aun44 ビルドガイド

**aun44（阿吽44）** は薄さと持ち運びやすさを考えた分割キーボードのキットです。
44 キーの格子配列・右手親指のトラックボール・無線（ZMK）で、左右を裏面同士で磁石で貼り合わせて持ち運べます。

!!! tip "はじめに"
    先に [安全のために](safety.md) と [ご購入前に（保証と責任の範囲）](terms.md) をご覧ください。
    はんだ付けが初めての方は [はんだ付けの基本](soldering.md) を、分からない言葉は [用語](glossary.md) をご覧ください。

## 組み立ての順番

左右とも同じ順で進めます。T の番号は [テスターで確かめる（任意）](tester.md) の確認で、テスターがなければ飛ばせます。

| 章 | すること | テスター（任意） |
|---|---|---|
| 0 | [用意するもの](parts.md) をそろえ、[右の配列を選ぶ](niceview.md) | 電池が届いたら [T1](tester.md#t1) |
| 1 | [XIAO を付ける](xiao.md) | [T3](tester.md#t3)・[T5](tester.md#t5) |
| 2 | [ほかの部品を付ける](parts-solder.md)：ソケット・電源スイッチ・エンコーダー・nice!view | |
| 3 | [電池をつなぐ](battery.md) | [T8](tester.md#t8)・[T9](tester.md#t9) |
| 4 | [受け皿とセンサー基板（右）](trackball.md) | |
| 5 | [ケースに入れる前の確認](precheck.md)：ファームを書き、キー・エンコーダー・ボール・電池・nice!view を確かめる | |
| 6 | [ケースに組む](case.md) | |
| — | [パソコンとつなぐ](pairing.md) | |

組み上げたあとは [キーマップ](keymap.md)・[LED と充電](led.md)・[困ったとき](trouble.md) をご覧ください。
ファームの更新は [ファームを書き直す](firmware.md) にあります。

!!! warning "電池をつなぐ前に"
    LiPo のコネクタの ＋ と − はお店によって逆のものがあります。逆向きのまま USB をつなぐと電池が熱くなるので、
    [3. 電池をつなぐ](battery.md) で向きを確かめてください。

## ライセンス

- ファームに含まれる他のソフトウェア：[THIRD_PARTY_NOTICES](https://github.com/gs1068/zmk-config-aun44/blob/main/THIRD_PARTY_NOTICES.md)
- ファーム：MIT

## 作者

KARAKURI +（[note](https://note.com/karakuri_plus) ／ [X](https://x.com/karakuri_plus)）
