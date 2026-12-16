# RetroPS2

<p align="center">
  <b>Independent PlayStation 2 emulator project (from scratch)</b><br/>
  C++ Core + Android NDK + Kotlin UI
</p>

<p align="center">
  <a href="https://github.com/mouadkennedy2001/RetroPS2/actions/workflows/android.yml"><img alt="Android CI" src="https://img.shields.io/badge/CI-Android%20Build-2b6cff?style=for-the-badge"></a>
  <a href="https://mouadkennedy2001.github.io/RetroPS2/"><img alt="Download Page" src="https://img.shields.io/badge/Download-PS2%20Style%20Page-5b3fd1?style=for-the-badge"></a>
  <img alt="Status" src="https://img.shields.io/badge/Status-Alpha%20Foundation-f39c12?style=for-the-badge">
  <img alt="ABI" src="https://img.shields.io/badge/Android-armeabi--v7a%20%7C%20arm64--v8a-1f8f4e?style=for-the-badge">
</p>

> **شفافية مهمة (Arabic):** مشروع RetroPS2 حالياً في مرحلة تأسيسية **وليس قادراً بعد على تشغيل ألعاب PS2 التجارية**. ما يعمل الآن هو الأساس الحقيقي (واجهة، استيراد BIOS/ISO، تحقق، جسر JNI، أساس الذاكرة ومفسر EE أولي، loaders). الهدف النهائي هو تشغيل ألعاب PS2 تدريجياً بعد اكتمال النواة.

> **Transparency (English):** RetroPS2 is currently in an alpha foundation stage and **cannot run commercial PS2 games yet**. What works today is the real base (UI, BIOS/ISO import + validation, JNI bridge, memory/EE skeleton, loaders). The project is being built toward real PS2 game compatibility.

---

## Screenshots (UI mockups / current app direction)

| Home | BIOS Manager | Game Library |
|---|---|---|
| ![Home UI](docs/assets/ui-home.svg) | ![BIOS Manager UI](docs/assets/ui-bios.svg) | ![Game Library UI](docs/assets/ui-games.svg) |

> The images are project UI mockups included in the repo to document the interface direction. They are not proof of PS2 game compatibility.

## Download
- **GitHub Pages (PS2-style):** https://mouadkennedy2001.github.io/RetroPS2/
- **Actions (debug APK artifact):** https://github.com/mouadkennedy2001/RetroPS2/actions/workflows/android.yml
- **Releases:** https://github.com/mouadkennedy2001/RetroPS2/releases

## What works right now (real)
- Android app UI (Home / Games / BIOS / Settings / Controllers / Compatibility / About)
- BIOS Manager:
  - Import BIOS via SAF (user-provided file)
  - Basic validation (size + non-zero + heuristic region/version markers)
  - Select active BIOS / rescan / remove app copy
  - Persistent selection
- Game Library:
  - Import ISO via SAF
  - Basic scan (serial like `SLUS_203.12`, region, size, title fallback)
  - Save/rescan/remove from library (does not delete user's original source file)
- Native JNI bridge (real calls)
- C++ foundation:
  - Memory map base (RAM/Scratchpad/BIOS region, KSEG mirrors, R/W 8/16/32/64)
  - EE interpreter skeleton (real MIPS subset instructions + tests)
  - ELF32 loader (PT_LOAD segments, BSS zeroing, entry point)
  - BIOS/ISO validators
- Host tests (CTest) for validators/memory/EE/ELF

## What does NOT work yet (honest)
- Booting/running commercial PS2 games (not implemented yet)
- Full EE (R5900) instruction set / COP0/MMU/VU integration
- IOP, DMA, VIF, GIF, GS, SPU2, timers/interrupts/scheduler full emulation
- Real graphics rendering backend (software/GLES2/GLES3) and emulation loop
- Audio output/sync
- Controller mapping to PS2 pad, save states, memory cards
- JIT (will come only after interpreter correctness)

## Legal
- **No PS2 BIOS included** and no BIOS download/linking.
- **No commercial games included**.
- You must use legally obtained BIOS and game dumps.

## Build

### Android (Debug APK)
Requirements: Android SDK + NDK + CMake + JDK 17 + Gradle.

```bash
cd android
./gradlew :app:assembleDebug
```

APK output:
`android/app/build/outputs/apk/debug/app-debug.apk`

### Host tests
```bash
cmake -S . -B build_host -DBUILD_TESTING=ON
cmake --build build_host -j
ctest --test-dir build_host --output-on-failure
```

## Project structure
```text
RetroPS2/
  android/      # Kotlin app + JNI bridge
  core/         # EE/IOP/VU/GS/SPU2/DMA/... (foundation/stubs)
  bios/         # BIOS validation
  loader/       # ISO/ELF loaders
  graphics/     # software/opengles/common (planned)
  audio/        # audio backend (planned)
  tests/        # host tests
  docs/         # GitHub Pages + assets
```

## Roadmap (short)
- [x] Project skeleton + Android UI + JNI + BIOS/ISO import flows
- [x] Memory map foundation + EE interpreter skeleton
- [x] ELF32 loader + basic tests
- [ ] BIOS boot path + reset vector + execution loop diagnostics
- [ ] Expand EE instruction coverage + test suites
- [ ] ELF homebrew bring-up (diagnostic milestone)
- [ ] GS software renderer + frame presentation
- [ ] Timers/interrupts/DMA/VIF/GIF/SPU2/IOP
- [ ] Save states / memory cards / controller mapping
- [ ] ARMv7 optimizations + JIT (after correctness)

## Contributing
See [CONTRIBUTING.md](CONTRIBUTING.md).

## License
MIT (see [LICENSE](LICENSE)).