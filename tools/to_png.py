"""Encode the renderer's P6 stream as a PNG with no metadata."""

import struct
import sys
import zlib
from pathlib import Path


def chunk(name, data):
    return (
        struct.pack(">I", len(data))
        + name
        + data
        + struct.pack(">I", zlib.crc32(name + data))
    )


def encode(raw):
    magic, dims, scale, pixels = raw.split(b"\n", 3)
    w, h = map(int, dims.split())
    if magic != b"P6" or scale != b"255" or min(w, h) < 1 or len(pixels) != 3 * w * h:
        raise ValueError("expected an 8-bit P6 render")
    rows = b"".join(b"\0" + pixels[i : i + 3 * w] for i in range(0, len(pixels), 3 * w))
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">2I5B", w, h, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(rows, 9))
        + chunk(b"IEND", b"")
    )


if __name__ == "__main__":
    Path(sys.argv[2]).write_bytes(encode(Path(sys.argv[1]).read_bytes()))
