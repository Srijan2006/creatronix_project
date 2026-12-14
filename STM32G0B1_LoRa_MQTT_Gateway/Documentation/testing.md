# Testing guide

## Python setup
`python -m pip install -r Simulation/requirements.txt`

## MQTT / 20-node demonstration
Start Mosquitto from `Server/docker-compose.yml`; connect MQTTX to `127.0.0.1:1883`, subscribe to `lab/gw01/#`, then run `python Simulation/simulate_lora_nodes.py --count 20 --period 5`. This validates the MQTT data/demo path, not the MCU firmware or physical LoRa radio.

## Other simulators
- `python Simulation/simulate_ec200u.py --host 127.0.0.1 --port 9000` starts a TCP AT test double. It is not a cellular network or a drop-in UART device.
- `python Simulation/simulate_modbus.py --port COM5 --baud 9600` needs pyserial and a serial port/virtual COM pair.
- `python Simulation/simulate_sensors.py --count 8 --period 2` generates ADC-like data.
- `python -m unittest discover -s Simulation -p 'test_*.py' -v`

## STM32CubeIDE
Select exact STM32G0B1 SKU/package; configure SPI, UARTs, GPIO, ADC and DMA in CubeMX; add source folders and include paths; implement board-specific HAL handles and serial adapters; build and inspect the linker map. Confirm flash reserved region before enabling EEPROM backend.

## Renode
Verify the exact G0B1 variant and available peripheral models. A custom platform/peripheral test double may be needed for SX1276 and EC200U. Renode does not simulate RF propagation or cellular service automatically.

## Hardware-in-loop acceptance
Test UART and AT responses, SIM APN/IP connectivity, MQTT publish/subscribe, one LoRa node then 5 then 20, CRC errors, offline timeouts, duplicate frames, command ACKs and five-minute reporting. Verify power-supply peak current for cellular modem. Confirm local radio regulations before RF transmission.
