#!/bin/sh

set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
client_dir=$(dirname -- "$test_dir")
tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM

cat >"$tmp_dir/picotool" <<'EOF'
#!/bin/sh
printf '%s\n' "$@" >"$PICOTOOL_ARGS"
EOF
chmod +x "$tmp_dir/picotool"

(
    cd "$client_dir"
    PATH="$tmp_dir:$PATH" PICOTOOL_ARGS="$tmp_dir/args" ./rpiflash.sh
)

cat >"$tmp_dir/expected" <<'EOF'
load
-x
build/combined.uf2
-f
EOF

cmp "$tmp_dir/expected" "$tmp_dir/args"
