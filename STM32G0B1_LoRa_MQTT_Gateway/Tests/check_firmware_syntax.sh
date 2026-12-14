#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cc -std=c11 -Wall -Wextra -Werror -fsyntax-only \
  -I"$ROOT/Tests/fake_hal" \
  -I"$ROOT/Firmware/Core/Inc" \
  -I"$ROOT/Firmware/Config" \
  -I"$ROOT/Firmware/Drivers/LoRa" \
  -I"$ROOT/Firmware/Drivers/Cellular" \
  -I"$ROOT/Firmware/Drivers/Modbus" \
  "$ROOT/Firmware/Core/Src/serial_port.c" \
  "$ROOT/Firmware/Drivers/LoRa/sx1276.c" \
  "$ROOT/Firmware/Drivers/LoRa/lora_protocol.c" \
  "$ROOT/Firmware/Drivers/LoRa/lora_gateway.c" \
  "$ROOT/Firmware/Drivers/Cellular/sim7600.c" \
  "$ROOT/Firmware/Drivers/Modbus/modbus_rtu.c" \
  "$ROOT/Firmware/App/gateway_app.c" \
  "$ROOT/Firmware/App/lora_node_app.c"
echo "PASS: firmware C sources pass host compiler syntax/warning checks (HAL mocked)."
