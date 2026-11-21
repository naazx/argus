#!/usr/bin/env bash
# Builds a release Argus and packs it with Qt into dist/Argus-<version>-Linux-x86_64.AppImage.
# Usage: QT_DIR=~/Qt/6.10.2/gcc_64 scripts/package-linux.sh
set -euo pipefail

cd "$(dirname "$0")/.."
QT_DIR="${QT_DIR:?set QT_DIR to the Qt installation, e.g. ~/Qt/6.10.2/gcc_64}"
VERSION="$(sed -nE 's/^project\(Argus VERSION ([0-9.]+).*/\1/p' code/CMakeLists.txt)"
BUILD="build/package"
TOOLS="build/linuxdeploy"
APPDIR="build/AppDir"

cmake -S code -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_DIR" -DARGUS_BUILD_TESTS=OFF
cmake --build "$BUILD" --target argus --parallel

mkdir -p "$TOOLS" dist
for tool in linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage \
            linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage; do
    file="$TOOLS/$(basename "$tool")"
    [ -x "$file" ] || { curl -fsSL -o "$file" "https://github.com/$tool" && chmod +x "$file"; }
done

export QMAKE="$QT_DIR/bin/qmake"
export LD_LIBRARY_PATH="$QT_DIR/lib:${LD_LIBRARY_PATH:-}"
export APPIMAGE_EXTRACT_AND_RUN=1 # no FUSE on CI runners
export OUTPUT="dist/Argus-${VERSION}-Linux-x86_64.AppImage"
export LDAI_OUTPUT="$OUTPUT"

rm -rf "$APPDIR" "$OUTPUT"
PATH="$TOOLS:$PATH" "$TOOLS/linuxdeploy-x86_64.AppImage" --appdir "$APPDIR" \
    --executable "$BUILD/app/Argus" \
    --desktop-file code/app/icon/argus.desktop \
    --icon-file code/app/icon/argus.png \
    --plugin qt --output appimage
echo "Created $OUTPUT"
