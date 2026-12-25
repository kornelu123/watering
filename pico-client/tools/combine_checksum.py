#!/usr/bin/env python3
import argparse
import struct


def swap32(value):
    return struct.unpack("<I", struct.pack(">I", value))[0]


def checksum(path, seed):
    with open(path, "rb") as source:
        return swap32((seed + sum(source.read())) & 0xFFFFFFFF)


def main():
    parser = argparse.ArgumentParser()
    subparsers = parser.add_subparsers(dest="command", required=True)
    checksum_parser = subparsers.add_parser("checksum")
    checksum_parser.add_argument("path")
    checksum_parser.add_argument("seed", type=int)
    append_parser = subparsers.add_parser("append")
    append_parser.add_argument("path")
    append_parser.add_argument("value")
    args = parser.parse_args()

    if args.command == "checksum":
        print(f"{checksum(args.path, args.seed):08x}")
    else:
        with open(args.path, "ab") as output:
            output.write(bytearray.fromhex(args.value))


if __name__ == "__main__":
    main()
