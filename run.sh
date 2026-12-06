#!/usr/bin/env bash
# Run the tiny WebKitGTK browser. Optional first argument is the start URL.
set -euo pipefail

# The Intel VA-API / GStreamer stack prints informational probe lines while
# WebKit initializes video. Keep real errors, drop the noise.
export LIBVA_MESSAGING_LEVEL=0
export GST_DEBUG=0
export GST_DEBUG_NO_COLOR=1

cd "$(dirname "$0")"
exec ./webview "${1:-https://www.youtube.com/}"
