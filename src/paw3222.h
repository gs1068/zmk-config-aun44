/*
 * Copyright 2024 Google LLC
 * Modifications Copyright 2025 sekigon-gonnoc
 * Original source code:
 * https://github.com/zephyrproject-rtos/zephyr/blob/19c6240b6865bcb28e1d786d4dcadfb3a02067a0/include/zephyr/input/input_paw32xx.h
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * sekigon-gonnoc/zmk-driver-paw3222（df652881）を取り込み、Y 軸の解像度を別に持てるようにした。
 */

#ifndef ZEPHYR_INCLUDE_INPUT_PAW32XX_H_
#define ZEPHYR_INCLUDE_INPUT_PAW32XX_H_

#include <stdint.h>

#include <zephyr/device.h>

#define PAW32XX_RES_STEP 38
#define PAW32XX_RES_MIN (16 * PAW32XX_RES_STEP)
#define PAW32XX_RES_MAX (127 * PAW32XX_RES_STEP)

int paw32xx_set_resolution(const struct device *dev, uint16_t res_cpi, uint16_t res_cpi_y);

void paw32xx_get_resolution(const struct device *dev, uint16_t *res_cpi, uint16_t *res_cpi_y);

int paw32xx_force_awake(const struct device *dev, bool enable);

#endif /* ZEPHYR_INCLUDE_INPUT_PAW32XX_H_ */
