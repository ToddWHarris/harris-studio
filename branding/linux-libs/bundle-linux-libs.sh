#!/usr/bin/env bash
# Copy bundled Linux libs into a Harris Studio install prefix (portable tarball tree).
# Usage: branding/linux-libs/bundle-linux-libs.sh /path/to/harris-studio
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
DEST="${1:?Usage: $0 <harris-studio-prefix>}"
if [ ! -d "$DEST" ]; then
  echo "Destination does not exist: $DEST" >&2
  exit 1
fi
mkdir -p "$DEST/lib" "$DEST/licenses/xcb-util-cursor"
install -m 644 "$ROOT/libxcb-cursor.so.0.0.0" "$DEST/lib/libxcb-cursor.so.0.0.0"
ln -sfn libxcb-cursor.so.0.0.0 "$DEST/lib/libxcb-cursor.so.0"
install -m 644 "$ROOT/xcb-util-cursor/copyright" "$DEST/licenses/xcb-util-cursor/copyright"
install -m 644 "$ROOT/README.txt" "$DEST/licenses/xcb-util-cursor/README.txt"
echo "Bundled libxcb-cursor.so.0 into $DEST/lib"
