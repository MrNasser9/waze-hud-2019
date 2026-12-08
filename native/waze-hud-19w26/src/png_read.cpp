// SPDX-License-Identifier: GPL-3.0-or-later
// waze-hud-19w26 (2026-12): see png_read.h.
#include "png_read.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "third_party/tinf/tinf.h"

namespace woc {

namespace {

uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

int paeth(int a, int b, int c)
{
    const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}

bool fail(std::string *err, const char *why)
{
    if (err) *err = why;
    return false;
}

}  // namespace

bool png_to_luma(const uint8_t *png, size_t n, unsigned want_w, unsigned want_h, const PngCrop &crop,
                 std::vector<uint8_t> *y, unsigned *w_out, unsigned *h_out, std::string *err)
{
    static const uint8_t kSig[8] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    if (n < 8 + 25 || std::memcmp(png, kSig, 8) != 0)
        return fail(err, "not a PNG");
    unsigned w = 0, h = 0, bpp = 0;
    std::vector<uint8_t> z;   /* the IDAT chunks, joined: one zlib stream */
    bool ihdr = false, end = false;
    for (size_t p = 8; p + 12 <= n && !end;) {
        const uint32_t len = be32(png + p);
        if (len > n - p - 12)
            return fail(err, "chunk runs past the end");
        const uint8_t *type = png + p + 4, *data = png + p + 8;
        if (!std::memcmp(type, "IHDR", 4)) {
            if (len != 13)
                return fail(err, "bad IHDR");
            w = be32(data), h = be32(data + 4);
            const uint8_t depth = data[8], color = data[9], interlace = data[12];
            if (depth != 8)
                return fail(err, "bit depth is not 8");
            if (interlace)
                return fail(err, "interlaced");
            bpp = color == 0 ? 1 : color == 2 ? 3 : color == 4 ? 2 : color == 6 ? 4 : 0;
            if (!bpp)
                return fail(err, "palette PNG");
            if (!w || !h || w > 8192 || h > 8192)
                return fail(err, "size out of range");
            ihdr = true;
        } else if (!std::memcmp(type, "IDAT", 4)) {
            z.insert(z.end(), data, data + len);
        } else if (!std::memcmp(type, "IEND", 4)) {
            end = true;
        }
        p += 12 + len;
    }
    if (!ihdr || z.empty())
        return fail(err, "no IHDR or IDAT");
    if ((want_w && w != want_w) || (want_h && h != want_h))
        return fail(err, "another size than the screen's");
    const size_t stride = (size_t)w * bpp;
    std::vector<uint8_t> raw((stride + 1) * h);
    unsigned got = (unsigned)raw.size();
    if (tinf_zlib_uncompress(raw.data(), &got, z.data(), (unsigned)z.size()) != TINF_OK || got != raw.size())
        return fail(err, "corrupt or short image data");

    const unsigned x0 = std::min(crop.x0, w), y0 = std::min(crop.y0, h);
    const unsigned x1 = crop.x1 ? std::min(crop.x1, w) : w, y1 = crop.y1 ? std::min(crop.y1, h) : h;
    if (y->size() != (size_t)w * h)
        y->assign((size_t)w * h, 0);
    /* Unfilter every row up to y1 (each depends on the one above), in place:
     * row r's pixels at raw[r*(stride+1)+1 ...]. */
    std::vector<uint8_t> zero(stride, 0);
    for (unsigned r = 0; r < y1; r++) {
        uint8_t *cur = &raw[(size_t)r * (stride + 1)];
        const uint8_t filter = cur[0];
        uint8_t *px = cur + 1;
        const uint8_t *up = r ? &raw[(size_t)(r - 1) * (stride + 1) + 1] : zero.data();
        switch (filter) {
        case 0: break;
        case 1: for (size_t i = bpp; i < stride; i++) px[i] = (uint8_t)(px[i] + px[i - bpp]); break;
        case 2: for (size_t i = 0; i < stride; i++) px[i] = (uint8_t)(px[i] + up[i]); break;
        case 3:
            for (size_t i = 0; i < stride; i++)
                px[i] = (uint8_t)(px[i] + ((i >= bpp ? px[i - bpp] : 0) + up[i]) / 2);
            break;
        case 4:
            for (size_t i = 0; i < stride; i++)
                px[i] = (uint8_t)(px[i] + paeth(i >= bpp ? px[i - bpp] : 0, up[i], i >= bpp ? up[i - bpp] : 0));
            break;
        default: return fail(err, "unknown row filter");
        }
        if (r < y0)
            continue;
        uint8_t *out = &(*y)[(size_t)r * w];
        for (unsigned x = x0; x < x1; x++) {
            const uint8_t *s = px + (size_t)x * bpp;
            out[x] = bpp < 3 ? s[0] : (uint8_t)((s[0] * 77 + s[1] * 150 + s[2] * 29) >> 8);   /* RGB, BT.601 */
        }
    }
    *w_out = w, *h_out = h;
    return true;
}

}  // namespace woc
