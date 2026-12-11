#!/bin/sh
# Return to the release that was active before the last over-the-air update.
set -eu
ROOT="${SPECHTHUB_ROOT:-/opt/spechthub}"
[ -L "$ROOT/previous" ] || { echo "no previous release" >&2; exit 1; }
TARGET="$(readlink "$ROOT/previous")"
ln -sfn "$(readlink "$ROOT/current")" "$ROOT/previous"
ln -sfn "$TARGET" "$ROOT/current.new"
mv -T "$ROOT/current.new" "$ROOT/current"
systemctl --user restart spechthub.service 2>/dev/null || true
