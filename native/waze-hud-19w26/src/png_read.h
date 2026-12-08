// SPDX-License-Identifier: GPL-3.0-or-later
// waze-hud-19w26 (2026-12): reads the PNG screenshots ivi-screenshot-control
// writes on 2019 head-unit software, which has no winston-grabber.
/* Decodes an 8-bit, non-interlaced PNG (grey, RGB or RGBA: what the unit's
 * screenshooter writes is 1920x720 RGB) into BT.601 luma, as ScreenGrab's
 * BGRA path does. Only rows y0..y1 and columns x0..x1 are converted; the
 * rest of *y is left as it is. Inflate: tinf (third_party/tinf). */
#ifndef WOC_PNG_READ_H
#define WOC_PNG_READ_H

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace woc {

struct PngCrop {
    unsigned x0 = 0, y0 = 0, x1 = 0, y1 = 0;   /* x1 or y1 0: the whole image */
};

/* PNG bytes to luma (w*h bytes in *y, resized when it is not). false with
 * *err on anything it does not read: another size than want_w x want_h
 * (0: any), a bit depth other than 8, interlace, palette, a bad CRC-free
 * structure or a short or corrupt stream. */
bool png_to_luma(const uint8_t *png, size_t n, unsigned want_w, unsigned want_h, const PngCrop &crop,
                 std::vector<uint8_t> *y, unsigned *w, unsigned *h, std::string *err);

}  // namespace woc

#endif
