# api/ — C++ only (BATCH 6, 2026-12-06)

This folder contains **ZERO `.kt` / `.java` files**. The 25 former Kotlin
symbol shells were replaced by 25 C++17 module descriptors (`<Class>.cpp`) plus
`api_modules.h`; CMake compiles them into `libhketa.so`.

The JVM symbol shells are flat files at `../*.kt` (the `facade/` folder was removed), still declared as
`package hk.eta.app.api` — no call site, no Gradle sourceSet change.
That shell is a platform requirement (Kotlin resolves JVM classes, not ELF
symbols); it contains zero decisions. All decisions are C++.

See `../../../cpp/hketa_api_folder.cpp` for the index and
`ZERO_JAVA_FILES_PLAN.md` / `ZERO_JAVA_REALITY.md` for the honest boundary.
