#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
SDK_DIR="$ROOT_DIR/.sdk"

mkdir -p "$SDK_DIR"
cd "$SDK_DIR"

echo "Downloading Android build-tools 35 (Linux)..."
curl -sSL -o bt35.zip https://dl.google.com/android/repository/build-tools_r35_linux.zip
rm -rf bt
unzip -q -o bt35.zip -d bt
rm -f bt35.zip

echo "Downloading Android 11 (API 30) android.jar..."
curl -sSL -o p30.zip https://dl.google.com/android/repository/platform-30_r03.zip
rm -rf p30
unzip -q -o p30.zip "*/android.jar" -d p30
rm -f p30.zip

echo "SDK ready in $SDK_DIR"
ls -lh bt/*/aapt2 bt/*/d8 bt/*/zipalign bt/*/apksigner p30/*/android.jar
