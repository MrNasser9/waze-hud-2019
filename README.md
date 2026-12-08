# Waze HUD 2019

Waze's turn arrows on the head-up display, for BMWs with **iDrive 7 still on
2019 head-unit software** (I-Step 19w26 and similar).

> ⚠️ **Not tested on a car yet.** The vsomeip 2 build isn't linked yet, and
> there are no install packages. Don't install anything from here on a car
> until a release says it was tested. See [Status](#status).

[العربية](#بالعربي)

## The problem it solves

On iDrive 7 there are community apps (installed through the mgu Store) that
show Waze on the instrument cluster and its arrows on the HUD:
robertnisipeanu's **Maps on cluster** and JustAnotherPU's **Waze HUD**. Both
draw through a shared renderer, `cluster-render`.

On cars whose head unit still runs **2019 software**, they don't work.
The renderer starts and then stays idle, with this in its log:

```
head unit: software without vsomeip 3 is not supported (no libvsomeip3.so.3): nothing is drawn on the cluster or the HUD; the service stays idle
```

The apps then say **not supported**, or that a **library is missing** and the
car needs an update. 2019 software ships **vsomeip 2.14**, not vsomeip 3, and
the usual answer is a full I-Step update, which not every owner can get.

This project rebuilds the renderer on the **vsomeip 2.14 the car already
has**, so the Waze **HUD arrows** can work without that update.

## What it does and doesn't do

| | |
|---|---|
| ✅ Waze's next turn on the HUD | Waze's turn card on the centre screen (arrow, distance) is read and the arrow is drawn on the HUD. |
| ❌ The Waze **map** on the cluster | Not possible on 2019 software: its CarPlay has no second-display (cluster) stream, so the phone never sends a map. That needs the I-Step update. |
| ❌ Android Auto | iDrive 7 got Android Auto in 2020 software. |
| ✅ CarPlay left alone | It never patches or restarts CarPlay. |

## Why it can work

A read-only check of a 2019 unit (no changes made) found what the renderer
needs, with the same IDs as on newer software:

| What the renderer needs | On the 2019 unit |
|---|---|
| Dcsm2, the cluster/HUD display-slot manager | present, service 0xB05F v1.0, the same methods and events |
| Guidance, GuidanceEventList, KombiIF | present: 0xFB1A v7, 0xFB1B v5, 0xB51B v1 |
| vsomeip | **2.14.11** only (no v3), the only gap |
| vsomeip permissions for the HMI user (uid 5000) | not restricted |

So the gap is the library API, not the car's services. The renderer's
connection code (about 900 lines) is ported to vsomeip 2.14.

## What's in it

Three parts. Each installs **beside** the originals under its own name, so
nothing of theirs is replaced:

| Part | Id | What it is |
|---|---|---|
| Renderer | `cluster-render-vs2` | robertnisipeanu's cluster-render 0.9.4, plus a vsomeip 2 build (`cluster-render-idrive7-vs2`), started only on units without vsomeip 3 |
| Waze tool | `waze-hud-19w26` | JustAnotherPU's Waze HUD tool, HUD arrows only, with CarPlay never patched |
| App | `waze_hud_19w26` | the iDrive app, "Waze HUD 2019" |

Technical details, what changed, and the to-do list are in
[README-19w26.md](README-19w26.md). The original project's README is in
[README-upstream.md](README-upstream.md).

## Status

| Step | |
|---|---|
| vsomeip 2 port of the renderer | done; compiles with the head unit's gcc 7.5 |
| Renderer tests (unit toolchain, Docker) | pass |
| Tool, app and release tests | pass |
| Final link of the vsomeip 2 build | done; checked against a 19w26 unit's `libvsomeip.so.2.14.11` (vtable, 604 symbols) and RAMSES 19.0.7 |
| Centre-screen reading | 19w26 has no `winston-grabber`; the tool takes screenshots with the unit's own `ivi-screenshot-control` and reads the PNG (tested on a real 19w26 screenshot) |
| Store install from source (Branch) | ready: `mgu-repo.json` at the root, tools committed prebuilt |
| Tested on a car | **no** |

## Install from the Store (Branch)

**Untested on a car.** Take a coding backup first, and keep SSH working.

1. In the mgu Store on the car: **Sources → Add**, `MrNasser9/waze-hud-2019`,
   read as **Branch** `main`.
2. Install **Waze HUD 2019**. The Store installs `cluster-render-vs2` and
   `waze-hud-19w26` (tools, prebuilt in `native/*/prebuilt/`) first, then
   builds the app on the head unit.
3. Start a route in Waze on CarPlay: the next turn's arrow should show on
   the HUD.

To turn it off, remove the app and both tools in the Store.

The prebuilt tools are made with `make -C native/<tool> target` (Docker)
and `tools/stage-prebuilt.py native/cluster-render-vs2 native/waze-hud-19w26`.

## Requirements

- BMW with iDrive 7 (MGU), the 12.3" screen, a HUD, and CarPlay.
- 2019 head-unit software (vsomeip 2, no `libvsomeip3.so.3`).
- Root SSH and the mgu Store installed.
- A coding backup (BimmerCode) before anything else.

Use it on your own car, at your own risk.

## Credits and licenses

- **cluster-render**: Robert Nisipeanu
  ([idrive-apps](https://github.com/robertnisipeanu/idrive-apps)),
  GPL-3.0-or-later.
- **Waze HUD**: JustAnotherPU
  ([waze-hud](https://github.com/JustAnotherPU/waze-hud)),
  GPL-3.0-or-later.
- **vsomeip** headers: COVESA, MPL-2.0.
- **tinf** (PNG inflate): Joergen Ibsen, zlib license.

This is a modified version of their work. Changes are listed in
[NOTICE-19w26](NOTICE-19w26), and each file keeps its original license
header. Not affiliated with BMW, Waze, Google or Apple; the names only say
what it works with.

---

## بالعربي

### وش المشكلة اللي يحلها؟

في سيارات BMW اللي فيها iDrive 7 فيه تطبيقات من المتجر (mgu Store) تطلع ويز في
العداد وأسهمه على الـ HUD، مثل **Maps on cluster** و **Waze HUD**.

بس في السيارات اللي **سوفتوير شاشتها قديم (2019)** ما تشتغل. تطلع لك رسالة
**"غير مدعوم"** أو **"نقص في المكتبة، لازم تحدث"**. السبب إن هالتطبيقات تحتاج
مكتبة اسمها `libvsomeip3`، وسوفتوير 2019 فيه النسخة القديمة منها (vsomeip 2.14).
والحل المعتاد تحديث I-Step كامل، وهذا مو متاح لكل أحد.

**هذا المشروع يعيد بناء برنامج الرسم على المكتبة القديمة اللي في السيارة أصلاً**،
عشان تشتغل **أسهم ويز على الـ HUD** بدون تحديث.

### وش يسوي ووش ما يسوي

- ✅ **أسهم ويز على الـ HUD:** يقرأ السهم والمسافة من كرت ويز في الشاشة الكبيرة.
- ❌ **خريطة ويز داخل العداد:** مستحيلة على سوفتوير 2019، لأن CarPlay القديم
  ما فيه ميزة الشاشة الثانية. هذي تحتاج تحديث.
- ❌ **Android Auto:** انضاف لـ iDrive 7 في سوفتوير 2020.
- ✅ **CarPlay ما ينلمس:** ما يتعدل ولا يعاد تشغيله.

### ليش ممكن يشتغل؟

فحصنا سيارة على سوفتوير 2019، قراءة بس بدون أي تغيير. لقينا كل خدمات BMW اللي
يحتاجها البرنامج موجودة **بنفس الأرقام** اللي في السوفتوير الجديد. الفرق الوحيد
هو إصدار المكتبة، وهذا اللي عدلناه.

### الحالة

⚠️ **ما انجرب على سيارة للحين.** الربط مع مكتبة 2019 خلص وانفحص على ملفات
سيارة حقيقية، وقراءة الشاشة صارت بأداة السيارة نفسها (`ivi-screenshot-control`)
لأن `winston-grabber` مو موجود في 2019.

### التركيب من المتجر

1. خذ نسخة احتياطية للكودنق قبل أي شي.
2. في المتجر بالسيارة: **Sources → Add** واكتب `MrNasser9/waze-hud-2019`
   واختار **Branch** `main`.
3. ركّب **Waze HUD 2019**، والمتجر يركب الأداتين قبله.
4. شغّل مسار في ويز على الكاربلاي، والمفروض يطلع السهم في الـHUD.

وللإلغاء: احذف التطبيق والأداتين من المتجر.

### الشكر

مبني على شغل **Robert Nisipeanu** (برنامج الرسم cluster-render) و
**JustAnotherPU** (Waze HUD)، برخصة GPL-3.0. وكل التعديلات مكتوبة في
`NOTICE-19w26`.
