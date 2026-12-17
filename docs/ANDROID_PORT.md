# Generals64 — Android port (arm64-v8a)

خطة نقل Generals64 إلى أندرويد على مراحل محددة ومرتبة. كل مرحلة لها هدف واضح ومعيار إنجاز يمكن التحقق منه.

Target: Android 10+ (API 29), arm64-v8a, Vulkan 1.1, SDL3. Branch: `kilo/still-fable-b9b`.

## Stages

| # | Stage / المرحلة | Goal | Done when | Status |
|---|---|---|---|---|
| 1 | Toolchain & build system / أدوات البناء | NDK r27c + CMake/Ninja configure for `android-arm64`; game builds as `libmain.so` | `cmake --preset android-arm64` configures | done |
| 2 | Win32/MSVC compatibility layer / طبقة التوافق | `Platform/Compat` (windows.h shim, COM types, string/time/thread APIs) | precompiled header compiles with NDK clang | done |
| 3 | Compile all sources / ترجمة كل الملفات | every translation unit compiles for arm64 | `ninja -k 0` reports 0 compile errors | done |
| 4 | Dependencies for Android / المكتبات | SDL3 built from source, FFmpeg optional (`RTS_HAS_FFMPEG`), Vulkan from NDK, SPIR-V shaders precompiled with DXC | all libraries resolve for arm64 | done |
| 5 | Link `libmain.so` / الربط | resolve every undefined symbol (Win32-only subsystems replaced or stubbed) | `libmain.so` links with `-Wl,--no-undefined` | done |
| 6 | Android app & APK / تطبيق أندرويد | Gradle project with `SDLActivity`, manifest, icons, packaging of `libmain.so`, `libSDL3.so`, `libc++_shared.so` | `./gradlew assembleRelease` produces an APK | done |
| 7 | Runtime platform layer / بيئة التشغيل | game data location (external storage), case-insensitive file lookup, user data dir, logging to logcat | game reaches main menu on device | implemented, untested on device |
| 8 | Touch controls / التحكم باللمس | tap = left click, long-press = right click, two-finger pan/pinch for camera, on-screen keyboard for text | playable skirmish with touch | implemented, untested on device |
| 9 | CI / البناء التلقائي | GitHub Actions workflow building the APK as an artifact | green workflow run on the branch | done (workflow added) |

## Building the APK

Requirements: JDK 17, Android SDK (platform 35, build-tools 35.0.0, CMake 3.31.6),
NDK r27c (27.2.12479018), and DXC for HLSL -> SPIR-V
(https://github.com/microsoft/DirectXShaderCompiler/releases).

```bash
cd android
echo "sdk.dir=$ANDROID_HOME" > local.properties   # not committed
DXC=/path/to/dxc ./gradlew assembleRelease
# -> app/build/outputs/apk/release/app-release.apk (signed with the debug key)
```

Gradle runs three steps before the native build:

1. `buildFfmpeg` runs `scripts/android/build_ffmpeg.sh` once, producing a minimal
   static LGPL FFmpeg 7.1.1 in `android/.ffmpeg-arm64` (Bink video/audio, WAV/ADPCM,
   MP3). Override the location with `-Pffmpeg.dir=...`.
2. `compileSpirv` compiles the Vulkan shaders with DXC into APK assets.
3. CMake/Ninja builds `libmain.so` (`-Wl,--no-undefined`), packaged with
   `libSDL3.so` and `libc++_shared.so`.

CI: `.github/workflows/android.yml` builds the same APK and uploads it as the
`generals64-android-arm64` artifact.

## Game data

The APK contains the engine only. Copy the game files from an original
Command & Conquer Generals Zero Hour install (the `.big` archives, `Data/`, maps,
etc.) to:

```
/sdcard/Android/data/com.generals64.android/files/
```

File names are matched case-insensitively and Windows `\` paths are translated,
so the Windows directory layout can be copied as-is. Logs go to logcat with tag
`Generals64` (`adb logcat -s Generals64 SDL`).

## Touch controls

| Gesture | Action |
|---|---|
| Tap | left click (select / order) |
| Double tap | double click (select all of type) |
| One-finger drag | selection box |
| Long press (0.45 s) | right click (cancel / deselect) |
| Two-finger tap | right click |
| Two-finger drag | camera pan (right-button drag scroll) |
| Pinch | zoom |

## Known limitations

- Not yet run on a physical device: stages 7-8 are implemented but unverified.
- Online services are stubbed on Android: FTP patch downloads, the WinHTTP
  REST/auth client and the Windows registry return "unavailable".
- Replay-simulation worker processes (CreateProcess) are not supported.
- W3D-embedded Miles sound objects are inert; game audio uses SDLAudioManager.
- No on-screen keyboard trigger yet for text fields (chat, player name).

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
- Stage 3: compile failures went 247 -> 229 -> 15 -> 0 across ~830 translation units
  (compat shims, Win32-only exclusions, DirectXMath, LAN 16-bit wire strings,
  POSIX threads, SDL window handling).
- Stage 4: static FFmpeg for arm64; FFmpeg replaces the Windows-only Bink SDK;
  cinematic audio through an SDL3 audio stream.
- Stage 5: `libmain.so` links with `--no-undefined` (`-Bsymbolic` for FFmpeg's
  NEON code; standard-C++ fixes for MSVC-only extern and specialization behavior;
  stubs in `Platform/Compat/Runtime/G64LinkStubs.cpp`).
- Stage 6: `./gradlew assembleRelease` produces `app-release.apk` (~7.6 MB, arm64-v8a,
  libmain.so + libSDL3.so + libc++_shared.so + 60 SPIR-V shader assets).
- Stage 7: data dir = external files dir, stdio -> logcat, case-insensitive paths,
  aarch64 FPCR set in `GameLogic::setFPMode`.
- Stage 8: `Platform/SDLTouchInput.cpp` maps gestures to mouse events.
- Stage 9: GitHub Actions APK workflow.
