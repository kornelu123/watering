#!/bin/bash
set -euo pipefail

TEMP_FILES=()

cleanup() {
    if [ ${#TEMP_FILES[@]} -gt 0 ]; then
        rm -f -- "${TEMP_FILES[@]}"
    fi
}
trap cleanup EXIT

file_size() {
    wc -c < "$1" | tr -d ' '
}

calculate_checksum32_python() {
    local bin_file=$1

    python3 - "$bin_file" "$CRC_SEED" <<'PY'
import struct
import sys


def swap32(value):
    return struct.unpack("<I", struct.pack(">I", value))[0]


def checksum32(data, seed):
    return swap32((seed + sum(data)) & 0xFFFFFFFF)


with open(sys.argv[1], "rb") as source:
    value = checksum32(source.read(), int(sys.argv[2]))

print(f"{value:08x}")
PY
}

calculate_and_append_checksum() {
    local bin_file=$1
    local output_file=$2
    local original_size
    local checksum_value

    original_size=$(file_size "$bin_file")
    if [ "$original_size" -gt $((SLOT_SIZE - 4)) ]; then
        echo "  Error: image is too large for slot (${original_size} > $((SLOT_SIZE - 4)))" >&2
        return 1
    fi

    checksum_value=$(calculate_checksum32_python "$bin_file")
    cp -- "$bin_file" "$output_file"
    truncate -s $((SLOT_SIZE - 4)) "$output_file"

    python3 - "$output_file" "$checksum_value" <<'PY'
import sys

with open(sys.argv[1], "ab") as output:
    output.write(bytearray.fromhex(sys.argv[2]))
PY
}

write_at_offset() {
    local input_file=$1
    local offset=$2

    dd if="$input_file" of="$COMBINED_BIN" bs=4096 seek="$offset" \
        oflag=seek_bytes conv=notrunc status=none
}

extract_and_place_with_checksum() {
    local bin_file=$1
    local offset=$2
    local name=$3
    local original_size
    local checksum_file

    echo "Processing ${name} at offset ${offset}..."
    original_size=$(file_size "$bin_file")
    printf "  Original size: %x bytes\n" "$original_size"

    if [ "$original_size" -eq 0 ]; then
        echo "  Warning: ${name} is empty, skipping checksum calculation" >&2
        return 0
    fi

    checksum_file=$(mktemp)
    TEMP_FILES+=("$checksum_file")
    calculate_and_append_checksum "$bin_file" "$checksum_file"
    write_at_offset "$checksum_file" "$offset"
    rm -f -- "$checksum_file"
}

extract_and_place() {
    local bin_file=$1
    local offset=$2
    local name=$3
    local size

    echo "Processing ${name} at offset ${offset}..."
    size=$(file_size "$bin_file")
    printf "  Size: %x bytes\n" "$size"
    write_at_offset "$bin_file" "$offset"
}

main() {
    if [ "$#" -lt 5 ]; then
        echo "Usage: $0 BOOTLOADER_ADDR SLOT0_ADDR SLOT1_ADDR SLOT2_ADDR CHECKSUM_SEED [PICOTOOL]" >&2
        return 64
    fi

    local picotool=${6:-picotool}
    local bootloader_offset=$(( $1 - 0x10000000 ))
    local slot0_offset=$(( $2 - 0x10000000 ))
    local slot1_offset=$(( $3 - 0x10000000 ))
    local slot2_offset=$(( $4 - 0x10000000 ))

    CRC_SEED=$(( $5 ))
    COMBINED_BIN=combined.bin
    local combined_uf2=combined.uf2
    local flash_size=$((2 * 1024 * 1024))
    SLOT_SIZE=$((512 * 1024))

    local bootloader_bin=bootloader/bootloader.bin
    local slot0_bin=waterer/watering_slot0.bin
    local slot1_bin=waterer/watering_slot1.bin
    local slot2_bin=waterer/watering_slot2.bin

    printf "CHECKSUM_SEED equal to 0x%x\n" "$CRC_SEED"
    echo "=== Combining BIN files into single UF2 ==="
    echo "Creating empty flash image of ${flash_size} bytes..."
    truncate -s "$flash_size" "$COMBINED_BIN"

    extract_and_place "$bootloader_bin" "$bootloader_offset" bootloader
    extract_and_place_with_checksum "$slot0_bin" "$slot0_offset" slot0
    extract_and_place_with_checksum "$slot1_bin" "$slot1_offset" slot1
    extract_and_place_with_checksum "$slot2_bin" "$slot2_offset" slot2

    echo "Converting to UF2..."
    "$picotool" uf2 convert "$COMBINED_BIN" "$combined_uf2"
    printf "\n=== Combined UF2 Info ===\n"
    "$picotool" info "$combined_uf2"
}

if [[ ${BASH_SOURCE[0]} == "$0" ]]; then
    main "$@"
fi
