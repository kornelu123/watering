#!/bin/sh
set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH= cd -- "$test_dir/../../.." && pwd)
binary="$test_dir/dispatch_table_test"
dispatch_source=${DISPATCH_SOURCE:-"$repo_dir/pico-client/waterer/dispatch_table.c"}

cleanup() {
  rm -f "$binary"
}
trap cleanup EXIT HUP INT TERM

cc \
  -std=c11 -Wall -Wextra -Werror \
  -Wno-c23-extensions -Wno-pointer-sign -Wno-pointer-to-int-cast \
  -Wno-sign-compare -Wno-unused-parameter \
  -fsanitize=address,undefined \
  -ffunction-sections -fdata-sections \
  -DCUR_SLOT_ORIGIN=0x10080000 \
  -DSLOT0_ORIGIN=0x10080000 \
  -DSLOT1_ORIGIN=0x10100000 \
  -DSLOT2_ORIGIN=0x10180000 \
  -DBOOTLOADER_ORIGIN=0x10000000 \
  -DFLASH_PAGE_SIZE=4096 \
  -DPROJECT_VERSION_MAJOR=0 \
  -DPROJECT_VERSION_MINOR=0 \
  -DPROJECT_VERSION_PATCH=0 \
  -I"$repo_dir/common" \
  -I"$repo_dir/pico-client/common" \
  -I"$repo_dir/pico-client/common/hal/include" \
  -I"$repo_dir/pico-client/waterer" \
  -I"$repo_dir/pico-client/waterer/hal/include" \
  "$test_dir/dispatch_table_test.c" \
  "$dispatch_source" \
  -Wl,-dead_strip \
  -o "$binary"

"$binary"
