#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
# Copyright (C) 2026 Hound Protocol and contributors
"""Independent reference writer for QAR v1, written from the QAR layout that Taylor describes in
docs/runtime-archive-builder.md of Diamond Dogs Together (facts only, no code taken). It makes the same
sample archive as archive_test.cpp so a typo in a constant cannot hide behind a round trip
(writer and reader share their constants in C++). Prints the sample's SHA-256.

  python3 qar_reference.py [out.dat]
"""
import hashlib, struct, sys, zlib

HEADER_MASK = [0x41441043, 0x11C22050, 0xD05608C3, 0x532C7319, 0x41441043, 0x41441043, 0x11C22050]
SECTION_MASK = [0x41441043, 0x11C22050, 0xD05608C3, 0x532C7319]
MD5_MASK = [0x532C7319, 0x41441043, 0x41441043, 0x11C22050]
T = [0xBB8ADEDB, 0x65229958, 0x08453206, 0x88121302, 0x4C344955, 0x2C02F10C, 0x4887F823, 0xF3818583]
FLAGS = 0x3011E0


def scramble(data, hash_low):
    out = bytearray(data)
    for p in range(len(out)):
        k = 2 * ((hash_low + (8 * (p // 8)) // 11) % 4)
        key = struct.pack("<II", T[k], T[k + 1])
        out[p] ^= key[p % 8]
    return bytes(out)


def align(v):
    return (v + 1023) // 1024 * 1024


def make(entries):
    n = len(entries)
    data_start = align(32 + 8 * n)
    pos, places = data_start, []
    for e in entries:
        places.append(pos)
        pos = align(pos + 32 + len(e["payload"]))
    out = bytearray(pos)
    out[0:4] = b"SQAR"
    fields = [FLAGS, n, 0, pos >> 10, data_start, 1, 0]
    for i, f in enumerate(fields):
        out[4 + 4 * i:8 + 4 * i] = struct.pack("<I", f ^ HEADER_MASK[i])
    for i, e in enumerate(entries):
        h = e["hash"]
        value = (places[i] >> 10) << 40 | (h & 0xFF) << 32 | h >> 32
        lo = (value & 0xFFFFFFFF) ^ SECTION_MASK[(i + (8 * i) // 5) % 4]
        hi = (value >> 32) ^ SECTION_MASK[(i + (8 * i + 4) // 5) % 4]
        out[32 + 8 * i:40 + 8 * i] = struct.pack("<II", lo, hi)
        md5 = hashlib.md5(e["plain"]).digest()
        head = struct.pack("<II", (h & 0xFFFFFFFF) ^ 0x41441043, (h >> 32) ^ 0x41441043)
        head += struct.pack("<II", len(e["payload"]) ^ 0x11C22050, len(e["plain"]) ^ 0xD05608C3)
        for k in range(4):
            head += struct.pack("<I", struct.unpack("<I", md5[4 * k:4 * k + 4])[0] ^ MD5_MASK[k])
        at = places[i]
        out[at:at + 32] = head
        out[at + 32:at + 32 + len(e["payload"])] = scramble(e["payload"], h & 0xFFFFFFFF)
    return bytes(out)


def sample():
    stored = bytes((i * 7 + 3) % 251 for i in range(700))
    fixed = b"Joint Operations archive test. " * 40
    return make([
        {"hash": 0x522b497af5579ed6, "plain": stored, "payload": stored},
        {"hash": 0xed53497af5579ed6, "plain": fixed, "payload": zlib.compress(fixed, 9)},
        {"hash": 0x18e19c9e359926d7, "plain": b"ok", "payload": b"ok"},
    ])


if __name__ == "__main__":
    data = sample()
    if len(sys.argv) > 1:
        open(sys.argv[1], "wb").write(data)
    print(hashlib.sha256(data).hexdigest())
