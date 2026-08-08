#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$SCRIPT_DIR/.."
VENDOR_DIR="$ROOT_DIR/vendor"

cd "$ROOT_DIR" || exit 1

"$SCRIPT_DIR/setup-sdl.sh"        "$VENDOR_DIR/sdl"
"$SCRIPT_DIR/setup-sdl_ttf.sh"    "$VENDOR_DIR/sdl_ttf"
"$SCRIPT_DIR/setup-sdl_image.sh"  "$VENDOR_DIR/sdl_image"
"$SCRIPT_DIR/setup-sdl_mixer.sh"  "$VENDOR_DIR/sdl_mixer"
"$SCRIPT_DIR/setup-spdlog.sh"     "$VENDOR_DIR/spdlog"
