#!/usr/bin/env bash
# Build Worry.app for macOS Catalina (10.15) and later.
# Run on a Mac with the Xcode command line tools.
# Produces a universal app: x86_64 (Catalina and later) + arm64 (Apple Silicon, 11+).
set -euo pipefail
cd "$(dirname "$0")"
APP="build/Worry.app"
rm -rf build
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" build/obj
clang -fobjc-arc -O2 -Wall -Wextra -arch x86_64 -mmacosx-version-min=10.15 \
  -framework Cocoa main.m -o build/obj/Worry-x86_64
clang -fobjc-arc -O2 -Wall -Wextra -arch arm64 -mmacosx-version-min=11.0 \
  -framework Cocoa main.m -o build/obj/Worry-arm64
lipo -create build/obj/Worry-x86_64 build/obj/Worry-arm64 -output "$APP/Contents/MacOS/Worry"
cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>Worry</string>
  <key>CFBundleDisplayName</key><string>Worry</string>
  <key>CFBundleIdentifier</key><string>dev.expliquemoi.worry</string>
  <key>CFBundleVersion</key><string>0.1</string>
  <key>CFBundleShortVersionString</key><string>0.1</string>
  <key>CFBundleExecutable</key><string>Worry</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>LSMinimumSystemVersion</key><string>10.15</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
if [ -f ../docs/assets/worry-icon.png ]; then
  cp ../docs/assets/worry-icon.png "$APP/Contents/Resources/worry-icon.png"
fi
echo "built $APP"
