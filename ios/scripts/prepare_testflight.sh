#!/usr/bin/env bash
# Prepare a local Xcode project; never sign, archive or upload automatically.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
VERSION="$(xcodebuild -version | awk 'NR==1 {print $2}')"
MAJOR="${VERSION%%.*}"
if [[ ! "$MAJOR" =~ ^[0-9]+$ ]] || (( MAJOR < 26 )); then
  echo "Select Xcode 26 or newer using xcode-select first." >&2; exit 1
fi
SDK="$(xcrun --sdk iphoneos --show-sdk-version)"
SDK_MAJOR="${SDK%%.*}"
if [[ ! "$SDK_MAJOR" =~ ^[0-9]+$ ]] || (( SDK_MAJOR < 26 )); then
  echo "iOS 26 SDK or newer required for TestFlight submission." >&2; exit 1
fi
PIN=e78bad508a305a92443758eb2bc8b428e9e7a687
if [[ ! -d sdk/.git ]]; then
  if [[ -e sdk ]]; then echo "Existing sdk directory: verify it manually, not overwriting." >&2; exit 1; fi
  git clone https://github.com/inmusic-software/mpc-plugin-builder-sdk.git sdk
  git -C sdk checkout --detach "$PIN"
fi
[[ "$(git -C sdk rev-parse HEAD)" == "$PIN" ]] || { echo "SDK revision mismatch; use pinned SDK $PIN." >&2; exit 1; }
command -v xcodegen >/dev/null || { echo "Install XcodeGen: brew install xcodegen" >&2; exit 1; }
xcrun swift ios/scripts/generate_app_icon.swift ios/App/Assets.xcassets/AppIcon.appiconset/AppIcon.png
c++ -std=c++17 -O2 -DML_CALIBRATION_PASS -I sdk/framework tests/preset_levels.cpp -o "${TMPDIR:-/tmp}/ml-calibrate"
"${TMPDIR:-/tmp}/ml-calibrate" plugins/MiniLegend/src/preset_levels.generated.h "${TMPDIR:-/tmp}/preset-levels.csv"
(cd ios && xcodegen generate)
echo "Prepared ios/LibertyMiniLegend.xcodeproj (no signing, archive or upload)."
echo "Open in Xcode and choose the Apple Developer team for both targets."
