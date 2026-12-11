"""Memory shared only by the WebRTC bridge and the visible game process."""
import struct
import time

# Match stream.hpp. Metadata, 65536 stereo frames, then a BGRA back buffer.
AUDIO = 4096
RING = 65536
VIDEO = AUDIO + 4 * RING
SIZE = VIDEO + 3840 * 2160 * 4


class Pad:
    def __init__(self, memory):
        self.memory = memory
        self.last = -1

    def receive(self, packet):
        if not isinstance(packet, bytes) or len(packet) != 12:
            return False
        seq, buttons = struct.unpack_from("<IH", packet)
        if seq <= self.last or buttons & ~0x0f7f:
            return False
        self.last = seq
        self.memory[8:16] = packet[4:]
        struct.pack_into("<Q", self.memory, 0, time.monotonic_ns())
        return True

    def release(self):
        self.memory[:16] = bytes(16)
