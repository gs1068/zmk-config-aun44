if(CONFIG_AUN44_STATUS_SCREEN)
  zephyr_compile_definitions(LV_DRAW_SW_I1_LUM_THRESHOLD=${CONFIG_AUN44_STATUS_SCREEN_I1_THRESHOLD})
  zephyr_library()
  # CMAKE_SOURCE_DIR は ZMK の app/ を指す。
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(
    src/status_screen.c
    src/status_parts.c
    src/status_font.c
    src/status_ime.c
    src/status_tune.c
    src/status_scenes.c
    src/panel_flip.c
    src/splash_panel.c
    src/splash.c
    src/splash_canvas.c
    src/splash_font.c
    src/splash_motion.c
    src/splash_reveal.c
    src/splash_jackpot.c
    src/splash_pair.c)
  if(CONFIG_AUN44_CHECK)
    zephyr_library_sources(src/check_screen.c)
  endif()
  # Docker の中でも読めるよう safe.directory を外す。
  set(AUN44_FW_VERSION "${CONFIG_AUN44_FW_VERSION}")
  if(NOT AUN44_FW_VERSION)
    execute_process(
      COMMAND git -c safe.directory=* describe --tags --abbrev=0
      WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
      OUTPUT_VARIABLE AUN44_FW_VERSION
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET)
  endif()
  if(NOT AUN44_FW_VERSION)
    set(AUN44_FW_VERSION "unknown")
  endif()
  zephyr_library_compile_definitions(AUN44_FW_VERSION="${AUN44_FW_VERSION}")
endif()

if(CONFIG_AUN44_CHARGE_STATE)
  zephyr_library_named(aun44_charge_state)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/charge_filter.c src/charge_state.c)
endif()

if(CONFIG_AUN44_STATUS_LED)
  zephyr_library_named(aun44_status_led)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/status_led.c src/behavior_battery_led.c)
endif()

if(CONFIG_AUN44_INPUT_PROCESSOR_ACCEL)
  zephyr_library_named(aun44_input_processor_accel)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/accel.c src/input_processor_accel.c)
endif()

if(CONFIG_AUN44_INPUT_PROCESSOR_GESTURE)
  zephyr_library_named(aun44_input_processor_gesture)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/gesture.c src/input_processor_gesture.c)
endif()

if(CONFIG_AUN44_SPLIT_IDLE)
  zephyr_library_named(aun44_split_idle)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/split_idle.c src/split_ladder.c)
endif()

if(CONFIG_AUN44_RADIO_BACKOFF)
  zephyr_library_named(aun44_radio_backoff)
  zephyr_library_sources(src/radio_backoff.c)
  # ZMK の中を触らず、探す・呼ぶ関数をリンクのときに差し替える（src/radio_backoff.c）
  zephyr_ld_options(
    -Wl,--wrap=bt_le_scan_start -Wl,--wrap=bt_le_scan_stop
    -Wl,--wrap=bt_le_adv_start -Wl,--wrap=bt_le_adv_stop)
endif()

if(CONFIG_AUN44_FLASH_SLEEP)
  zephyr_library_named(aun44_flash_sleep)
  zephyr_library_sources(src/flash_sleep.c)
endif()

if(CONFIG_AUN44_ENCODER_SLEEP)
  zephyr_library_named(aun44_encoder_sleep)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/encoder_sleep.c)
endif()

if(CONFIG_AUN44_UF2_TOUCH)
  zephyr_library_named(aun44_uf2_touch)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/uf2_touch.c)
endif()

if(CONFIG_AUN44_SLEEP_TRACE)
  zephyr_library_named(aun44_sleep_trace)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/sleep_trace.c)
endif()

if(CONFIG_AUN44_STACK_SLEEP)
  zephyr_library_named(aun44_stack_sleep)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/stack_sleep.c src/stack_wake.c)
endif()

if(CONFIG_AUN44_WAKE_KEYS)
  zephyr_library_named(aun44_key_hold)
  zephyr_library_sources(src/key_hold.c)
  # keymap より先に受けて預かる。 受ける順はリンクの順で、ZMK の app に入れると keymap より前になる
  target_sources(app PRIVATE src/wake_keys.c)
endif()

if(CONFIG_AUN44_CHARGE_TRACE)
  zephyr_library_named(aun44_charge_trace)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/charge_trace.c)
endif()

add_subdirectory(tests/drivers)

if(CONFIG_PAW3222)
  zephyr_library_named(aun44_paw3222)
  zephyr_library_sources(src/paw3222.c)
endif()

if(CONFIG_AUN44_BALL)
  zephyr_library_named(aun44_ball)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include include)
  zephyr_library_sources(src/ball.c)
endif()

if(CONFIG_AUN44_CHECK)
  zephyr_library_named(aun44_check)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/check_report.c)
endif()
