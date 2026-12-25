#!/bin/sh
set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_ROOT="$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)"
BIN="${AC1_BIN:-$REPO_ROOT/build/linux64/ac1}"
PORT="${AC1_LAN_PORT:-19970}"

if [ ! -x "$BIN" ]; then
    echo "ac1 binary not found or not executable: $BIN" >&2
    exit 1
fi

"$BIN" --lan-host "$PORT" "$@" &
HOST_PID=$!

cleanup() {
    kill "$HOST_PID" 2>/dev/null || true
}
trap cleanup INT TERM EXIT

sleep 1

"$BIN" --lan-join "127.0.0.1:$PORT" --clone-saves "$@"
