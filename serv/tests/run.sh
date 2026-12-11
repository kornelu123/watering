#!/bin/sh
set -eu

cc="${CC:-cc}"
flags="-std=c11 -Wall -Wextra -D_GNU_SOURCE -DMSG_CONFIRM=0 -DSLOT0_ORIGIN=0 -DSLOT1_ORIGIN=1"

"$cc" $flags -fsanitize=address,undefined \
    -I../ -I../../common test_receive.c ../logger.c \
    -pthread -o test_receive

if [ "$(uname -s)" = "Darwin" ]; then
    ASAN_OPTIONS=detect_leaks=0 ./test_receive
else
    ASAN_OPTIONS=detect_leaks=1 ./test_receive
fi
rm -f test_receive
