# STM32G0B1 reusable communication library

Portable C11 starter library for STM32CubeIDE / STM32 HAL.

## Modules
- Modbus RTU server: functions 01, 02, 03, 04, 05, 06, 15, 16; CRC-16; register callbacks.
- RS485 direction-control adapter.
- Generic AT-command modem/SMS layer (SIMCom-style command set; modem firmware varies).
- MQTT 3.1.1 client packet layer over a user-supplied byte-stream transport.

## Important hardware assumptions
1. STM32G0B1 + STM32Cube HAL.
2. RS485 transceiver such as MAX3485 / SN65HVD-series. Connect MCU UART TX/RX and a GPIO to DE and /RE (often tied together).
3. For Modbus RTU, configure UART to the network's baud/parity/stop-bit settings. A/B termination is normally fitted at the two physical bus ends only; biasing is provided at one suitable point in the bus. Follow the transceiver and network design guides.
4. GSM/LTE modem uses a UART and a SIM with active service. Use a modem-specific command manual.
5. MQTT requires an IP transport. This library deliberately does not assume that the modem's AT firmware exposes sockets in a particular way. Implement `mqtt_transport_t` using your chosen modem's TCP socket commands, or use an external Ethernet/Wi-Fi stack.

## Integration
- Create a CubeIDE project for the exact STM32G0B1 package/board.
- Enable the UARTs and GPIO pins in CubeMX. Generate HAL code.
- Add `Core/Inc` and `Core/Src` to the project.
- In `main.c`, initialize HAL/peripherals, then call the module init functions.
- Call `ModbusRTU_Poll()` frequently from the main loop. The supplied receive function is polling-based and expects a quiet-gap timeout; for production, use a UART receive-to-idle/DMA implementation.
- Call `GSM_Poll()` frequently if using the SMS modem helper.
- Call `MQTT_ClientPoll()` frequently after connecting.

## Limitations to resolve for your actual product
- UART handles, GPIO pins, baud rates, modem model, SIM/APN, MQTT broker credentials and TLS requirements are board/application-specific.
- The generic SMS helper uses common SIMCom-style AT commands (`AT+CMGF`, `AT+CMGS`, `AT+CMGR`, `AT+CMGD`). Verify them against the exact modem.
- MQTT packet code is MQTT 3.1.1 without TLS. Do not send credentials or production data over an untrusted network. Add TLS/authentication using a modem TLS socket or a supported TLS stack before deployment.
- This is a functional starting implementation, not certified/production safety firmware. Test with a logic analyzer and isolated bench setup before connecting actuators.
