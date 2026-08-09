#!/bin/bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)"
VERSION="${VERSION:-2.1.0}"
OUTPUT_APP="${1:?Usage: build_uninstaller_app.sh /path/to/Uninstall\ allpassphase.app}"
SOURCE_DIR="$ROOT_DIR/packaging/macos/uninstaller"
ICON_SOURCE="$ROOT_DIR/packaging/macos/icons/uninstall-package.png"
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/allpassphase-uninstaller.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT
export CLANG_MODULE_CACHE_PATH="${CLANG_MODULE_CACHE_PATH:-$WORK_DIR/clang-module-cache}"
export SWIFT_MODULE_CACHE_PATH="${SWIFT_MODULE_CACHE_PATH:-$WORK_DIR/swift-module-cache}"

CONTENTS="$OUTPUT_APP/Contents"
MACOS_DIR="$CONTENTS/MacOS"
RESOURCES_DIR="$CONTENTS/Resources"
mkdir -p "$MACOS_DIR" "$RESOURCES_DIR"

xcrun swiftc -parse-as-library -O -target arm64-apple-macos11.0 -framework AppKit \
    "$SOURCE_DIR/AllpassphaseUninstaller.swift" \
    -o "$WORK_DIR/uninstaller-arm64"
xcrun swiftc -parse-as-library -O -target x86_64-apple-macos11.0 -framework AppKit \
    "$SOURCE_DIR/AllpassphaseUninstaller.swift" \
    -o "$WORK_DIR/uninstaller-x86_64"
lipo -create "$WORK_DIR/uninstaller-arm64" "$WORK_DIR/uninstaller-x86_64" \
    -output "$MACOS_DIR/Uninstall allpassphase"

sips -s format icns "$ICON_SOURCE" --out "$RESOURCES_DIR/allpassphase-uninstaller.icns" >/dev/null

sed "s/@VERSION@/$VERSION/g" "$SOURCE_DIR/Info.plist.in" > "$CONTENTS/Info.plist"
cp "$SOURCE_DIR/uninstall-root.sh" "$RESOURCES_DIR/uninstall-root.sh"
chmod 755 "$MACOS_DIR/Uninstall allpassphase" "$RESOURCES_DIR/uninstall-root.sh"
xattr -cr "$OUTPUT_APP" 2>/dev/null || true
codesign --force --deep --sign - "$OUTPUT_APP"
codesign --verify --deep --strict "$OUTPUT_APP"
lipo "$MACOS_DIR/Uninstall allpassphase" -verify_arch arm64 x86_64
