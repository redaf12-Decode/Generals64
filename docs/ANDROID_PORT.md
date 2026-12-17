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

## Game data and launcher

The APK contains the engine only; it uses your own copy of the game. Copy a
Command & Conquer Generals Zero Hour install (the folder containing
`INIZH.big`, plus `Data/`, maps, etc.) anywhere on the device, for example
`/sdcard/Games/Zero Hour`.

Opening the app shows the launcher (`LauncherActivity`):

1. **File access**: on Android 11+ the app asks for "All files access"
   (`MANAGE_EXTERNAL_STORAGE`) in system settings; on Android 10 it requests
   `READ/WRITE_EXTERNAL_STORAGE` (legacy storage). The engine reads archives
   with plain POSIX I/O, so it needs real paths.
2. **Zero Hour folder**: picked with the system folder picker (converted from
   `primary:...` / `<sd-uuid>:...` to `/storage/...`) or typed manually.
   It is valid when it contains `INIZH.big` (case-insensitive).
3. **Base Generals folder** (optional): auto-detected in `ZH_Generals/` inside
   the Zero Hour folder or in a sibling folder such as
   `Command & Conquer Generals`; it can also be chosen manually.
4. **User data folder**: default `/storage/emulated/0/Documents/Generals64`
   (Options.ini, saves, replays, custom maps). It can be changed or reset.

### User data files

On first use `UserDataSetup` creates, without overwriting anything:

```
<user data>/Options.ini     touch-friendly defaults (see below)
<user data>/Save/
<user data>/Replays/
<user data>/Maps/
<user data>/ScreenShots/
```

The default `Options.ini` uses the device's landscape resolution, Medium
detail (no shadow volumes / heat effects), and **disables screen-edge
scrolling and cursor capture**, which misbehave with touch. The in-game
Options menu rewrites the file as usual; "Reset game options" in the
launcher restores the defaults (saves and replays are kept).

The settings are saved in SharedPreferences. **Play** starts
`Generals64Activity` in its own `:game` process with:

| Value | Passed as |
|---|---|
| Zero Hour folder | `-path <dir>` argument, `G64_GAME_DIR` (working directory), `GENERALS_INSTALL_PATH` |
| Base Generals folder | second `-path <dir>` argument (the engine also adds `<zh>/ZH_Generals`) |
| User data folder | `G64_USER_DATA_DIR` (overrides `GlobalData::m_userDataDir`) |

`main()` rebuilds the Win32-style command line from `argv` (paths with spaces
are quoted). Without a launcher configuration the engine falls back to
`/sdcard/Android/data/com.generals64.android/files/`.

`MANAGE_EXTERNAL_STORAGE` is restricted on Google Play; the APK is meant for
sideloading.

File names are matched case-insensitively and Windows `\` paths are translated,
so the Windows directory layout can be copied as-is. Logs go to logcat with tag
`Generals64` (`adb logcat -s Generals64 SDL`).

## Native libraries

The APK ships three arm64-v8a libraries, loaded by `SDLActivity` in order:

| Library | Built from | Role |
|---|---|---|
| `libc++_shared.so` | NDK r27c | C++ runtime shared by SDL3 and the engine |
| `libSDL3.so` | SDL 3.2.28 (`extern/sdl3`, FetchContent) | JNI glue (`JNI_OnLoad`), window, input, audio, Vulkan surface |
| `libmain.so` | repository `CMakeLists.txt`, target `generalszh` | the engine; exports `SDL_main`, links `libSDL3.so`, `libvulkan.so`, static FFmpeg |

`verify<Variant>NativeLibs` (scripts/android/verify_native_libs.sh) runs
before packaging and fails the build if a library is missing, is not
16 KB page aligned (`ANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON`, required on
Android 15+ devices with 16 KB pages), if `libmain.so` does not link SDL3 or
export `SDL_main`, if any imported symbol is unresolved, or if
`SDLActivity.java` and the native SDL3 versions differ.

## App lifecycle

| Event | Handling |
|---|---|
| Launch | `LauncherActivity` -> `Generals64Activity` in the `:game` process; env + `-path` args set before `SDL_main` |
| Home / app switch / screen off | `DID_ENTER_BACKGROUND`: engine inactive, audio muted, video paused, touch gesture reset, Vulkan swapchain + surface released; SDL then blocks the game thread (`SDL_HINT_ANDROID_BLOCK_ON_PAUSE`) and pauses audio |
| Return | `DID_ENTER_FOREGROUND`: Vulkan surface recreated as soon as the new window exists, audio/video resumed, size re-read |
| Rotation / resize | swapchain rebuilt (`VK_ERROR_OUT_OF_DATE_KHR`); `VK_SUBOPTIMAL_KHR` from the IDENTITY pre-transform is ignored |
| Back button | trapped (`SDL_HINT_ANDROID_TRAP_BACK_BUTTON`) and sent to the engine as Escape |
| Text fields | on-screen keyboard shown only while an entry field has focus |
| Low memory | logged (`SDL_EVENT_LOW_MEMORY`) |
| Quit / OS kill | `SDL_EVENT_TERMINATING`/`QUIT` stop the engine; the `:game` process exits, returning to the launcher |

The screen is kept on during play and the window is full screen (immersive).

Vulkan on Android: the validation layer is off unless `G64_VK_VALIDATION=1`;
the swapchain picks a supported surface format (B8G8R8A8 or R8G8B8A8, with
blits for format-converting copies), composite alpha, present mode and depth
format (D24S8, falling back to D32S8/D16S8).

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
- While the app is in the background the game thread is blocked, so a LAN
  match pauses for this player (other players may time out).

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
