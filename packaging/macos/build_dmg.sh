#!/bin/bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)"
VERSION="${VERSION:-2.1.0}"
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
CLAP_BUNDLE="$BUILD_RELEASE_DIR/CLAP/allpassphase.clap"
UNINSTALL_APP_BUILDER="$ROOT_DIR/packaging/macos/build_uninstaller_app.sh"
DMG_LAYOUT="$ROOT_DIR/packaging/macos/dmg-assets/.DS_Store"
DISTRIBUTION_TEMPLATE="$ROOT_DIR/packaging/macos/distribution.xml.in"

if [[ ! -d "$VST3_BUNDLE" ]]; then
    echo "Missing VST3 bundle: $VST3_BUNDLE" >&2
    exit 1
fi

if [[ ! -d "$AU_BUNDLE" ]]; then
    echo "Missing AU bundle: $AU_BUNDLE" >&2
    exit 1
fi

if [[ ! -d "$CLAP_BUNDLE" ]]; then
    echo "Missing CLAP bundle: $CLAP_BUNDLE" >&2
    exit 1
fi

if [[ ! -x "$UNINSTALL_APP_BUILDER" ]]; then
    echo "Missing uninstaller app builder: $UNINSTALL_APP_BUILDER" >&2
    exit 1
fi

if [[ ! -f "$DMG_LAYOUT" ]]; then
    echo "Missing DMG Finder layout: $DMG_LAYOUT" >&2
    exit 1
fi

if [[ ! -f "$DISTRIBUTION_TEMPLATE" ]]; then
    echo "Missing installer distribution template: $DISTRIBUTION_TEMPLATE" >&2
    exit 1
fi

mkdir -p "$OUTPUT_DIR"
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/allpassphase-dmg.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

DMG_ROOT="$WORK_DIR/dmg-root"
COMPONENT_PKG_DIR="$WORK_DIR/component-packages"
AU_ROOT="$WORK_DIR/au-root"
VST3_ROOT="$WORK_DIR/vst3-root"
CLAP_ROOT="$WORK_DIR/clap-root"
mkdir -p \
    "$AU_ROOT/Library/Audio/Plug-Ins/Components" \
    "$VST3_ROOT/Library/Audio/Plug-Ins/VST3" \
    "$CLAP_ROOT/Library/Audio/Plug-Ins/CLAP" \
    "$COMPONENT_PKG_DIR" \
    "$DMG_ROOT"

# Sign the bundles ad-hoc before placing them in the installer package.
codesign --force --deep --sign - "$VST3_BUNDLE"
codesign --force --deep --sign - "$AU_BUNDLE"
codesign --force --deep --sign - "$CLAP_BUNDLE"
codesign --verify --deep --strict "$VST3_BUNDLE"
codesign --verify --deep --strict "$AU_BUNDLE"
codesign --verify --deep --strict "$CLAP_BUNDLE"

ditto --norsrc --noqtn "$AU_BUNDLE" "$AU_ROOT/Library/Audio/Plug-Ins/Components/allpassphase.component"
ditto --norsrc --noqtn "$VST3_BUNDLE" "$VST3_ROOT/Library/Audio/Plug-Ins/VST3/allpassphase.vst3"
ditto --norsrc --noqtn "$CLAP_BUNDLE" "$CLAP_ROOT/Library/Audio/Plug-Ins/CLAP/allpassphase.clap"
xattr -cr "$AU_ROOT" "$VST3_ROOT" "$CLAP_ROOT" 2>/dev/null || true

INSTALL_PKG="$DMG_ROOT/Install allpassphase.pkg"
UNINSTALL_APP="$DMG_ROOT/Uninstall allpassphase.app"

# Create root items in the same order shown in the installer window:
# README, Install, Copyright, Uninstall.
cp "$ROOT_DIR/packaging/macos/README-macOS.txt" "$DMG_ROOT/README.md"

pkgbuild \
    --root "$AU_ROOT" \
    --identifier com.enummusic.allpassphase.au \
    --version "$VERSION" \
    --install-location / \
    "$COMPONENT_PKG_DIR/allpassphase-au.pkg"

pkgbuild \
    --root "$VST3_ROOT" \
    --identifier com.enummusic.allpassphase.vst3 \
    --version "$VERSION" \
    --install-location / \
    "$COMPONENT_PKG_DIR/allpassphase-vst3.pkg"

pkgbuild \
    --root "$CLAP_ROOT" \
    --identifier com.enummusic.allpassphase.clap \
    --version "$VERSION" \
    --install-location / \
    "$COMPONENT_PKG_DIR/allpassphase-clap.pkg"

DISTRIBUTION_XML="$WORK_DIR/distribution.xml"
sed "s/@VERSION@/$VERSION/g" "$DISTRIBUTION_TEMPLATE" > "$DISTRIBUTION_XML"
productbuild \
    --distribution "$DISTRIBUTION_XML" \
    --package-path "$COMPONENT_PKG_DIR" \
    "$INSTALL_PKG"

mkdir -p "$DMG_ROOT/Copyright"
cp "$ROOT_DIR/packaging/macos/Copyright/allpassphase-COPYRIGHT.txt" "$DMG_ROOT/Copyright/"
cp "$ROOT_DIR/packaging/macos/Copyright/JUCE-LICENSE.md" "$DMG_ROOT/Copyright/"
cp "$ROOT_DIR/packaging/macos/Copyright/CLAP-LICENSES.md" "$DMG_ROOT/Copyright/"

VERSION="$VERSION" "$UNINSTALL_APP_BUILDER" "$UNINSTALL_APP"

# Preserve the requested Finder positions without exposing the layout file.
cp "$DMG_LAYOUT" "$DMG_ROOT/.DS_Store"

xattr -cr "$DMG_ROOT" 2>/dev/null || true

DMG_PATH="$OUTPUT_DIR/allpassphase-v${VERSION}-macOS-${ARCHITECTURE}.dmg"
hdiutil create \
    -volname "allpassphase pro ${VERSION}" \
    -srcfolder "$DMG_ROOT" \
    -ov \
    -format UDZO \
    "$DMG_PATH"
hdiutil verify "$DMG_PATH"
echo "Created: $DMG_PATH"

if [[ "${WRITE_SHA256:-1}" != "0" ]]; then
    shasum -a 256 "$DMG_PATH" > "${DMG_PATH}.sha256"
    echo "Created: $DMG_PATH.sha256"
fi
