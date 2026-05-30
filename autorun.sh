#!/usr/bin/env bash
set -euo pipefail

echo "Building and uploading..."
pio run -e esp32-uart-bridge -t upload
pio device monitor -b 115200
