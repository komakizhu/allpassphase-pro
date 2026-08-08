#!/bin/bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)"
VERSION="${VERSION:-2.0.3}"
ARCHITECTURE="${ARCHITECTURE:-$(uname -m)}"
BUILD_RELEASE_DIR="${1:-$ROOT_DIR/build-au-arm64/AllPassPhase_artefacts/Release}"
OUTPUT_DIR="${2:-$ROOT_DIR/dist-v${VERSION}-${ARCHITECTURE}}"

case "$BUILD_RELEASE_DIR" in
    /*) ;;
    *) BUILD_RELEASE_DIR="$ROOT_DIR/$BUILD_RELEASE_DIR" ;;
esac

case "$OUTPUT_DIR" in
    /*) ;;
    *) OUTPUT_DIR="$ROOT_DIR/$OUTPUT_DIR" ;;
esac

VST3_BUNDLE="$BUILD_RELEASE_DIR/VST3/allpassphase.vst3"
AU_BUNDLE="$BUILD_RELEASE_DIR/AU/allpassphase.component"
UNINSTALL_ICON="$ROOT_DIR/packaging/macos/icons/uninstall-package.png"
DMG_LAYOUT="$ROOT_DIR/packaging/macos/dmg-assets/.DS_Store"

if [[ ! -d "$VST3_BUNDLE" ]]; then
    echo "Missing VST3 bundle: $VST3_BUNDLE" >&2
    exit 1
fi

if [[ ! -d "$AU_BUNDLE" ]]; then
    echo "Missing AU bundle: $AU_BUNDLE" >&2
    exit 1
fi

if [[ ! -f "$UNINSTALL_ICON" ]]; then
    echo "Missing uninstall package icon: $UNINSTALL_ICON" >&2
    exit 1
fi

if [[ ! -f "$DMG_LAYOUT" ]]; then
    echo "Missing DMG Finder layout: $DMG_LAYOUT" >&2
    exit 1
fi

mkdir -p "$OUTPUT_DIR"
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/allpassphase-dmg.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

INSTALL_ROOT="$WORK_DIR/install-root"
DMG_ROOT="$WORK_DIR/dmg-root"
mkdir -p \
    "$INSTALL_ROOT/Library/Audio/Plug-Ins/Components" \
    "$INSTALL_ROOT/Library/Audio/Plug-Ins/VST3" \
    "$DMG_ROOT"

# Sign the bundles ad-hoc before placing them in the installer package.
codesign --force --deep --sign - "$VST3_BUNDLE"
codesign --force --deep --sign - "$AU_BUNDLE"
codesign --verify --deep --strict "$VST3_BUNDLE"
codesign --verify --deep --strict "$AU_BUNDLE"

ditto --norsrc --noqtn "$AU_BUNDLE" "$INSTALL_ROOT/Library/Audio/Plug-Ins/Components/allpassphase.component"
ditto --norsrc --noqtn "$VST3_BUNDLE" "$INSTALL_ROOT/Library/Audio/Plug-Ins/VST3/allpassphase.vst3"
xattr -cr "$INSTALL_ROOT" 2>/dev/null || true

INSTALL_PKG="$DMG_ROOT/Install allpassphase.pkg"
UNINSTALL_PKG="$DMG_ROOT/Uninstall allpassphase.pkg"
UNINSTALL_SCRIPTS="$WORK_DIR/uninstall-scripts"
cp -R "$ROOT_DIR/packaging/macos/uninstall-scripts" "$UNINSTALL_SCRIPTS"
xattr -cr "$UNINSTALL_SCRIPTS" 2>/dev/null || true

# Create root items in the same order shown in the installer window:
# README, Install, Copyright, Uninstall.
cp "$ROOT_DIR/packaging/macos/README-macOS.txt" "$DMG_ROOT/README.md"

pkgbuild \
    --root "$INSTALL_ROOT" \
    --identifier com.enummusic.allpassphase.install \
    --version "$VERSION" \
    --install-location / \
    "$INSTALL_PKG"

mkdir -p "$DMG_ROOT/Copyright"
cp "$ROOT_DIR/packaging/macos/Copyright/allpassphase-COPYRIGHT.txt" "$DMG_ROOT/Copyright/"
cp "$ROOT_DIR/packaging/macos/Copyright/JUCE-LICENSE.md" "$DMG_ROOT/Copyright/"

pkgbuild \
    --nopayload \
    --scripts "$UNINSTALL_SCRIPTS" \
    --identifier com.enummusic.allpassphase.uninstall \
    --version "$VERSION" \
    "$UNINSTALL_PKG"

# Preserve the requested Finder positions without exposing the layout file.
cp "$DMG_LAYOUT" "$DMG_ROOT/.DS_Store"

xattr -cr "$DMG_ROOT" 2>/dev/null || true

# Give the flat uninstall package a dedicated Finder icon.  The icon is
# attached after the DMG root is cleaned so its resource fork is preserved.
ICON_SOURCE="$WORK_DIR/uninstall-package.png"
ICON_RESOURCE="$WORK_DIR/uninstall-package.rsrc"
cp "$UNINSTALL_ICON" "$ICON_SOURCE"
sips -i "$ICON_SOURCE" >/dev/null
DeRez -only icns "$ICON_SOURCE" > "$ICON_RESOURCE"
Rez -append "$ICON_RESOURCE" -o "$UNINSTALL_PKG"
SetFile -a C "$UNINSTALL_PKG"

DMG_PATH="$OUTPUT_DIR/allpassphase-v${VERSION}-macOS-${ARCHITECTURE}.dmg"
hdiutil create \
    -volname "allpassphase v${VERSION}" \
    -srcfolder "$DMG_ROOT" \
    -ov \
    -format UDZO \
    "$DMG_PATH"
hdiutil verify "$DMG_PATH"
shasum -a 256 "$DMG_PATH" > "${DMG_PATH}.sha256"

echo "Created: $DMG_PATH"
echo "Created: $DMG_PATH.sha256"
