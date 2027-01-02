#!/usr/bin/env bash
# Build Worry.app for macOS 10.13 High Sierra and later (universal: Intel + Apple Silicon).
# Desktop core: shared GLFW + OpenGL window and keyboard/gamepad input.
set -euo pipefail
cd "$(dirname "$0")"
cmake -S ../desktop -B build/cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=10.13 -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"
cmake --build build/cmake -j4
APP="build/Worry.app"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp build/cmake/worry_desktop "$APP/Contents/MacOS/Worry"
cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>Worry</string>
  <key>CFBundleDisplayName</key><string>Worry</string>
  <key>CFBundleIdentifier</key><string>dev.expliquemoi.worry</string>
  <key>CFBundleVersion</key><string>0.3</string>
  <key>CFBundleShortVersionString</key><string>0.3</string>
  <key>CFBundleExecutable</key><string>Worry</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>LSMinimumSystemVersion</key><string>10.13</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
if [ -f ../docs/assets/worry-icon.png ]; then
  cp ../docs/assets/worry-icon.png "$APP/Contents/Resources/worry-icon.png"
fi
echo "built $APP"
