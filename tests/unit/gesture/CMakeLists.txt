# 向きの判定（src/gesture.c）を PC の上で確かめる。 task test が native_sim で組んで走らせる。
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(aun44_unit_gesture)

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../../src)
target_include_directories(app PRIVATE ${SRC})
target_sources(app PRIVATE src/main.c ${SRC}/gesture.c)
