# Third-party notices

The firmware files (`.uf2`) released from this repository contain the software below.
The full license texts are in [`LICENSES/`](LICENSES/). Versions are pinned in [`config/west.yml`](config/west.yml).

aun44 のファームウェア（Releases の `.uf2`）には、次のソフトウェアが含まれます。 ライセンスの全文は `LICENSES/` にあります。

## Firmware

| Component | License | Copyright | Text |
|---|---|---|---|
| ZMK Firmware (cormoran/zmk, main+dya) | MIT | (c) 2020 The ZMK Contributors | `LICENSES/MIT-ZMK.txt` |
| zmk-studio-messages (cormoran fork) | MIT | (c) The ZMK Contributors | `LICENSES/MIT-ZMK.txt` |
| ZMK modules by cormoran (listed below) | MIT | (c) 2024 The ZMK Contributors, (c) 2026 cormoran | `LICENSES/MIT-ZMK.txt` |
| Zephyr RTOS (zmkfirmware/zephyr v4.1.0+zmk-fixes), including the Bluetooth LE controller | Apache-2.0 | (c) Zephyr Project contributors | `LICENSES/Apache-2.0.txt` |
| nrfx / nRF MDK (hal_nordic) | BSD-3-Clause | (c) 2015-2025 Nordic Semiconductor ASA. All rights reserved. | `LICENSES/BSD-3-Clause-nrfx.txt` |
| CMSIS | Apache-2.0 | (c) Arm Limited | `LICENSES/Apache-2.0.txt` |
| Mbed TLS (used under Apache-2.0) | Apache-2.0 | (c) The Mbed TLS Contributors | `LICENSES/Apache-2.0.txt` |
| LVGL 9.3 (zmkfirmware/lvgl) | MIT | (c) 2021 LVGL Kft | `LICENSES/MIT-LVGL.txt` |
| PAW3222 driver (`src/paw3222.c`, from sekigon-gonnoc/zmk-driver-paw3222, modified) | Apache-2.0 | (c) 2024 Google LLC, modifications (c) 2025 sekigon-gonnoc | `LICENSES/Apache-2.0.txt` |
| printf (bundled in LVGL) | MIT | (c) 2014-2019 Marco Paland (PALANDesign Hannover) | `LICENSES/MIT-printf.txt` |
| Montserrat font (bitmap subset, via LVGL and `src/splash_font.c`) | SIL OFL 1.1 | (c) 2011 The Montserrat Project Authors | `LICENSES/OFL-1.1-Montserrat.txt` |
| Noto Sans JP font (bitmap of 2 glyphs in `src/splash_font.c`) | SIL OFL 1.1 | (c) 2014-2021 Adobe, with Reserved Font Name 'Source' | `LICENSES/OFL-1.1-NotoSansJP.txt` |
| Font Awesome Free 5 symbols (via LVGL) | SIL OFL 1.1 | (c) Fonticons, Inc. Reserved Font Name "Font Awesome" | `LICENSES/OFL-1.1-FontAwesome.txt` |
| nanopb | Zlib | (c) 2011 Petteri Aimonen | `LICENSES/Zlib-nanopb.txt` |
| picolibc (Zephyr SDK 0.16.9) | BSD-style, per file | (c) Keith Packard, The Newlib Project, and others | `LICENSES/COPYING.picolibc` |

### ZMK modules by cormoran

| Module | License |
|---|---|
| zmk-module-runtime-input-processor | MIT |
| zmk-module-ble-management | MIT |
| zmk-feature-os-detection | MIT |
| zmk-feature-default-layer | MIT |
| zmk-module-settings-rpc | MIT |
| zmk-feature-custom-settings | MIT |
| zmk-feature-runtime-combo | MIT |
| zmk-feature-runtime-macro | MIT |
| zmk-feature-input-stream | MIT |
| zmk-feature-module-physical-layout | MIT |
| zmk-behavior-runtime-sensor-rotate | MIT |
| zmk-feature-runtime-tapdance | MIT |
| zmk-feature-device-info | MIT |
| zmk-feature-kscan-diagnostics | MIT |
| zmk-module-devtool | MIT |
| zmk-feature-watchdog | MIT |
| zmk-feature-fast-keymap | MIT |
| zmk-feature-zephyr-setting-expose | MIT |

## Build guide website

| Component | License | Copyright |
|---|---|---|
| Material for MkDocs | MIT | (c) Martin Donath |
| lunr.js | MIT | (c) Oliver Nightingale |
| Font Awesome Free icons (X icon) | CC BY 4.0 | (c) Fonticons, Inc. |
| Simple Icons (note icon) | CC0 1.0 | Simple Icons contributors |

## Trademarks

ZMK、Zephyr、Seeed Studio XIAO、nRF、nice!view、Kailh Choc、DYA Studio and other names are trademarks or registered trademarks of their respective owners. aun44 is not affiliated with them.
