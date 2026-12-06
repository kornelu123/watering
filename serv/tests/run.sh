#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BUILD_DIR="$TEST_DIR/build"

rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"

${CC:-cc} \
  -std=c11 -Wall -Wextra -Werror \
  -fsanitize=address,undefined \
  -I"$TEST_DIR/../../common" \
  "$TEST_DIR/test_redis_target.c" \
  -o "$BUILD_DIR/test_redis_target"

"$BUILD_DIR/test_redis_target"
