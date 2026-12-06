import struct
import unittest
import zlib
from ocworld.runtime import validate_png

class PNGTest(unittest.TestCase):
    def test_complete_and_corrupt_capture(self):
        def chunk(kind,payload):
            return struct.pack('>I',len(payload))+kind+payload+struct.pack('>I',zlib.crc32(kind+payload)&0xffffffff)
        data=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',1,1,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b'\0\xff\xff\xff'))+chunk(b'IEND',b'')
        self.assertEqual(validate_png(data),(1,1))
        for broken in (data[:8],data[:-1],data[:40]+b'X'+data[41:]):
            with self.assertRaises(ValueError):validate_png(broken)
