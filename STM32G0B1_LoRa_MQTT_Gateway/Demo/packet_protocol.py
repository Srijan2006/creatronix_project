"""Desktop-side mirror of Firmware/Drivers/LoRa/lora_protocol.c."""
import struct
MAGIC1, MAGIC2, VERSION = 0xA5, 0x5A, 1

def crc16(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = ((crc >> 1) ^ 0xA001) if crc & 1 else crc >> 1
    return crc & 0xFFFF

def encode_frame(msg_type: int, src: int, dst: int, seq: int, payload: bytes=b"") -> bytes:
    if len(payload) > 220:
        raise ValueError("LoRa payload too long")
    header = struct.pack("<BBBBBBHB", MAGIC1, MAGIC2, VERSION, msg_type, src, dst, seq & 0xFFFF, len(payload))
    # Header wire layout is 2 magic + version + type + src + dst + sequence(LE) + payload_length.
    body = header + payload
    return body + struct.pack("<H", crc16(body))

def decode_frame(raw: bytes) -> dict:
    if len(raw) < 11:
        raise ValueError("short frame")
    if raw[0:3] != bytes((MAGIC1, MAGIC2, VERSION)):
        raise ValueError("bad magic/version")
    payload_len = raw[8]
    if len(raw) != 11 + payload_len:
        raise ValueError("length mismatch")
    if crc16(raw[:-2]) != struct.unpack("<H", raw[-2:])[0]:
        raise ValueError("CRC mismatch")
    return {"type": raw[3], "src": raw[4], "dst": raw[5],
            "seq": struct.unpack("<H", raw[6:8])[0], "payload": raw[9:-2]}
