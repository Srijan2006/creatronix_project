# Hardware assumptions and wiring checklist

This project assumes one **STM32G0B1 gateway board**, one **SIM7600-family LTE modem board**, one **SX1276 LoRa module**, and an RS485 transceiver for the reusable Modbus RTU port. Exact pin numbers depend on the STM32G0B1 package and the carrier/dev board, so the CubeMX labels below are logical names, not fixed pin assignments.

## Gateway signal connections

| STM32 logical signal | Peripheral/module | Notes |
|---|---|---|
| USART1_TX / USART1_RX | SIM7600 UART RX / TX | Cross TX-to-RX; confirm the modem breakout's UART voltage level. |
| modem PWRKEY GPIO | SIM7600 PWRKEY (optional) | Use the module hardware guide and correct pulse polarity/duration. |
| SPI1_SCK / MOSI / MISO | SX1276 SCK / MOSI / MISO | SPI mode and clock must satisfy the module datasheet. |
| GPIO `LORA_NSS` | SX1276 NSS / CS | Active low. |
| GPIO `LORA_RESET` | SX1276 RESET | Active low reset. |
| GPIO `LORA_DIO0` (optional) | SX1276 DIO0 | This driver polls IRQ registers; DIO0 can be used for an interrupt-based upgrade. |
| USART2_TX / USART2_RX | RS485 transceiver DI / RO | For Modbus RTU. |
| GPIO `RS485_DE` | RS485 DE and /RE | Common design ties DE and active-low /RE together; verify the transceiver truth table. |
| GND | All module grounds | Common reference is required. |

## Power integrity

- Do not power a cellular modem from the STM32 3.3 V pin. Use the modem carrier's specified input supply, capable of handling burst current; follow the SIM7600 hardware design guide for decoupling and peak-current requirements.
- Verify logic levels between STM32 and each breakout board. Some modem boards expose 1.8 V UART internally and need level translation; other carrier boards include it.
- Use a stable supply for the LoRa PA and a correctly matched antenna. Keep RF and switching supplies/layout away from sensitive analog measurements.
- Select the exact SIM7600 variant for the local carrier bands and your operator's LTE bands.

## LoRa radio settings

The current demo profile is SX1276 point-to-point LoRa, 865.5 MHz, SF7, BW125 kHz, coding rate 4/5, explicit header, radio CRC enabled, sync word 0x34. The gateway and all 20 nodes must use matching RF settings and unique node IDs 1..20.

**Regulatory warning (important for India):** The default 865.5 MHz / 125 kHz / fixed-channel profile is a laboratory starting point, not a claim of WPC compliance. The current DoT/WPC 865–868 MHz rules distinguish device categories. For example, the Non-Specific SRD table lists 25 mW ERP, 1% duty cycle and FHSS with 58 or more hop channels (maximum occupied bandwidth 50 kHz); the Tracking/Tracing/Data Acquisition table lists 500 mW ERP, adaptive power control, duty-cycle limits and maximum 200 kHz bandwidth. The rule notes include sensor/actuator/data-acquisition applications in the latter category. This sample firmware does not implement FHSS or adaptive power control, and is not type-approved. Determine the correct category with WPC/your compliance lab and do not radiate this fixed-channel profile in India until the exact frequency, ERP, duty cycle, channel-access method, antenna and type-approval requirements are confirmed and implemented. Use conducted/attenuated bench testing or an appropriately screened test setup until then. Official rules: https://www.dot.gov.in/static/uploads/2025/07/84f33f09e137fa81930f44bcd5f2d238.pdf

## RS485 termination and bias

- Fit termination at the two physical ends of the trunk, normally 120 Ω across A and B when appropriate for the cable impedance.
- Bias/failsafe resistors belong at one suitable location only unless the transceiver/network design specifies otherwise. Avoid multiple strong bias networks.
- Use a daisy-chain trunk with short stubs; avoid star wiring for high-speed/long runs.
- Keep A/B polarity consistent and consider isolation/surge protection for industrial wiring.

## CubeMX labels expected by the example template

`LORA_NSS`, `LORA_RESET`, `RS485_DE`; SPI1; USART1 for modem; USART2 for RS485; GPIO outputs for NSS/RESET/DE. Replace these names in `Firmware/Examples/main_gateway_template.c.txt` with your CubeMX-generated labels.
