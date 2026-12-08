// SPDX-License-Identifier: GPL-3.0-or-later
// waze-hud-19w26: ScreenGrab with the screenshooter (2019 software) against a
// stand-in for ivi-screenshot-control that copies a PNG to its -f file.
//   screen_grab_shots_test <dir> <card.png> <card.luma>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/screen_grab.h"
#include "log.h"

static int failures;
static void ok(const std::string &name, bool c)
{
    std::printf("%s %s\n", c ? "ok  " : "FAIL", name.c_str());
    if (!c) failures++;
}

int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    const std::string dir = argv[1], png = argv[2];
    std::ifstream lf(argv[3], std::ios::binary);
    const std::vector<uint8_t> ref((std::istreambuf_iterator<char>(lf)), {});
    /* the stand-in: --screenshot center -f <file>, as the unit's */
    const std::string shooter = dir + "/ivi-screenshot-control", args = dir + "/args";
    std::ofstream(shooter) << "#!/bin/sh\necho \"$@ $XDG_RUNTIME_DIR $WAYLAND_DISPLAY\" > " << args
                           << "\n[ \"$1\" = --screenshot ] && [ \"$3\" = -f ] || exit 3\ncp " << png << " \"$4\"\necho \"$4 written\"\n";
    chmod(shooter.c_str(), 0755);
    woc::ScreenGrabConfig c;
    c.mode = "auto";
    c.grabber = dir + "/no-winston-grabber";   /* absent: auto takes the screenshooter */
    c.shooter = shooter;
    c.shot_file = dir + "/screen.png";
    c.wayland_dir = dir;
    c.crop_x = 120, c.crop_y = 0, c.crop_w = 580, c.crop_h = 220;
    woc::ScreenGrab g(c);
    std::vector<uint8_t> y;
    ok("nothing before the arrows want it", !g.latest(&y, cld::now_ms(), 5000));
    g.want(true);
    bool got = false;
    for (int i = 0; i < 100 && !got; i++) {
        usleep(50 * 1000);
        got = g.latest(&y, cld::now_ms(), 5000);
    }
    ok("a frame from the screenshooter", got);
    bool same = y.size() == ref.size();
    for (unsigned r = 0; same && r < 220; r++)
        for (unsigned x = 120; x < 700; x++)
            if (y[(size_t)r * 1920 + x] != ref[(size_t)r * 1920 + x]) { same = false; break; }
    ok("the card's luma, as the card reader reads it", same);
    std::ifstream af(args);
    std::string a((std::istreambuf_iterator<char>(af)), {});
    ok("called as --screenshot center -f <file> with XDG_RUNTIME_DIR and wayland-0",
       a == "--screenshot center -f " + c.shot_file + " " + dir + " wayland-0\n");
    ok("state says screenshots", g.state().find("screenshots") != std::string::npos);
    g.want(false);
    usleep(400 * 1000);
    ok("no file left once off", access(c.shot_file.c_str(), F_OK) != 0);
    std::printf("%s\n", failures ? "FAILED" : "screen_grab_shots_test: all passed");
    return failures ? 1 : 0;
}
