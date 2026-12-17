# Generals64 — Android port (arm64-v8a)

خطة نقل Generals64 إلى أندرويد على مراحل محددة ومرتبة. كل مرحلة لها هدف واضح ومعيار إنجاز يمكن التحقق منه.

Target: Android 10+ (API 29), arm64-v8a, Vulkan 1.1, SDL3. Branch: `kilo/still-fable-b9b`.

## Stages

| # | Stage / المرحلة | Goal | Done when | Status |
|---|---|---|---|---|
| 1 | Toolchain & build system / أدوات البناء | NDK r27c + CMake/Ninja configure for `android-arm64`; game builds as `libmain.so` | `cmake --preset android-arm64` configures | done |
| 2 | Win32/MSVC compatibility layer / طبقة التوافق | `Platform/Compat` (windows.h shim, COM types, string/time/thread APIs) | precompiled header compiles with NDK clang | done |
| 3 | Compile all sources / ترجمة كل الملفات | every translation unit compiles for arm64 | `ninja -k 0` reports 0 compile errors | in progress |
| 4 | Dependencies for Android / المكتبات | SDL3 built from source, FFmpeg optional (`RTS_HAS_FFMPEG`), Vulkan from NDK, SPIR-V shaders precompiled with DXC | all libraries resolve for arm64 | pending |
| 5 | Link `libmain.so` / الربط | resolve every undefined symbol (Win32-only subsystems replaced or stubbed) | `libmain.so` links with `-Wl,--no-undefined` | pending |
| 6 | Android app & APK / تطبيق أندرويد | Gradle project with `SDLActivity`, manifest, icons, packaging of `libmain.so`, `libSDL3.so`, `libc++_shared.so` | `./gradlew assembleRelease` produces an APK | pending |
| 7 | Runtime platform layer / بيئة التشغيل | game data location (external storage), case-insensitive file lookup, user data dir, logging to logcat | game reaches main menu on device | pending |
| 8 | Touch controls / التحكم باللمس | tap = left click, long-press = right click, two-finger pan/pinch for camera, on-screen keyboard for text | playable skirmish with touch | pending |
| 9 | CI / البناء التلقائي | GitHub Actions workflow building the APK as an artifact | green workflow run on the branch | pending |

## Building (current state)

```bash
# Android NDK r27c at /opt/android-sdk/android-ndk-r27c (see CMakePresets.json)
cmake --preset android-arm64
cmake --build build/android/arm64
```

## Compatibility layer

`Platform/Compat/Include` is placed first on the include path for every non-Windows
build so `#include <windows.h>` resolves to a POSIX shim. Sources:

- GeneralsX CompatLib (`GeneralsMD/Code/CompatLib`), GPL-3.0 — https://github.com/fbraz3/GeneralsX
- DXVK native Windows headers (`include/native/windows`), zlib licence — https://github.com/doitsujin/dxvk

Engine headers that previously carried their own ad-hoc non-Windows typedefs
(`PreRTS.h`, `always.h`) now defer to the compat layer, and `bittype.h` keeps
`DWORD`/`ULONG`/`uint32`/`sint32` 32-bit on LP64 targets to match Win32 sizes
(the game's file formats and network packets depend on this).

## Progress log

- Stage 1–2: NDK toolchain configured; compat layer vendored; PCH builds for arm64.
