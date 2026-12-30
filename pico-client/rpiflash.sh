#!/bin/sh

set -eu

PICOTOOL="${PICOTOOL:-picotool}"

exec "$PICOTOOL" load -x build/combined.uf2 -f
