# waze-hud-19w26

Waze's turn arrows on the BMW HUD, for **iDrive 7 head units still on 2019
software (19w26)**: units that ship vsomeip 2.14 and no `libvsomeip3.so.3`.

On those units the upstream renderer, `cluster-render`, logs
`software without vsomeip 3 is not supported (no libvsomeip3.so.3)` and stays
idle, so Waze HUD shows nothing. This fork adds a build of the renderer on
the unit's own vsomeip 2.14.

> **Status: work in progress, not tested on a car.** Nothing here has been
> built for the head unit or installed yet.

## Why it can work (read-only probe of a 19w26 unit, 2026-12-08)

| What the tool needs | On the 19w26 unit |
|---|---|
| Dcsm2 (the cluster/HUD slot manager) | `de.bmw.infotainment.dcsm.Dcsm2`, service 0xB05F (45151), v1.0. Methods 1–6 and events 0x8007–0x8009 match `native/cluster-render/dcsm/DCSM.md` exactly. |
| Guidance, GuidanceEventList, KombiIF | 0xFB1A v7, 0xFB1B v5, 0xB51B v1, all present |
| vsomeip | `libvsomeip.so.2.14.11` only (no v3) |
| RAMSES | `libramses-…so.19.0`, version 19.0.7 (upstream builds against 19.0.14) |
| vsomeip security for uid 5000 (hmi_5000) | not restricted |

**What can't work:** the Waze *map* on the cluster. The 19w26 `carplay` has
no Alternate Display (second screen) support, so the phone never sends a
cluster stream. The goal is the **HUD arrows**, read from Waze's turn card on
the centre screen.

## What changed

- `native/cluster-render` is robertnisipeanu/idrive-apps' cluster-render 0.9.4,
  the version the Store installs, with these changes:
  - `dcsm/dcsm_client.cpp`, `src/dcsm2_link.h`: build on the vsomeip 2.14
    API when `CRS_VSOMEIP2` is set (`request_event` takes `is_field`; there is
    no `unregister_subscription_status_handler`).
  - `src/head_unit.*`, `src/launch.cpp`: on iDrive 7 without libvsomeip3 but
    with `libvsomeip.so.2`, start `cluster-render-idrive7-vs2` instead of
    refusing.
  - `Makefile`: a `cluster-render-idrive7-vs2` target built against the
    vsomeip 2.14.16 headers (`dcsm/third_party/vsomeip2`, MPL-2.0) and a stub
    made from the unit's own library's symbols.
  - `test/head_unit_test.cpp`: covers the vsomeip 2 check.
- `native/cluster-render-0.3.7`: the copy upstream waze-hud builds its own
  tool against (unchanged).
- `native/jap-waze-on-cluster/Makefile`: points at that copy.

## To do

1. From the car (read-only): copy `/usr/lib/libvsomeip.so.2.14.11` and
   `libramses…so.19.0` to the Mac, then run
   `dcsm/tools/abi.py dump` to make `dcsm/abi/libvsomeip.so.2.symbols`.
   Check that the vsomeip 2.14.16 headers' `application` vtable matches
   2.14.11's, and that our RAMSES imports exist in 19.0.7.
2. Check that `winston-grabber` (the centre-screen grab the HUD card reader
   uses) exists on 19w26.
3. Build: `make -C native/cluster-render target` (needs Docker, linux/amd64).
4. Packaging as its own app beside the original. The original Waze HUD
   stays off while robertnisipeanu's Maps on cluster is installed, and its
   carplay patch must stay off on 19w26.
5. Test on the car only with a backup, SSH working, and a clear way to turn
   it off.

## Licenses

Each part keeps its own license: GPL-3.0-or-later (cluster-render,
waze-hud), MPL-2.0 (vsomeip headers and ABI files). See `LICENSE`,
`LICENSES/`, `NOTICE` and `NOTICE-19w26`.

---

## بالعربي

تطبيق يطلع أسهم ويز على الـ HUD في سيارات BMW اللي سوفتوير شاشتها قديم
(19w26، سنة 2019).

**المشكلة:** برنامج الرسم الأصلي (`cluster-render`) يحتاج مكتبة
`libvsomeip3`، وهذي ما تجي مع سوفتوير 2019. فيوقف ويطلع رسالة "نقص في
المكتبة".

**الحل:** نبني نسخة من البرنامج على المكتبة القديمة (vsomeip 2.14) اللي
موجودة في السيارة. فحصنا السيارة وطلعت خدمة DCSM موجودة وأرقامها مطابقة.

**اللي ما يمديه يشتغل:** خريطة ويز داخل العداد، لأن CarPlay القديم ما فيه
ميزة الشاشة الثانية. اللي نشتغل عليه الأسهم على الـ HUD.

**الحالة:** شغل مستمر، ما انبنى للسيارة ولا انجرب عليها للحين. الخطوات
الباقية مكتوبة فوق تحت "To do".
