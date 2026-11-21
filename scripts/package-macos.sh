#!/usr/bin/env bash
# Builds a release Argus.app with Qt bundled inside and packs it into dist/Argus-<version>-macOS.dmg.
# Usage: scripts/package-macos.sh        (Qt from $QT_DIR, default ~/Qt/6.10.2/macos)
set -euo pipefail

cd "$(dirname "$0")/.."
QT_DIR="${QT_DIR:-$HOME/Qt/6.10.2/macos}"
ARCHS="${ARCHS:-arm64;x86_64}"
VERSION="$(sed -nE 's/^project\(Argus VERSION ([0-9.]+).*/\1/p' code/CMakeLists.txt)"
BUILD="build/package"
STAGE="build/dmg"
DMG="dist/Argus-${VERSION}-macOS.dmg"

cmake -S code -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_DIR" \
    -DCMAKE_OSX_ARCHITECTURES="$ARCHS" -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0
cmake --build "$BUILD" --target argus --parallel

APP="$BUILD/app/Argus.app"
"$QT_DIR/bin/macdeployqt" "$APP" -always-overwrite
# no Apple Developer ID: an ad-hoc signature is enough for the app to start
xattr -cr "$APP"
codesign --force --deep --sign - "$APP"

rm -rf "$STAGE" && mkdir -p "$STAGE" dist
cp -R "$APP" "$STAGE/"
ln -s /Applications "$STAGE/Applications"
rm -f "$DMG"
hdiutil create -volname "Argus ${VERSION}" -srcfolder "$STAGE" -format UDZO -ov "$DMG"
echo "Created $DMG"
