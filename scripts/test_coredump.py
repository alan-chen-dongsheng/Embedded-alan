"""Host-only tests. No probe needed."""
import struct
import unittest
import zlib

from dump_coredump import MAGIC, pack_dump, parse_record, unpack_dump


def fixture(data, build=bytes(20)):
    buf = bytearray(128) + data
    buf[16:36] = build
    struct.pack_into("<I", buf, 12, 1)
    struct.pack_into("<III", buf, 0, MAGIC, len(data), zlib.crc32(buf[12:]))
    return buf


class DumpTests(unittest.TestCase):
    def test_dump(self):
        for flag in (0, 1):
            header = b"cC\x03\x00" + struct.pack("<I", flag) + bytes(80+132*flag)
            regions = {0x20000000: bytes(128), 0xe000ed28: bytes(20)}
            data = pack_dump(header, regions)
            self.assertEqual(unpack_dump(data), (header, regions))
            buf = fixture(data)
            self.assertEqual(parse_record(buf)[1], data)
            buf[-1] ^= 1
            with self.assertRaises(ValueError):
                parse_record(buf)
            with self.assertRaises(ValueError):
                unpack_dump(data[:-1])

    def test_no_frame(self):
        self.assertEqual(parse_record(fixture(b""))[1], b"")
        with self.assertRaises(ValueError):
            parse_record(bytes(128))


if __name__ == "__main__":
    unittest.main()
