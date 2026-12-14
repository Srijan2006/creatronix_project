#!/usr/bin/env python3
"""Simulate the 20-node LoRa network and cellular MQTT gateway.

This is a desktop protocol/demo simulator. It does not simulate RF propagation.
The packet bytes and CRC layout mirror the embedded C LoRa protocol module.
"""
from __future__ import annotations
import argparse
import json
import random
import signal
import sys
import time
from pathlib import Path
import paho.mqtt.client as mqtt
from packet_protocol import encode_frame, decode_frame

DEVICE = "gw01"
BASE = f"lab/{DEVICE}"
TOPIC_TELEMETRY = f"{BASE}/telemetry"
TOPIC_COMMAND = f"{BASE}/command"
TOPIC_ACK = f"{BASE}/command_ack"
TYPE_POLL, TYPE_TELEMETRY, TYPE_COMMAND, TYPE_ACK = 1, 2, 3, 4
running = True
node_outputs = {i: 0 for i in range(1, 21)}


def make_client(client_id: str):
    return mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=client_id)


def simulated_lora_exchange(node_id: int, sequence: int, rng: random.Random) -> dict:
    """Gateway poll -> node telemetry -> gateway decode, all with CRC validation."""
    poll = encode_frame(TYPE_POLL, 0, node_id, sequence)
    if decode_frame(poll)["dst"] != node_id:
        raise RuntimeError("simulated node rejected poll")

    temp_centi = 2200 + node_id * 37 + rng.randint(-80, 80)
    humidity_centi = 4200 + node_id * 29 + rng.randint(-150, 150)
    battery_mv = max(3200, 4150 - node_id * 17 - rng.randint(0, 45))
    samples = sequence & 0xFFFF
    flags = node_outputs[node_id]
    payload = int(temp_centi).to_bytes(2, "little", signed=True)
    payload += int(humidity_centi).to_bytes(2, "little")
    payload += int(battery_mv).to_bytes(2, "little")
    payload += int(samples).to_bytes(2, "little") + bytes([flags])
    response = encode_frame(TYPE_TELEMETRY, node_id, 0, sequence, payload)
    decoded = decode_frame(response)
    p = decoded["payload"]
    return {
        "id": node_id,
        "online": True,
        "temperature_c": int.from_bytes(p[0:2], "little", signed=True) / 100.0,
        "humidity_pct": int.from_bytes(p[2:4], "little") / 100.0,
        "battery_mv": int.from_bytes(p[4:6], "little"),
        "samples": int.from_bytes(p[6:8], "little"),
        "rssi_dbm": -70 - (node_id % 23),
        "flags": p[8],
    }


def main():
    global running
    parser = argparse.ArgumentParser(description="Simulate STM32 LoRa-to-MQTT gateway")
    parser.add_argument("--broker", default="127.0.0.1", help="MQTT broker hostname/IP")
    parser.add_argument("--port", type=int, default=1883)
    parser.add_argument("--period", type=float, default=15.0,
                        help="Telemetry interval seconds (demo default 15; firmware default 300)")
    parser.add_argument("--nodes", type=int, default=20, choices=range(1, 21))
    parser.add_argument("--device", default=DEVICE)
    args = parser.parse_args()
    base = f"lab/{args.device}"
    topics = {"telemetry": f"{base}/telemetry", "command": f"{base}/command", "ack": f"{base}/command_ack"}
    rng = random.Random(20261214)
    seq = 0

    client = make_client(f"sim-gateway-{args.device}")

    def on_connect(c, userdata, flags, reason_code, properties):
        rc = getattr(reason_code, "value", reason_code)
        if rc == 0:
            print(f"[MQTT] Connected to {args.broker}:{args.port}; subscribed to {topics['command']}")
            c.subscribe(topics["command"], qos=1)
        else:
            print(f"[MQTT] Connect failed: {reason_code}")

    def on_message(c, userdata, msg):
        try:
            command = json.loads(msg.payload.decode("utf-8"))
            node_id = int(command["node_id"])
            cmd = int(command.get("command", 1))
            value = int(command["value"])
            command_id = int(command.get("command_id", 0)) & 0xFFFF
        except (ValueError, KeyError, TypeError, json.JSONDecodeError) as exc:
            print(f"[MQTT] Rejected command payload: {exc}")
            return
        if not (1 <= node_id <= args.nodes and cmd == 1 and value in (0, 1)):
            print("[GATEWAY] Command rejected: valid node 1..nodes, command=1, value=0/1")
            return
        cmd_payload = command_id.to_bytes(2, "little") + bytes([cmd]) + value.to_bytes(2, "little", signed=True)
        downlink = encode_frame(TYPE_COMMAND, 0, node_id, command_id, cmd_payload)
        node_rx = decode_frame(downlink)
        if node_rx["type"] == TYPE_COMMAND and node_rx["dst"] == node_id:
            node_outputs[node_id] = value
        ack_payload = command_id.to_bytes(2, "little") + b"\x00"
        ack_frame = encode_frame(TYPE_ACK, node_id, 0, command_id, ack_payload)
        ack = decode_frame(ack_frame)
        ack_json = {"device_id": args.device, "command_id": command_id,
                    "node_id": node_id, "status": "applied" if ack["payload"][2] == 0 else "failed",
                    "relay_state": node_outputs[node_id]}
        c.publish(topics["ack"], json.dumps(ack_json), qos=1)
        print(f"[LoRa DOWNLINK] gateway -> node {node_id:02d}: relay={value}; CRC OK")
        print(f"[LoRa ACK] node {node_id:02d} -> gateway; command_id={command_id}")

    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(args.broker, args.port, keepalive=60)
    client.loop_start()

    print("\nSIMULATED GATEWAY RUNNING")
    print(f"Polling {args.nodes} LoRa nodes; MQTT report interval={args.period:g}s")
    print(f"Telemetry: {topics['telemetry']}")
    print(f"Commands : {topics['command']}")
    print("Open the dashboard at http://127.0.0.1:5000 and send relay commands. Press Ctrl+C to stop.\n")
    try:
        while running:
            seq += 1
            cycle_start = time.time()
            nodes = []
            for node_id in range(1, args.nodes + 1):
                node = simulated_lora_exchange(node_id, seq, rng)
                nodes.append(node)
                print(f"[LoRa RX] node={node_id:02d} temp={node['temperature_c']:.2f}C "
                      f"humidity={node['humidity_pct']:.2f}% battery={node['battery_mv']}mV "
                      f"RSSI={node['rssi_dbm']}dBm CRC=OK")
            payload = {
                "device_id": args.device,
                "seq": seq,
                "uptime_ms": int(time.monotonic() * 1000),
                "period_s": args.period,
                "node_count": args.nodes,
                "online_count": sum(1 for n in nodes if n["online"]),
                "nodes": nodes,
            }
            info = client.publish(topics["telemetry"], json.dumps(payload, separators=(",", ":")), qos=1)
            info.wait_for_publish(timeout=10)
            print(f"[MQTT UP] published aggregate seq={seq} with {len(nodes)} nodes to {topics['telemetry']}\n")
            elapsed = time.time() - cycle_start
            end = time.time() + max(0.0, args.period - elapsed)
            while running and time.time() < end:
                time.sleep(min(0.25, end - time.time()))
    except KeyboardInterrupt:
        pass
    finally:
        running = False
        client.loop_stop()
        client.disconnect()
        print("Gateway simulator stopped.")

if __name__ == "__main__":
    main()
