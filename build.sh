#!/bin/bash
# HYPERLUST build script
# Builds to /tmp to avoid iCloud xattr interference with CodeSign.
# Usage:
#   ./build.sh              → Debug, AU only
#   ./build.sh release      → Release, all formats
#   ./build.sh debug au     → Debug, AU only
#   ./build.sh debug vst3   → Debug, VST3 only
#   ./build.sh debug aax    → Debug, AAX only

set -euo pipefail

PROJ="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/Builds/MacOSX/HYPERLUST.xcodeproj"
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer

CONFIG="${1:-debug}"
FORMAT="${2:-au}"

case "$CONFIG" in
  release|Release) CONFIG=Release ;;
  *)               CONFIG=Debug   ;;
esac

BUILD_ROOT="/tmp/HYPERLUST-build"

build_format() {
  local scheme="HYPERLUST - $1"
  local build_dir="$BUILD_ROOT/$CONFIG"
  echo "==> Building $scheme ($CONFIG)..."
  xcodebuild \
    -project "$PROJ" \
    -scheme  "$scheme" \
    -configuration "$CONFIG" \
    CONFIGURATION_BUILD_DIR="$build_dir" \
    build 2>&1 | grep -E "(error:|warning:|BUILD SUCCEEDED|BUILD FAILED)" | grep -v "Stale file" | grep -v "Run script build phase" || true
}

if [[ "$CONFIG" == "Release" ]]; then
  build_format "AU"
  build_format "VST3"
  build_format "AAX"
else
  FORMAT_LOWER=$(echo "$FORMAT" | tr '[:upper:]' '[:lower:]')
  case "$FORMAT_LOWER" in
    vst3) build_format "VST3" ;;
    aax)  build_format "AAX"  ;;
    *)    build_format "AU"   ;;
  esac
fi

echo ""
echo "Installed plugins:"
ls -d ~/Library/Audio/Plug-Ins/Components/HYPERLUST.component 2>/dev/null && echo "  AU  → ~/Library/Audio/Plug-Ins/Components/HYPERLUST.component"
ls -d ~/Library/Audio/Plug-Ins/VST3/HYPERLUST.vst3 2>/dev/null && echo "  VST3 → ~/Library/Audio/Plug-Ins/VST3/HYPERLUST.vst3"
ls -d "/Library/Application Support/Avid/Audio/Plug-Ins/HYPERLUST.aaxplugin" 2>/dev/null && echo "  AAX  → /Library/Application Support/Avid/Audio/Plug-Ins/HYPERLUST.aaxplugin"
echo ""
echo "Done."
