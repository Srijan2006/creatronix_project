# Architecture

## Data path
20 addressed LoRa nodes -> SX1276 SPI radio -> STM32G0B1 gateway -> cellular (EC200U/SIM7600) or Wi-Fi IP link -> MQTT broker -> MQTTX/dashboard. Downlink commands follow the reverse route and return as LoRa acknowledgements.

## Layers
- Drivers: SX1276, cellular, Modbus/RS485, EEPROM backend, ESP-AT Wi-Fi, generic UART Bluetooth and ADC acquisition.
- Application: gateway manager, packet handler, communication manager and sensor manager.
- Simulation: LoRa-node MQTT data generator, EC200U AT test double, Modbus RTU serial slave and ADC sensor generator.

## Design notes
`eeprom.c` injects read/write/erase callbacks. Implement these against a reserved flash page or external EEPROM only after checking the exact STM32G0B1 ordering code, flash geometry and linker script. Wi-Fi assumes ESP-AT-style commands. Bluetooth is a generic UART interface because HC-05, HM-10 and BLE module AT sets differ. ADC multi-channel sequencing must be configured in CubeMX or implemented for the board. EC200U simulator is a limited AT test double, not a real modem.

The added application packet format is version, type, source, destination, sequence, payload length, payload and CRC16. The existing LoRa packet driver has its own wire format; do not mix them unless a migration is explicitly implemented. Use gateway-controlled poll/response slots so the 20 nodes do not transmit simultaneously.

MQTT topics: `lab/gw01/telemetry`, `lab/gw01/command`, `lab/gw01/command_ack`. Use TLS/authentication outside a local isolated lab. SIM type does not change MQTT payload; APN, private routing, firewall and broker reachability may differ.
