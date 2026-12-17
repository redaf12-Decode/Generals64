#!/usr/bin/env bash
# Verify the native libraries packaged into the APK (run by Gradle after
# merge<Variant>NativeLibs, usable by hand):
#
#   verify_native_libs.sh <lib/arm64-v8a dir> <ndk dir> [repo root]
#
# Checks: required .so present, AArch64 ELF, 16 KB page alignment, libmain.so
# links libSDL3.so / libc++_shared.so / libvulkan.so and exports SDL_main,
# libSDL3.so exports JNI_OnLoad + SDL_RunApp, every undefined symbol of
# libmain.so resolves against its dependencies, and the Java SDL glue matches
# the native SDL3 version.
set -euo pipefail

LIBDIR=${1:?lib dir}
NDK=${2:?ndk dir}
ROOT=${3:-}
API=29

BIN=$(echo "$NDK"/toolchains/llvm/prebuilt/*/bin)
READELF=$BIN/llvm-readelf
NM=$BIN/llvm-nm
SYSROOT=$(echo "$NDK"/toolchains/llvm/prebuilt/*/sysroot/usr/lib/aarch64-linux-android/$API)

fail() { echo "verify_native_libs: ERROR: $*" >&2; exit 1; }
ok()   { echo "verify_native_libs: $*"; }

for lib in libmain.so libSDL3.so libc++_shared.so; do
    [ -f "$LIBDIR/$lib" ] || fail "$lib missing from $LIBDIR"
    hdr=$("$READELF" -h "$LIBDIR/$lib")
    grep -q "AArch64" <<<"$hdr" || fail "$lib is not an AArch64 ELF"
    # Android 15+ devices may use 16 KB pages: every LOAD segment must be
    # aligned to at least 0x4000 or the loader refuses the library.
    while read -r align; do
        [ $((align)) -ge 16384 ] || fail "$lib has a LOAD segment aligned to $align (< 16 KB)"
    done < <("$READELF" -lW "$LIBDIR/$lib" | awk '$1=="LOAD"{print $NF}')
    ok "$lib: $(du -h "$LIBDIR/$lib" | cut -f1), 16 KB aligned"
done

NEEDED=$("$READELF" -d "$LIBDIR/libmain.so" | sed -n 's/.*Shared library: \[\(.*\)\]/\1/p')
for dep in libSDL3.so libc++_shared.so libvulkan.so; do
    grep -qx "$dep" <<<"$NEEDED" || fail "libmain.so does not link $dep"
done
ok "libmain.so NEEDED: $(echo $NEEDED)"

exports=$("$NM" -D --defined-only "$LIBDIR/libmain.so" | awk '{print $3}' | sed 's/@.*//')
grep -qx SDL_main <<<"$exports" \
    || fail "libmain.so does not export SDL_main (SDLActivity entry point)"
sdlexports=$("$NM" -D --defined-only "$LIBDIR/libSDL3.so" | awk '{print $3}' | sed 's/@.*//')
for sym in JNI_OnLoad SDL_RunApp; do
    grep -qx "$sym" <<<"$sdlexports" \
        || fail "libSDL3.so does not export $sym"
done
ok "entry points: libmain.so SDL_main, libSDL3.so JNI_OnLoad/SDL_RunApp"

# Undefined (non-weak) symbols of libmain.so must be provided by a NEEDED lib.
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
"$NM" -D --undefined-only "$LIBDIR/libmain.so" | awk '$1=="U"{print $2}' | sed 's/@.*//' | sort -u > "$TMP/und"
: > "$TMP/def"
for dep in $NEEDED; do
    if [ -f "$LIBDIR/$dep" ]; then f="$LIBDIR/$dep"
    elif [ -f "$SYSROOT/$dep" ]; then f="$SYSROOT/$dep"
    else fail "dependency $dep not bundled and not an NDK system library (API $API)"; fi
    "$NM" -D --defined-only "$f" | awk '{print $3}' | sed 's/@.*//' >> "$TMP/def"
done
sort -u -o "$TMP/def" "$TMP/def"
MISSING=$(comm -23 "$TMP/und" "$TMP/def" || true)
[ -z "$MISSING" ] || fail "unresolved symbols in libmain.so: $(echo "$MISSING" | head -20 | tr '\n' ' ')"
ok "libmain.so: $(wc -l < "$TMP/und") imported symbols, all resolved"

# The Java glue (SDLActivity.java) must come from the same SDL release.
if [ -n "$ROOT" ]; then
    JAVA=$ROOT/android/app/src/main/java/org/libsdl/app/SDLActivity.java
    jv=$(for k in MAJOR MINOR MICRO; do sed -n "s/.*SDL_${k}_VERSION = \([0-9]*\);.*/\1/p" "$JAVA"; done | paste -sd.)
    nv=$(sed -n 's/.*release-\([0-9.]*\)\/SDL3-.*/\1/p' "$ROOT/extern/sdl3/CMakeLists.txt" | head -1)
    [ "$jv" = "$nv" ] || fail "SDLActivity.java is SDL $jv but libSDL3.so is built from SDL $nv"
    ok "SDL3 $nv (native) matches Java glue $jv"
fi
ok "all checks passed"
