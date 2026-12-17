# Generals64

## About / نبذة

Generals64: a 64-bit port of C&C Generals Zero Hour with a Direct3D 11 renderer, SDL windowing, FFmpeg video, XAudio2 sound and AI/pathfinding improvements.

<p dir="rtl">Generals64: نقل لعبة C&C Generals Zero Hour إلى 64-بت بمحرك رسوميات Direct3D 11، مع SDL وFFmpeg وXAudio2 وتحسينات للذكاء الاصطناعي وإيجاد المسارات.</p>

## Features

- Fully 64-bit codebase
- Direct3D 11 renderer (HLSL shaders, GPU particles)
- SDL for window management and input
- FFmpeg for video playback
- XAudio2 for sound playback
- AI and pathfinding optimizations, including harder AI difficulty levels

Work in progress. More information: [generals64.com](https://generals64.com). Includes code from [TheSuperHackers/GeneralsGameCode](https://github.com/TheSuperHackers/GeneralsGameCode).

## Building

Install Visual Studio 2026, open `Generals64.sln` and run the `z_generals` project.

## Game content

The original game's content files are required and are not included. Edit `paths.txt` and list the content search paths in order of priority; this also lets you layer mods.

## More

- [readme_old.md](readme_old.md): the previous README, including EA's original source-code notes
- [SHADOW_PORT_STATUS.md](SHADOW_PORT_STATUS.md): status of the shadow rendering work
- [LICENSE.md](LICENSE.md) and [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md)
