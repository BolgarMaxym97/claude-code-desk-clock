#!/usr/bin/env python3
"""Pack env:ultra for the stock updater of the GeekMagic SmallTV-Ultra: pack-ultra.py firmware.bin out.bin

The stock firmware has a 1 MB application area and accepts at most 532480 bytes, so the image is gzipped and the
bootloader unpacks it. Flash is written in 4-byte words and the bootloader reads the unpacked size from the last
4 bytes, so the file is padded to a multiple of 4 through the name field of the gzip header.
"""
import gzip
import struct
import sys
import zlib

LIMIT = 532480


def pack(image: bytes) -> bytes:
    c = zlib.compressobj(9, zlib.DEFLATED, -15)
    body = c.compress(image) + c.flush() + struct.pack("<II", zlib.crc32(image), len(image))
    size = 10 + 1 + len(body)  # header, end of the name, data
    return b"\x1f\x8b\x08\x08\0\0\0\0\x02\xff" + b"u" * (-size % 4) + b"\0" + body


if __name__ == "__main__":
    image = open(sys.argv[1], "rb").read()
    out = pack(image)
    if image[0] != 0xE9 or len(out) % 4 or gzip.decompress(out) != image:
        sys.exit("bad image")
    if len(out) > LIMIT:
        sys.exit(f"too big for the stock updater: {len(out)} > {LIMIT}")
    open(sys.argv[2], "wb").write(out)
    print(f"{sys.argv[2]}: {len(out)} bytes (limit {LIMIT})")
