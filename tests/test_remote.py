"""The remote pad carries a complete P2 sample, never a key or a host command."""
import struct
import unittest
from remote.bridge import Pad, SIZE


class RemoteControl(unittest.TestCase):
    def test_newest_pad_only_and_release(self):
        memory = bytearray(SIZE)
        pad = Pad(memory)
        sample = struct.pack("<IH4b2B", 7, 0x140, -90, 0, 0, 65, 255, 0)
        for invalid in (None, "hi", b"", sample[:-1], sample + b"x", bytes(4) + b"\xff"*8):
            self.assertFalse(pad.receive(invalid))
        self.assertEqual(memory[:16], bytes(16))
        self.assertTrue(pad.receive(sample))
        self.assertFalse(pad.receive(sample))
        self.assertFalse(pad.receive(struct.pack("<I", 6) + bytes(8)))
        self.assertEqual(memory[8:16], sample[4:])
        self.assertTrue(struct.unpack_from("<Q", memory)[0])
        self.assertEqual(memory[16:32], bytes(16))
        pad.release()
        self.assertEqual(memory[:16], bytes(16))
