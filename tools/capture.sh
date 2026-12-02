#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 1 ]]; then
  echo "usage: tools/capture.sh <output.png> [extra env as VAR=value ...]" >&2
  exit 2
fi
OUT=$1
shift
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BIN=${SUMI_BIN:-"$ROOT/build/sumi"}
export SUMI_DATA_DIR=${SUMI_DATA_DIR:-/tmp/sumi-shots}
export SUMI_HOLD_MS=${SUMI_HOLD_MS:-30000}
"$BIN" >/tmp/sumi-capture.log 2>&1 &
PID=$!
trap 'kill "$PID" 2>/dev/null || true' EXIT
sleep 1.2
if ! hyprctl clients -j | jq -e --argjson pid "$PID" '.[] | select(.pid == $pid)' >/dev/null; then
  echo "window not found for pid $PID" >&2
  cat /tmp/sumi-capture.log >&2
  exit 1
fi
hyprctl dispatch "hl.dsp.window.float({window=\"pid:$PID\"})" >/dev/null
sleep 0.25
hyprctl dispatch "hl.dsp.window.resize({window=\"pid:$PID\", x=1180, y=760})" >/dev/null
sleep 0.25
hyprctl dispatch "hl.dsp.window.center({window=\"pid:$PID\"})" >/dev/null
sleep 0.6
read -r X Y W H < <(hyprctl clients -j | jq -r --argjson pid "$PID" '.[] | select(.pid == $pid) | "\(.at[0]) \(.at[1]) \(.size[0]) \(.size[1])"')
grim -g "$X,$Y ${W}x${H}" "$OUT"
echo "$OUT ${W}x${H} (window ${X},${Y})"
