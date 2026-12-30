#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build_root=$(mktemp -d)
trap 'rm -rf "$build_root"' EXIT
trap 'exit 1' HUP INT TERM
export TMPDIR="$build_root"

cd "$repo_root"
pico-client/displayer/tests/run.sh

for suite in pico-client/bootloader/tests pico-client/waterer/tests; do
    [ -f "$suite/CMakeLists.txt" ] || continue
    build_dir="$build_root/$suite"
    cmake -S "$suite" -B "$build_dir"
    cmake --build "$build_dir" --parallel
    ctest --test-dir "$build_dir" --output-on-failure --no-tests=error
done

if [ -f pico-client/waterer/tests/run.sh ]; then
    (cd pico-client/waterer/tests && sh ./run.sh)
fi

for suite in serv/tests/run-*.sh; do
    [ -f "$suite" ] || continue
    (cd serv/tests && sh "./${suite##*/}")
done

bash pico-client/tools/combine_test.sh
