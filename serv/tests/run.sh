#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
build_dir="${TMPDIR:-/tmp}/watering-context-tests-$$"
compiler=${CC:-cc}
trap 'rm -rf "$build_dir"' EXIT HUP INT TERM
mkdir -p "$build_dir"

"$compiler" \
    -std=c11 \
    -Wall -Wextra \
    -fsanitize=address,undefined \
    -I"$repo_root/common" \
    -I"$repo_root/serv" \
    "$repo_root/serv/tests/context_init_test.c" \
    -pthread \
    -o "$build_dir/context_init_test"

"$build_dir/context_init_test"
