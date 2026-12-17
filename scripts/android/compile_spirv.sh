#!/usr/bin/env bash
# Compile every HLSL entry point listed in Renderer/Shaders/compile_shaders.cmake
# to SPIR-V (Vulkan 1.0) with DXC. Usage: compile_spirv.sh <out-dir>
# DXC: set $DXC or put dxc on PATH (Linux build:
# https://github.com/microsoft/DirectXShaderCompiler/releases).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:?output dir}"
DXC="${DXC:-$(command -v dxc || true)}"
[ -x "$DXC" ] || { echo "dxc not found (set DXC=/path/to/dxc)" >&2; exit 1; }
mkdir -p "$OUT"
cd "$ROOT/Renderer/Shaders/VulkanHLSL"
FLAGS=(-spirv -fvk-b-shift 0 0 -fvk-t-shift 10 0 -fvk-s-shift 20 0 -fvk-u-shift 30 0 -fspv-target-env=vulkan1.0)
n=0
for entry in $(grep -o '"[A-Za-z0-9]*\.hlsl|[^"]*"' ../compile_shaders.cmake | tr -d '"'); do
  IFS='|' read -r file first second <<< "$entry"
  base="${file%.hlsl}"
  if [[ $first == CS* ]]; then stage1=cs_6_0; else stage1=vs_6_0; fi
  for pair in "$stage1:$first" "ps_6_0:$second"; do
    profile="${pair%%:*}"; ep="${pair#*:}"
    [ "$ep" = "_" ] && continue
    out="$OUT/${base}_${ep}.spv"
    if [ ! -f "$out" ] || [ "$file" -nt "$out" ]; then
      "$DXC" -T "$profile" -E "$ep" "${FLAGS[@]}" "$file" -Fo "$out" >/dev/null
      n=$((n+1))
    fi
  done
done
echo "SPIR-V: $n shader(s) compiled into $OUT"
