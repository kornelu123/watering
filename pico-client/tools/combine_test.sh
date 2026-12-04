#!/bin/bash
set -euo pipefail

test_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
source "$test_dir/combine.sh"

work_dir=$(mktemp -d)
trap 'rm -rf "$work_dir"' EXIT

CRC_SEED=0
SLOT_SIZE=16
COMBINED_BIN="$work_dir/combined.bin"
truncate -s 64 "$COMBINED_BIN"

printf '\001\002\003' > "$work_dir/input.bin"
calculate_and_append_checksum "$work_dir/input.bin" "$work_dir/slot.bin"

[ "$(file_size "$work_dir/slot.bin")" -eq 16 ]
[ "$(od -An -tx1 -j12 -N4 "$work_dir/slot.bin" | tr -d ' \n')" = 06000000 ]

: > "$work_dir/empty.bin"
dd() {
    printf '%s\n' "$@" > "$work_dir/dd-args"
}

stdout=$(extract_and_place_with_checksum "$work_dir/empty.bin" 16 slot0 2> "$work_dir/stderr")
[ ! -e "$work_dir/dd-args" ]
[ -e "$work_dir/empty.bin" ]
[[ "$stdout" != *Warning* ]]
grep -q 'Warning: slot0 is empty' "$work_dir/stderr"

mkdir "$work_dir/tmp"
TMPDIR="$work_dir/tmp" extract_and_place_with_checksum "$work_dir/input.bin" 16 slot0 >/dev/null
[ -e "$work_dir/dd-args" ]
grep -q '^bs=4096$' "$work_dir/dd-args"
grep -q '^seek=16$' "$work_dir/dd-args"
grep -q '^oflag=seek_bytes$' "$work_dir/dd-args"
[ -z "$(find "$work_dir/tmp" -type f -print -quit)" ]

printf 'combine.sh tests passed\n'
