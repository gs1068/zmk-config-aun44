cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(aun44_unit_split_ladder)

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../../src)
target_include_directories(app PRIVATE ${SRC})
target_sources(app PRIVATE src/main.c ${SRC}/split_ladder.c)
