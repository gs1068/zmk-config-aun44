---
name: usb-log
description: XIAO の USB のログ（ZMK のログ・計測用の版の出力）を読む。TRIGGER when 実機の挙動を確かめるとき、計測用の版（task build:diag）を書いたあと、「ログを見て」と言われたとき。
---

# USB のログを読む

**ログが出るのは計測用の版だけ**（スニペット `zmk-usb-logging`・`task build:diag`）。本番の版は出さない。

```bash
P=$(ls /dev/cu.usbmodem* | head -1)
stty -f "$P" 115200 raw -echo
cat "$P" > /tmp/log.txt &   # 止めるときは kill
```

- `/dev/cu.*` はサンドボックスの中からは開けないので、外で開く
- 長く取るときはバックグラウンドで動かし、時間を決めて止める（`sleep 600; kill $pid`）
- 出力は色の制御文字つき。`grep -a -o '<inf> 名前:.*'` で拾う
- **USB を挿すと ZMK は寝ない。** 電池だけのときの様子は、計測用の版にためておかせ、挿した直後に読む
  （`src/sleep_trace.c` は最後に来た時刻を覚えている・`src/charge_trace.c` は 10 秒ごとに吐き直す）
- 挿した瞬間から読みたいときは、口が現れるまで待ってから読み始める:
  `until ls /dev/cu.usbmodem* >/dev/null 2>&1; do sleep 0.5; done`
