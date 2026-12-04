#!/bin/sh
set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_dir=${TMPDIR:-/tmp}/watering-bootloader-test

mkdir -p "$build_dir"
${CC:-cc} \
  -std=c11 -Wall -Wextra -Werror -fno-builtin \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I"$test_dir/.." \
  -I"$test_dir/../../common/hal/include" \
  -I"$test_dir/../../../common" \
  "$test_dir/running_slot_test.c" \
  -o "$build_dir/running_slot_test"
"$build_dir/running_slot_test"
