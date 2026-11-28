#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$SCRIPT_DIR/.."
VENDOR_DIR="$ROOT_DIR/vendor"

CONFIG="All"
FORCE_ARGS=()

for arg in "$@"; do
    case "$arg" in
        --force|-f) FORCE_ARGS=("--force") ;;
        [Dd][Ee][Bb][Uu][Gg]) CONFIG="Debug" ;;
        [Rr][Ee][Ll][Ee][Aa][Ss][Ee]) CONFIG="Release" ;;
        [Aa][Ll][Ll]) CONFIG="All" ;;
        *)
            echo "Usage: $0 [Debug|Release|All] [--force]"
            exit 1
            ;;
    esac
done

cd "$ROOT_DIR" || exit 1

"$SCRIPT_DIR/setup-sdl.sh"        "$VENDOR_DIR/sdl"       "$CONFIG" "${FORCE_ARGS[@]}"
"$SCRIPT_DIR/setup-sdl_ttf.sh"    "$VENDOR_DIR/sdl_ttf"   "$CONFIG" "${FORCE_ARGS[@]}"
"$SCRIPT_DIR/setup-sdl_image.sh"  "$VENDOR_DIR/sdl_image" "$CONFIG" "${FORCE_ARGS[@]}"
"$SCRIPT_DIR/setup-sdl_mixer.sh"  "$VENDOR_DIR/sdl_mixer" "$CONFIG" "${FORCE_ARGS[@]}"
"$SCRIPT_DIR/setup-spdlog.sh"     "$VENDOR_DIR/spdlog"    "$CONFIG" "${FORCE_ARGS[@]}"