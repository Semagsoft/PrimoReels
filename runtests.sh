#!/usr/bin/env bash
# Run the PrimoReels test suite with the dummy media backend so no audio
# is routed to the system speakers (sine-tone test clips stay silent).
#
# Usage:
#   ./runtests.sh [build-dir] [ctest args...]
#
# The first argument, if present and not an option (does not start with
# `-`), is the build directory; everything else is forwarded to ctest.
#
# Examples:
#   ./runtests.sh                     # build/ + --output-on-failure
#   ./runtests.sh --output-on-failure # build/ + extra ctest args
#   ./runtests.sh build-tidy          # build-tidy/ + --output-on-failure
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="build"
if [[ $# -gt 0 && "$1" != --* ]]; then
  BUILD_DIR="$1"
  shift
fi

export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
export QT_MEDIA_BACKEND="${QT_MEDIA_BACKEND:-dummy}"

exec ctest --test-dir "$SCRIPT_DIR/$BUILD_DIR" --output-on-failure "$@"
