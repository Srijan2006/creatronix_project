import unittest
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Demo"))
from packet_protocol import encode_frame, decode_frame

class FrameTests(unittest.TestCase):
    def test_roundtrip(self):
        raw = encode_frame(2, 7, 0, 0x1234, b"\x01\x02\x03")
        decoded = decode_frame(raw)
        self.assertEqual(decoded["type"], 2)
        self.assertEqual(decoded["src"], 7)
        self.assertEqual(decoded["dst"], 0)
        self.assertEqual(decoded["seq"], 0x1234)
        self.assertEqual(decoded["payload"], b"\x01\x02\x03")

    def test_crc_rejects_corruption(self):
        raw = bytearray(encode_frame(1, 0, 3, 4))
        raw[4] ^= 0x01
        with self.assertRaises(ValueError):
            decode_frame(bytes(raw))

if __name__ == "__main__":
    unittest.main()
