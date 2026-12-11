#!/bin/sh
# Over-the-air installer for the device (Raspberry Pi OS). Called by the app with a
# package whose SHA-256 was already verified:  apply-update.sh <package.tar.gz> <version>
# Layout: $ROOT/releases/<version>/ (one folder per version), $ROOT/current -> active
# release, $ROOT/previous -> the one before it (rollback: scripts/rollback-update.sh).
set -eu
PACKAGE="$1"
VERSION="$2"
ROOT="${SPECHTHUB_ROOT:-/opt/spechthub}"
case "$VERSION" in ''|*[!0-9.]*) echo "invalid version" >&2; exit 2 ;; esac
DEST="$ROOT/releases/$VERSION"
rm -rf "$DEST.tmp"
mkdir -p "$DEST.tmp"
# GNU tar refuses members with ".." and strips leading "/".
tar -xzf "$PACKAGE" -C "$DEST.tmp" --no-same-owner --no-same-permissions
if [ ! -x "$DEST.tmp/SpechtHub" ]; then rm -rf "$DEST.tmp"; echo "package has no SpechtHub binary" >&2; exit 3; fi
rm -rf "$DEST"
mv "$DEST.tmp" "$DEST"
if [ -L "$ROOT/current" ]; then ln -sfn "$(readlink "$ROOT/current")" "$ROOT/previous"; fi
ln -sfn "$DEST" "$ROOT/current.new"
mv -T "$ROOT/current.new" "$ROOT/current"   # atomic switch
rm -f "$PACKAGE"
systemctl --user restart spechthub.service 2>/dev/null || true
