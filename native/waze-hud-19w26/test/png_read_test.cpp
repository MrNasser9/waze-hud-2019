// SPDX-License-Identifier: GPL-3.0-or-later
// waze-hud-19w26: png_to_luma against a Python reference (png_fixture.py):
// the whole image and a crop match byte for byte, and bad input is refused.
//   png_read_test <png> <luma> [<more png> <luma>...]
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/png_read.h"

static int failures;
static void ok(const std::string &name, bool c, const std::string &d = "")
{
    std::printf("%s %s%s\n", c ? "ok  " : "FAIL", name.c_str(), c || d.empty() ? "" : ("  - " + d).c_str());
    if (!c) failures++;
}
static std::vector<uint8_t> slurp(const char *p)
{
    std::ifstream f(p, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}

int main(int argc, char **argv)
{
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::vector<uint8_t> png = slurp(argv[i]), ref = slurp(argv[i + 1]);
        std::vector<uint8_t> y;
        unsigned w = 0, h = 0;
        std::string err;
        const std::string name = argv[i];
        ok(name + ": decodes", woc::png_to_luma(png.data(), png.size(), 1920, 720, woc::PngCrop(), &y, &w, &h, &err), err);
        ok(name + ": 1920x720", w == 1920 && h == 720);
        ok(name + ": luma matches the reference", y == ref);
        /* the card reader's crop only: inside it matches, outside stays 0 */
        woc::PngCrop c;
        c.x0 = 120, c.y0 = 0, c.x1 = 700, c.y1 = 220;
        std::vector<uint8_t> yc;
        ok(name + ": crop decodes", woc::png_to_luma(png.data(), png.size(), 0, 0, c, &yc, &w, &h, &err), err);
        bool in = true, out = true;
        for (unsigned r = 0; r < 720; r++)
            for (unsigned x = 0; x < 1920; x++) {
                const size_t k = (size_t)r * 1920 + x;
                if (x >= 120 && x < 700 && r < 220) in = in && yc[k] == ref[k];
                else out = out && yc[k] == 0;
            }
        ok(name + ": crop matches inside, untouched outside", in && out);
        ok(name + ": another size refused", !woc::png_to_luma(png.data(), png.size(), 1280, 720, c, &yc, &w, &h, &err));
        std::vector<uint8_t> cut(png.begin(), png.begin() + png.size() / 2);
        ok(name + ": a cut file refused", !woc::png_to_luma(cut.data(), cut.size(), 0, 0, c, &yc, &w, &h, &err));
    }
    const uint8_t junk[64] = {1, 2, 3};
    std::vector<uint8_t> y;
    unsigned w, h;
    std::string err;
    ok("not a PNG refused", !woc::png_to_luma(junk, sizeof junk, 0, 0, woc::PngCrop(), &y, &w, &h, &err));
    std::printf("%s\n", failures ? "FAILED" : "png_read_test: all passed");
    return failures ? 1 : 0;
}
