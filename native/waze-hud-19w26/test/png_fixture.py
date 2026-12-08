#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# waze-hud-19w26: fixtures for png_read_test, made with Python's own zlib
# (an independent encoder and decoder).
#   png_fixture.py card <card.pgm> <out.png> <out.luma>
#       the CarPlay card PGM placed at hud_card_roi's 120,0 on a 1920x720
#       RGB screen (grey pixels, so luma == the PGM), its rows cycling
#       through all five PNG filters
#   png_fixture.py luma <in.png> <out.luma>
#       a PNG decoded in Python to BT.601 luma, the reference for the C++
import struct, sys, zlib

def chunk(t, d):
    return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)

def paeth(a, b, c):
    p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else b if pb <= pc else c

def encode(w, h, rows, bpp):
    out, prev = bytearray(), bytes(w * bpp)
    for r, row in enumerate(rows):
        f = r % 5; enc = bytearray(len(row))
        for i, x in enumerate(row):
            a = row[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            pred = [0, a, b, (a + b) // 2, paeth(a, b, c)][f]
            enc[i] = (x - pred) & 255
        out += bytes([f]) + enc; prev = row
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 2 if bpp == 3 else 0, 0, 0, 0)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(bytes(out), 6)) + chunk(b'IEND', b'')

def decode_luma(data):
    p, idat = 8, b''
    while p < len(data):
        n, t = struct.unpack('>I4s', data[p:p + 8]); d = data[p + 8:p + 8 + n]
        if t == b'IHDR': w, h, depth, color = struct.unpack('>IIBB', d[:10])
        if t == b'IDAT': idat += d
        p += 12 + n
    bpp = {0: 1, 2: 3, 4: 2, 6: 4}[color]; raw = zlib.decompress(idat); stride = w * bpp
    prev, out = bytearray(stride), bytearray()
    for r in range(h):
        f = raw[r * (stride + 1)]; row = bytearray(raw[r * (stride + 1) + 1:(r + 1) * (stride + 1)])
        for i in range(stride):
            a = row[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            row[i] = (row[i] + [0, a, b, (a + b) // 2, paeth(a, b, c)][f]) & 255
        for x in range(w):
            s = row[x * bpp:x * bpp + bpp]
            out.append(s[0] if bpp < 3 else (s[0] * 77 + s[1] * 150 + s[2] * 29) >> 8)
        prev = row
    return w, h, bytes(out)

if sys.argv[1] == 'card':
    pgm = open(sys.argv[2], 'rb').read().split(b'\n', 3)
    cw, ch = map(int, pgm[1].split()); px = pgm[3]
    W, H, X, Y = 1920, 720, 120, 0
    luma = bytearray(W * H); rows = []
    for y in range(H):
        row = bytearray(W * 3)
        for x in range(W):
            v = px[(y - Y) * cw + (x - X)] if X <= x < X + cw and Y <= y < Y + ch else (x * 7 + y * 3) & 255
            row[x * 3:x * 3 + 3] = bytes((v, v, v)); luma[y * W + x] = v
        rows.append(bytes(row))
    open(sys.argv[3], 'wb').write(encode(W, H, rows, 3)); open(sys.argv[4], 'wb').write(bytes(luma))
elif sys.argv[1] == 'luma':
    w, h, l = decode_luma(open(sys.argv[2], 'rb').read()); open(sys.argv[3], 'wb').write(l)
