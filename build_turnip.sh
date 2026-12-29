#!/usr/bin/env bash
# Build Turnip (KGSL) untuk Android ARM64 dan kemas sebagai zip Adrenotools.
# Variabel opsional: ANDROID_NDK_HOME, MESA_REF (commit/tag/branch), MESA_REPO
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NDK="${ANDROID_NDK_HOME:-/opt/android-ndk}"
TOOLS="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
MESA_REPO="${MESA_REPO:-https://gitlab.freedesktop.org/mesa/mesa.git}"
MESA_REF="${MESA_REF:-$(cat "$ROOT/MESA_COMMIT")}"
MESA_DIR="$ROOT/mesa_src"
BUILD_DIR="$ROOT/mesa_build"
STAGE="$ROOT/stage"
OUTPUT_ZIP="$ROOT/Turnip-SD685-Winlator11.zip"
OUTPUT_WCP="$ROOT/Turnip-SD685-Winlator11.wcp"

for tool in aarch64-linux-android29-clang aarch64-linux-android29-clang++ ld.lld llvm-ar llvm-strip llvm-readelf; do
    [ -x "$TOOLS/$tool" ] || { echo "NDK tidak lengkap/tidak ditemukan di $NDK (set ANDROID_NDK_HOME), kurang: $tool" >&2; exit 1; }
done
for cmd in git meson ninja glslangValidator pkg-config python3 zip; do
    command -v "$cmd" >/dev/null || { echo "Perintah '$cmd' belum terpasang" >&2; exit 1; }
done

[ -d "$MESA_DIR/.git" ] || git init -q "$MESA_DIR"
git -C "$MESA_DIR" fetch -q --depth=1 "$MESA_REPO" "$MESA_REF"
git -C "$MESA_DIR" checkout -q -f FETCH_HEAD

# Patch opsional. Patch yang gagal diterapkan menghentikan build.
shopt -s nullglob
for p in "$ROOT"/patches/*.patch; do
    git -C "$MESA_DIR" apply --verbose "$p"
done

CCACHE=""
if command -v ccache >/dev/null; then CCACHE="'ccache', "; fi
rm -rf "$BUILD_DIR" "$STAGE"
mkdir -p "$STAGE"
cat > "$STAGE/cross.ini" <<INI
[binaries]
ar = '$TOOLS/llvm-ar'
c = [$CCACHE'$TOOLS/aarch64-linux-android29-clang']
cpp = [$CCACHE'$TOOLS/aarch64-linux-android29-clang++', '-fno-exceptions', '-fno-unwind-tables', '-fno-asynchronous-unwind-tables', '--start-no-unused-arguments', '-static-libstdc++', '--end-no-unused-arguments', '-Wno-c++11-narrowing']
c_ld = '$TOOLS/ld.lld'
cpp_ld = '$TOOLS/ld.lld'
strip = '$TOOLS/llvm-strip'
pkg-config = ['env', 'PKG_CONFIG_LIBDIR=$STAGE/no-pkgconfig', 'pkg-config']

[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'armv8'
endian = 'little'
INI

meson setup "$BUILD_DIR" "$MESA_DIR" --cross-file "$STAGE/cross.ini" \
    --buildtype=release -Dplatforms=android -Dplatform-sdk-version=29 -Dandroid-stub=true \
    -Dgallium-drivers= -Degl=disabled -Dglx=disabled -Dgles1=disabled -Dgles2=disabled -Dopengl=false \
    -Dvulkan-drivers=freedreno -Dfreedreno-kmds=kgsl -Db_lto=false -Db_ndebug=true -Dcpp_rtti=false \
    -Dshader-cache=enabled -Dvalgrind=disabled -Dspirv-tools=disabled -Dzstd=disabled -Dlibunwind=disabled
ninja -C "$BUILD_DIR"

SO="$STAGE/libvulkan_freedreno.so"
cp "$BUILD_DIR/src/freedreno/vulkan/libvulkan_freedreno.so" "$SO"
"$TOOLS/llvm-strip" "$SO"

python3 - "$ROOT/meta.json" "$STAGE/meta.json" "$(cat "$MESA_DIR/VERSION")" "$(git -C "$MESA_DIR" rev-parse --short=10 HEAD)" "${PACKAGE_VERSION:-dev}" <<'PY'
import json, sys
src, dst, mesa, commit, version = sys.argv[1:]
meta = json.load(open(src))
meta["packageVersion"] = version
meta["driverVersion"] = f"Mesa {mesa} ({commit})"
json.dump(meta, open(dst, "w"), indent=2)
PY

READELF="$TOOLS/llvm-readelf" "$ROOT/verify_driver.sh" "$STAGE"
rm -f "$OUTPUT_ZIP"
zip -q -j "$OUTPUT_ZIP" "$SO" "$STAGE/meta.json"
echo "Selesai: $OUTPUT_ZIP"

# Winlator .wcp package (same flat layout: .so + meta.json, imported via
# the Contents menu). Reuses the verified stage; see package_wcp.sh.
if [ -x "$ROOT/package_wcp.sh" ]; then
    READELF="$TOOLS/llvm-readelf" "$ROOT/package_wcp.sh" "$STAGE" "$OUTPUT_WCP"
fi
