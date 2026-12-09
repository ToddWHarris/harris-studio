#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Harris Studio: apply our changes to the muse/ framework submodule (see branding/muse-patches/README.md).
# usage: buildscripts/harris-studio/apply-muse-patches.sh [--check]
set -euo pipefail
TOP="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
PATCH="$TOP/branding/muse-patches/0001-harris-studio-muse-framework.patch"
FONT_SRC="$TOP/branding/icons/MusescoreIcon.lucide.ttf"
FONT_DST="$TOP/muse/framework/ui/data/MusescoreIcon.ttf"
CHECK_ONLY=0; [ "${1:-}" = "--check" ] && CHECK_ONLY=1

if [ ! -f "$TOP/muse/framework/network/internal/networkconfiguration.cpp" ]; then
    echo "muse/ is empty. Run: git submodule update --init" >&2
    exit 2
fi

cd "$TOP/muse"
if patch -p1 --dry-run -R -s -f < "$PATCH" >/dev/null 2>&1; then
    echo "muse/ framework patch: already applied"
    PATCHED=1
elif patch -p1 --dry-run -s -f < "$PATCH" >/dev/null 2>&1; then
    PATCHED=0
    if [ "$CHECK_ONLY" = 1 ]; then echo "muse/ framework patch: NOT applied"; else
        patch -p1 -s < "$PATCH"; echo "muse/ framework patch: applied"
    fi
else
    echo "muse/ framework patch does not apply cleanly (is the submodule at the pinned commit?)" >&2
    exit 1
fi

if cmp -s "$FONT_SRC" "$FONT_DST"; then
    echo "icon font: already in place"
else
    if [ "$CHECK_ONLY" = 1 ]; then echo "icon font: NOT in place"; exit 1; fi
    cp "$FONT_SRC" "$FONT_DST"; echo "icon font: copied"
fi
[ "$CHECK_ONLY" = 1 ] && [ "${PATCHED:-0}" = 0 ] && exit 1
exit 0
