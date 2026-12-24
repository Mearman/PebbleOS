# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

# The RTTTL parser under libFuzzer, with the address and undefined behaviour sanitizers. Needs
# clang with its fuzzer runtime:
#   cmake -G Ninja -S tests/fuzz/rtttl -B build/fuzz-rtttl -DCMAKE_C_COMPILER=clang
#   ninja -C build/fuzz-rtttl && build/fuzz-rtttl/fuzz_rtttl -max_len=600

cmake_minimum_required(VERSION 3.20)
project(fuzz_rtttl C)

set(base ${CMAKE_CURRENT_SOURCE_DIR}/../../..)

add_executable(fuzz_rtttl
  fuzz_rtttl.c
  ${base}/lib/rtttl/rtttl.c
  ${base}/lib/rtttl/vibe.c
)
target_include_directories(fuzz_rtttl PRIVATE ${base}/include)

set(sanitizers -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
target_compile_options(fuzz_rtttl PRIVATE -std=c23 -g -O1 -Wall -Werror ${sanitizers})
target_link_options(fuzz_rtttl PRIVATE ${sanitizers})
