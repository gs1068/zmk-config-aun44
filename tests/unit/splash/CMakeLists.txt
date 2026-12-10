# 起動の演出（src/splash*.c）を PC の上で確かめる。 task test が native_sim で組んで走らせる。
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(aun44_unit_splash)

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../../src)
target_include_directories(app PRIVATE ${SRC})
target_sources(app PRIVATE src/main.c ${SRC}/splash.c ${SRC}/splash_canvas.c ${SRC}/splash_font.c
                           ${SRC}/splash_motion.c ${SRC}/splash_reveal.c ${SRC}/splash_jackpot.c
                           ${SRC}/splash_pair.c)
