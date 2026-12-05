#!/bin/sh
set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
waterer_dir=$(CDPATH= cd -- "$test_dir/.." && pwd)
client_dir=$(CDPATH= cd -- "$waterer_dir/.." && pwd)
build_dir=${TMPDIR:-/tmp}/watering-waterer-display-tests

mkdir -p "$build_dir"

${CC:-cc} \
  -std=c11 -Wall -Wextra -Werror -Wno-deprecated-declarations \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I"$waterer_dir/hal/include" \
  -I"$client_dir/common" \
  -I"$client_dir/common/hal/include" \
  "$waterer_dir/disp_task.c" \
  "$test_dir/disp_task_test.c" \
  -o "$build_dir/disp_task_test"

"$build_dir/disp_task_test" 59 0000:00:59
"$build_dir/disp_task_test" 60 0000:01:00
"$build_dir/disp_task_test" 3599 0000:59:59
"$build_dir/disp_task_test" 3600 0001:00:00
"$build_dir/disp_task_test" 3661 0001:01:01

${CC:-cc} \
  -std=c11 -Wall -Wextra -Werror -Wno-unused-function \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -DUSE_SSD1306=1 \
  -I"$test_dir/include" \
  -I"$waterer_dir" \
  -I"$waterer_dir/hal/include" \
  "$waterer_dir/hal/src/hal_qled.c" \
  "$test_dir/hal_qled_test.c" \
  -o "$build_dir/hal_qled_test"

"$build_dir/hal_qled_test"
