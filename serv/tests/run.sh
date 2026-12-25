#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT HUP INT TERM

cc -std=c11 -Wall -Wextra -Werror \
  -I"$repo_root/serv" \
  "$repo_root/serv/telemetry.c" \
  "$repo_root/serv/tests/telemetry_test.c" \
  -o "$build_dir/telemetry_test"
"$build_dir/telemetry_test"

if cc -std=c11 -Wall -Werror=format -I"$repo_root/serv" \
    -fsyntax-only "$repo_root/serv/tests/logger_format_mismatch.c" 2>/dev/null; then
  echo "logger functions did not reject an invalid printf argument" >&2
  exit 1
fi

cc -std=c11 -Wall -Werror=format -Wno-pointer-sign \
  -I"$repo_root/common" -I"$repo_root/serv" \
  -fsyntax-only "$repo_root/serv/recver.c"
