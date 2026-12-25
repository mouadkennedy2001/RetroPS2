# VBlank Diagnostic Clock / ساعة VBlank التشخيصية

**EN** — Stage 3 adds an optional, cycle-driven VBlank event source for diagnostic runs. When enabled, EE cycles raise INTC `VBlankStart` (line 2) once per configured frame period and `VBlankEnd` (line 3) after a configurable end delay. Pending VBlank lines are also mapped to EE `Cause.IP` bits (diagnostic routing) so the EE interrupt delivery path can be exercised. The source is **disabled by default**, so existing diagnostic runs remain deterministic.

**AR** — تضيف المرحلة 3 مصدر أحداث VBlank اختيارياً يُدار بدورات EE أثناء التشغيلات التشخيصية. عند تفعيله، يرفع INTC `VBlankStart` (الخط 2) مرة كل فترة إطار قابلة للضبط، و`VBlankEnd` (الخط 3) بعد تأخير قابل للضبط. تُوجَّه خطوط VBlank المعلّقة أيضاً إلى بتات EE `Cause.IP` (توجيه تشخيصي) لاختبار مسار تسليم المقاطعة إلى EE. وهو **معطّل افتراضياً** لتبقى التشغيلات التشخيصية السابقة حتمية.

---

## Host API / واجهة المضيف

```cpp
void setVBlankEnabled(bool enabled);
bool vBlankEnabled() const;
void setVBlankFrameCycles(uint64_t cycles);      // clamped to [1024, 1<<30]
uint64_t vBlankFrameCycles() const;
void setVBlankEndDelayCycles(uint64_t cycles);   // clamped to [1, frameCycles-1]
uint64_t vBlankEndDelayCycles() const;
uint64_t vBlankFrameCount() const;
std::string vBlankStatusText() const;
uint8_t eeInterruptPendingMask() const;
std::string schedulerStatusText() const;
```

- Defaults: `frameCycles = 2457600` (~147.456 MHz / 60 Hz) and `endDelayCycles = 245760` (~1/10 frame). These are **diagnostic defaults only**, not validated PS2 video timing.
- `init()`, `loadBios()`, and `loadElf()` reset runtime counters (`frameCount`, phase, end-fired) while **preserving** the enabled flag and configured periods (`loadElf()` resets INTC status/mask).
- Both `stepEE()` and `runEEDiagnostic()` tick the source with the EE cycles consumed by each instruction, immediately after the timer tick.
- `vBlankStatusText()` prints `vblank enabled=<0|1> frame_cycles=... end_delay=... frames=... phase=... start_mask=0x... end_mask=0x...` plus the current `intcStatusText()`.
- `schedulerStatusText()` prepends `ee_ip=0x..` (pending EE interrupt mask) to `vBlankStatusText()`.

**AR:** القيم الافتراضية `frameCycles=2457600` و`endDelayCycles=245760` للتشخيص فقط، وليست توقيت فيديو PS2 مُتحققاً منه. إعادة التحميل تُصفّر العدّادات التشغيلية مع الحفاظ على الإعدادات (مع تصفير حالة/قناع INTC عند `loadElf`). كل من `stepEE()` و`runEEDiagnostic()` يقدّم الساعة بدورات EE بعد تحديث المؤقتات. `schedulerStatusText()` تعرض `ee_ip=0x..` قبل حالة VBlank وINTC.

---

## Diagnostic INTC → EE Cause.IP mapping / توجيه INTC إلى EE Cause.IP

| INTC line | Source / المصدر | EE Cause.IP |
|---|---|---|
| 2 (`VBlankStart`) | frame boundary / نهاية الإطار | IP3 (bit 3) |
| 3 (`VBlankEnd`) | end delay / نهاية فترة VBlank | IP4 (bit 4) |
| 9..11 (`Timer0..2`) | EE timers / مؤقتات EE | IP0..2 |

Delivery still follows the simplified EE interrupt rule: the INTC line must be unmasked, `Status.IE=1`, `EXL=0`, `ERL=0`, and the corresponding `Status.IM` bit set. When taken, the EE records `Cause.ExcCode=0`, saves `EPC`, and vectors to `0x80000180` (`BEV=0`) or `0xBFC00180` (`BEV=1`).

**AR:** التسليم يتبع قاعدة المقاطعة المبسطة في EE: يجب ألا يكون خط INTC مقنّعاً، وأن يكون `Status.IE=1` و`EXL=0` و`ERL=0` مع تفعيل بت `Status.IM` المناسب. عند التسليم يسجّل EE `Cause.ExcCode=0` و`EPC` ويقفز إلى متجه الاستثناء.

---

## Android / أندرويد

**Diagnostics** buttons / أزرار شاشة التشخيص:

- **Enable VBlank events (diagnostic clock)** → `nativeSetVBlankEnabled(true)` + status
- **Disable VBlank events** → `nativeSetVBlankEnabled(false)` + status
- **Show VBlank status** → `nativeGetVBlankStatus()`
- **Show scheduler / EE IRQ status** → `nativeGetSchedulerStatus()`

`nativeSetVBlankFrameCycles(cycles)` is exposed on JNI/NativeBridge for custom periods (clamped in core).

---

## Host tests / اختبارات المضيف

- `test_vblank_source_frame_events` — disabled-by-default behavior, `VBlankEnd` then `VBlankStart` ordering, multi-frame ticks, period/delay clamping, and `reset()` semantics.
- `test_emulator_vblank_diagnostic_events` — cycle-driven events through `runEEDiagnostic()` and `stepEE()`, `vBlankStatusText()`, disable gating, and configuration preservation across `loadElf()`.
- `test_emulator_vblank_ee_interrupt_delivery` — `VBlankEnd` → IP4 and `VBlankStart` → IP3 interrupt delivery through the EE vector, `Cause.IP`/`EPC` checks, acknowledge gating, and `schedulerStatusText()`.

All run automatically in GitHub Actions (`host-tests`).

---

## Scope / النطاق

This is a simplified automatic interrupt source and a **diagnostic** INTC → EE IRQ mapping for bring-up. It does **not** model GS/CRT video modes, scanline timing, or real PS2 INTC→EE interrupt routing; non-timer INTC lines are recorded in INTC status/mask and only VBlank lines are mapped to Cause.IP as documented above. It is **not** proof of real BIOS/device boot or game compatibility.

**AR:** هذا مصدر مقاطعة تلقائي مبسّط وتوجيه **تشخيصي** لـ INTC → EE لأغراض التشغيل الأولي. لا يُنمذج أوضاع فيديو GS/CRT أو توقيت الأسطر أو توجيه مقاطعات PS2 الحقيقي؛ تُسجَّل خطوط INTC غير المؤقتة في حالة/قناع INTC، ولا تُوجَّه إلى Cause.IP سوى خطوط VBlank وفق الجدول أعلاه. ولا يُعدّ دليلاً على إقلاع BIOS/جهاز حقيقي أو توافق ألعاب.

---

## Diagnostic alpha / إصدار Alpha تشخيصي

This diagnostic clock is included in the [v0.1.0-alpha.2 diagnostic APK](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.2).  
**AR:** هذه الساعة التشخيصية متوفرة في [APK Alpha التشخيصي v0.1.0-alpha.2](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.2).
