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
| Dcsm2 (the cluster/HUD slot manager) | `de.bmw.infotainment.dcsm.Dcsm2`, service 0xB05F (45151), v1.0. Methods 1–6 and events 0x8007–0x8009 match `native/cluster-render-vs2/dcsm/DCSM.md` exactly. |
| Guidance, GuidanceEventList, KombiIF | 0xFB1A v7, 0xFB1B v5, 0xB51B v1, all present |
| vsomeip | `libvsomeip.so.2.14.11` only (no v3) |
| RAMSES | `libramses-…so.19.0`, version 19.0.7 (upstream builds against 19.0.14) |
| vsomeip security for uid 5000 (hmi_5000) | not restricted |

**What can't work:** the Waze *map* on the cluster. The 19w26 `carplay` has
no Alternate Display (second screen) support, so the phone never sends a
cluster stream. The goal is the **HUD arrows**, read from Waze's turn card on
the centre screen.

## The three parts (they install beside the originals, under their own names)

| Part | Folder | Id on the unit | From |
|---|---|---|---|
| Renderer | `native/cluster-render-vs2` | `cluster-render-vs2` (units `cluster-render-vs2.*`, `/var/opt/cluster-render-vs2`, socket `/dev/shm/cluster-render-vs2/render.sock`) | robertnisipeanu's cluster-render 0.9.4 |
| Waze tool | `native/waze-hud-19w26` | `waze-hud-19w26` | JustAnotherPU's jap-waze-on-cluster 1.2.0 |
| App on the screen | `apps/waze_hud_19w26` | `waze_hud_19w26`, title "Waze HUD 2019", new RHMI UUIDs | JustAnotherPU's jap_waze_cluster 1.0.2 |

## What changed

**Renderer (`native/cluster-render-vs2`)**
- `dcsm/dcsm_client.cpp`, `src/dcsm2_link.h`: build on the vsomeip 2.14 API
  when `CRS_VSOMEIP2` is set (`request_event` takes `is_field`; there is no
  `unregister_subscription_status_handler`).
- `src/head_unit.*`, `src/launch.cpp`: on iDrive 7 without libvsomeip3 but
  with `libvsomeip.so.2`, start `cluster-render-idrive7-vs2` instead of
  refusing.
- `Makefile`: the `cluster-render-idrive7-vs2` target, built against the
  vsomeip 2.14.16 headers (`dcsm/third_party/vsomeip2`, MPL-2.0) and a stub
  made from the unit's own library's symbols.
- On-unit names changed to `cluster-render-vs2` (units, folders, socket),
  and `component.json` is for ID7 only, without the iDrive 8 binary.

**Waze tool (`native/waze-hud-19w26`), HUD arrows only**
- It never patches `carplay` or `aapd`: `patchd.js activate` and
  `deactivate` leave them as they ship, and Enable map / Android Auto are
  refused (`HUD_ONLY`). 19w26 CarPlay has no second display to unlock.
- Not installed: the boot recovery units (`boot`, `aa-boot`, `recovery`),
  the DLT `capture`, `hudguide` (19w26 has no ProjectedModeGuiding), and
  the drop-ins on `carplay.service` and `var-opt-ro.service`. `carplay` and
  `aapd` are out of recmgr.
- `hud_backend = image`: the arrow is drawn on cluster-render-vs2's `hud`
  target.
- `hud_without_stream = 1` (1.2.1): 19w26's CarPlay sends no cluster
  stream, and upstream turns the arrows on only while that stream is live,
  so on 19w26 they never came on. Now they follow Waze's card on the centre
  screen alone (no card: no arrow), with at most two screenshots a second.
- The guard against robertnisipeanu's Maps on cluster is off, because this
  tool doesn't patch CarPlay. Its units no longer wait for that tool to be
  removed.
- On-unit names: `waze-hud-19w26`, backups `*.w19-orig`, and it requires
  `cluster-render-vs2`.
- Tests: `patch/test/hud_only_test.js` replaces `conflict_test.js`;
  `recovery_test.js` and `units_test.js` check the HUD-only install.

## Status

| Check | Result |
|---|---|
| Renderer host tests (Mac) | pass |
| Renderer `cluster-render` and `cluster-render-idrive7` built for the unit (Docker, gcc 7.5) | built; RAMSES imports checked |
| vsomeip 2 objects compiled with the unit's gcc 7.5 (`-Werror`) | compile |
| `cluster-render-idrive7-vs2` linked | linked against `dcsm/abi/libvsomeip.so.2.symbols` (from a 19w26 unit's 2.14.11); vtable 56/56 |
| Centre-screen reading without `winston-grabber` | `ivi-screenshot-control` + `src/png_read.cpp`; `png_read_test`, `screen_grab_shots_test` pass |
| Store install (Branch) | `mgu-repo.json`, tools prebuilt in `native/*/prebuilt/` |
| Tool JavaScript tests | pass |
| App tests | pass |
| On the car | **not tested** |

## To do

1. Test on the car only with a backup, SSH working, and a clear way to turn
   it off: install from the Store (Branch `main`), start a Waze route on
   CarPlay, check the HUD and `journalctl -u waze-hud-19w26`.
2. Rebuild the prebuilt tools after any change to native/:
   `make -C native/cluster-render-vs2 target`,
   `make -C native/waze-hud-19w26 target`, then
   `tools/stage-prebuilt.py native/cluster-render-vs2 native/waze-hud-19w26`.

## Licenses

Each part keeps its own license: GPL-3.0-or-later (cluster-render,
waze-hud), MPL-2.0 (vsomeip headers and ABI files), zlib (tinf). See `LICENSE`,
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

**ثلاث أجزاء، كل واحد باسمه الخاص وينركب جنب الأصلي:**
- `cluster-render-vs2`: برنامج الرسم على المكتبة رقم 2.
- `waze-hud-19w26`: أداة ويز، أسهم على الـ HUD بس، وما تلمس CarPlay أبداً.
- `waze_hud_19w26`: التطبيق اللي يطلع في الشاشة باسم "Waze HUD 2019".

**الحالة:** الاختبارات على الماك نجحت، وبرنامج الرسم انبنى للسيارة. باقي
الربط النهائي لنسخة المكتبة رقم 2، وهذا يحتاج ملف من السيارة. **ما انجرب على
السيارة للحين.** الخطوات الباقية مكتوبة فوق تحت "To do".
