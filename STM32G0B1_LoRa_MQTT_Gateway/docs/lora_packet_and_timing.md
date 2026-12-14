# LoRa point-to-point packet protocol

This project uses a small addressed LoRa P2P protocol (not LoRaWAN). The gateway is node address 0; remote nodes use addresses 1..20. Every frame uses the SX1276 hardware packet CRC plus an application CRC-16 so the packet can also be validated in the desktop simulator and in host tests.

## Frame format

| Byte offset | Size | Field | Meaning |
|---:|---:|---|---|
| 0 | 1 | Magic 1 | `0xA5` |
| 1 | 1 | Magic 2 | `0x5A` |
| 2 | 1 | Version | `1` |
| 3 | 1 | Message type | 1 poll, 2 telemetry, 3 command, 4 acknowledgement |
| 4 | 1 | Source | 0 gateway; 1..20 node |
| 5 | 1 | Destination | 0 gateway; 1..20 node; `0xFF` broadcast |
| 6..7 | 2 | Sequence | Unsigned 16-bit little-endian |
| 8 | 1 | Payload length | 0..220 bytes |
| 9.. | N | Payload | Message-specific bytes |
| end-2..end-1 | 2 | CRC-16 | Modbus polynomial 0xA001, little-endian |

## Message types

- **POLL (1):** gateway → one node, empty payload. Only the addressed node responds.
- **TELEMETRY (2):** node → gateway. Payload is 9 bytes: signed temperature in centi-degrees C (int16 LE), humidity in centi-percent (uint16 LE), battery mV (uint16 LE), sample counter (uint16 LE), and flags (uint8; bit 0 is demo relay state).
- **COMMAND (3):** gateway → node. Payload is command ID (uint16 LE), command code (uint8; 1 = set relay), value (int16 LE; 0=OFF, 1=ON).
- **ACK (4):** node → gateway. Payload is command ID (uint16 LE) and status (uint8; 0=applied).

## Collision avoidance and 20-node operation

The gateway polls nodes 1 through 20 sequentially. A node transmits telemetry only after receiving its own poll. This avoids the collision problem that would occur if all 20 nodes transmitted asynchronously at the same time. After a valid telemetry response, the gateway may send one queued command to that same node; the node stays in a short receive window and returns an ACK. Offline nodes are marked offline in the aggregate report.

The gateway collects all 20 nodes at the reporting event and publishes one aggregate MQTT JSON message every 300,000 ms (5 minutes). Commands are queued until their target node's next poll slot. If a node is offline or the ACK is lost, the command remains queued for a later attempt.

This is a simple demo MAC, not a multi-gateway network protocol. Add node authentication, anti-replay counters, command expiry, retry/backoff and cryptographic integrity before deployment in an untrusted RF environment.
