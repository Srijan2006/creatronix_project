#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$ROOT/Build-host"
cc -std=c11 -Wall -Wextra -Werror \
  -I"$ROOT/Firmware/Core/Inc" \
  "$ROOT/Tests/test_lora_protocol.c" \
  "$ROOT/Firmware/Drivers/LoRa/lora_protocol.c" \
  -o "$ROOT/Build-host/test_lora_protocol"
"$ROOT/Build-host/test_lora_protocol"
python -m unittest "$ROOT/Tests/test_python_protocol.py"
