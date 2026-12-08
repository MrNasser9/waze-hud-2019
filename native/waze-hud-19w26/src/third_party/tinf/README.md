# tinf 1.2.1

Joergen Ibsen's tiny inflate library (https://github.com/jibsen/tinf, tag
v1.2.1), zlib license (LICENSE). waze-hud-19w26 uses it to read the PNG
screenshots `ivi-screenshot-control` writes on 2019 head-unit software
(src/png_read.cpp).

Altered: `tinflate.c`, `adler32.c` and `tinfzlib.c` are renamed to `.cpp`
so the tool's C++ build compiles them. Their contents are unchanged.
