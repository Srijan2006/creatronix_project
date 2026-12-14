# Normal SIM versus IoT SIM

The SIM type does **not** change the LoRa payload, JSON fields, MQTT topic, or 5-minute reporting interval. It changes the cellular subscription and the way the modem obtains and routes packet data.

| Item | Normal consumer SIM | IoT/M2M SIM |
|---|---|---|
| APN | May be selected automatically or use a consumer APN | Often a dedicated APN supplied by the IoT provider |
| Authentication | Often no APN username/password, but operator-dependent | May require APN username/password and PAP/CHAP |
| IP/routing | Commonly private address behind carrier-grade NAT | May offer private addressing, static IP, private APN and VPN routing |
| Internet reachability | Usually public Internet access subject to plan/operator policy | May be restricted to a private network or allow-listed destinations |
| Roaming/network selection | Consumer roaming rules and partner networks | May offer multi-network profiles and centralized SIM management, depending on plan |
| SMS | Usually supported if included in plan | May be disabled or separately provisioned; confirm with provider |
| Data plan | Consumer data allowance/policy | Pooled device data, fleet management and enterprise billing may be available |

These are common differences, not universal guarantees. Ask the SIM provider for the exact APN, authentication, roaming policy, IP type, DNS, outbound firewall/port rules, SMS availability and monthly data allowance.

## What changes in firmware?

Edit `Firmware/Config/app_config.h`:

1. Set `ACTIVE_SIM_PROFILE` to `SIM_PROFILE_NORMAL` or `SIM_PROFILE_IOT`.
2. Enter the APN and optional username/password/auth type for the selected SIM.
3. Keep the MQTT broker host, port and topic unchanged unless the SIM's APN requires a private broker/VPN endpoint.

A normal SIM can usually connect outward to an Internet MQTT broker using a client-initiated connection even when it is behind CGNAT. A private IoT APN may not route to a public broker such as `test.mosquitto.org`; the operator may need to enable Internet breakout or provide a broker reachable through the APN/VPN and allow outbound TCP 1883 or TLS TCP 8883. An inbound public IP is not normally needed because MQTT is initiated by the gateway.

## Approximate mobile data

A 5-minute interval is 288 reports/day. A 20-node aggregate JSON report is expected to be around 2–3 kB depending on field lengths and the number of online nodes, or roughly 0.6–0.9 MB/day before TCP/IP, MQTT, keepalive, retransmission and TLS overhead. Measure actual modem counters after testing and choose a SIM plan with margin. MQTT keepalive traffic also consumes a small amount of data between reports.

## Security

The default `test.mosquitto.org:1883` setting is only for interoperability testing. It is a shared public test broker; do not publish credentials, personal data or production telemetry there. For deployment, use your own Mosquitto broker with per-device credentials and TLS certificate validation, preferably on port 8883. The current STM32 firmware example demonstrates non-TLS SIM7600 MQTT for a simple lab test; TLS certificate provisioning and the modem-specific `AT+CMQTTSSLCFG` sequence must be added and validated before production use.
