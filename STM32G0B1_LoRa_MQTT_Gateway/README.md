# STM32G0B1 LoRa–MQTT Gateway — extended modules

This revision adds the requested reusable C modules, application managers, Python simulators and documentation to the existing gateway project.

## Added files
- Drivers: `Firmware/Drivers/Storage/eeprom.c`, `Firmware/Drivers/Connectivity/wifi.c`, `bluetooth.c`, `Firmware/Drivers/Sensors/sensor_adc.c`; matching headers in `Firmware/Core/Inc/`.
- Application: `gateway_manager.c`, `packet_handler.c`, `communication_manager.c`, `sensor_manager.c` in `Firmware/App/`; matching headers in `Firmware/Core/Inc/`.
- Simulation: `simulate_lora_nodes.py`, `simulate_ec200u.py`, `simulate_modbus.py`, `simulate_sensors.py` and `test_simulators.py`.
- Documentation: `Documentation/architecture.md`, `Documentation/testing.md`.

## Quick start
Install dependencies: `python -m pip install -r Simulation/requirements.txt`. Start the Mosquitto broker using the existing `Server/docker-compose.yml`. In MQTTX connect to `localhost:1883` and subscribe to `lab/gw01/#`. Run `python Simulation/simulate_lora_nodes.py --count 20 --period 5`.

## Important integration notes
This is a source package, not a prebuilt/tested binary. Exact MCU SKU, CubeMX pin mapping, EEPROM backend, modem command set, Wi-Fi module command set, Bluetooth module type and ADC channel configuration must be supplied for the target hardware. The EC200U simulator is a limited AT test double; the LoRa Python simulator tests MQTT path and does not yet bridge actual running Renode firmware. Review `Documentation/architecture.md` and `Documentation/testing.md` before hardware use.
