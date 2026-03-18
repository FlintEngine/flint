#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$SCRIPT_DIR/.."
ENGINE_DIR="$ROOT_DIR/engine"

cd "$ROOT_DIR" || exit 1

"$SCRIPT_DIR/setup-sdl.sh"        "$ENGINE_DIR/vendor/sdl"
"$SCRIPT_DIR/setup-sdl_ttf.sh"    "$ENGINE_DIR/vendor/sdl_ttf"
"$SCRIPT_DIR/setup-sdl_image.sh"  "$ENGINE_DIR/vendor/sdl_image"
"$SCRIPT_DIR/setup-sdl_mixer.sh"  "$ENGINE_DIR/vendor/sdl_mixer"
"$SCRIPT_DIR/setup-spdlog.sh"     "$ENGINE_DIR/vendor/spdlog"
