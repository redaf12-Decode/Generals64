#!/usr/bin/env bash
# Build a minimal, LGPL-only static FFmpeg for Android arm64-v8a.
# Only what Generals uses: Bink video/audio (.bik), WAV/ADPCM/PCM and MP3.
#
# Usage: build_ffmpeg.sh <install-prefix>
# Env:   ANDROID_NDK (default: $ANDROID_HOME/ndk/27.2.12479018)
#        FFMPEG_VERSION (default 7.1.1, matching extern/ffmpeg headers)
set -euo pipefail
PREFIX="$(mkdir -p "${1:?install prefix}" && cd "$1" && pwd)"
VER="${FFMPEG_VERSION:-7.1.1}"
NDK="${ANDROID_NDK:-${ANDROID_HOME:-/opt/android-sdk}/ndk/27.2.12479018}"
API=29
TC="$NDK/toolchains/llvm/prebuilt/linux-x86_64"
[ -x "$TC/bin/clang" ] || { echo "NDK not found at $NDK" >&2; exit 1; }

if [ -f "$PREFIX/lib/libavcodec.a" ]; then
  echo "FFmpeg already built in $PREFIX"; exit 0
fi

WORK="${TMPDIR:-/tmp}/ffmpeg-android-build"
mkdir -p "$WORK"; cd "$WORK"
[ -d "ffmpeg-$VER" ] || curl -sSL "https://ffmpeg.org/releases/ffmpeg-$VER.tar.xz" | tar xJ
cd "ffmpeg-$VER"

./configure \
  --prefix="$PREFIX" \
  --target-os=android --arch=aarch64 --cpu=armv8-a --enable-cross-compile \
  --cc="$TC/bin/aarch64-linux-android$API-clang" \
  --cxx="$TC/bin/aarch64-linux-android$API-clang++" \
  --ar="$TC/bin/llvm-ar" --nm="$TC/bin/llvm-nm" --ranlib="$TC/bin/llvm-ranlib" \
  --strip="$TC/bin/llvm-strip" \
  --sysroot="$TC/sysroot" \
  --extra-cflags="-O2 -fPIC" \
  --enable-static --disable-shared --enable-pic \
  --disable-programs --disable-doc --disable-debug \
  --disable-avdevice --disable-avfilter --disable-postproc \
  --disable-network --disable-autodetect --disable-iconv --disable-everything \
  --enable-avcodec --enable-avformat --enable-avutil --enable-swscale --enable-swresample \
  --enable-demuxer=bink,wav,mp3,aiff \
  --enable-decoder=bink,binkaudio_rdft,binkaudio_dct,mp3,mp3float,pcm_s16le,pcm_u8,pcm_s24le,pcm_f32le,adpcm_ima_wav,adpcm_ms \
  --enable-parser=mpegaudio \
  --enable-protocol=file

make -j"$(nproc)"
make install
echo "FFmpeg $VER installed to $PREFIX"
