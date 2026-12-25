#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
# Reuse FSHING's existing Mac icon renditions. The asset catalogue is a
# transient build input, kept separate from the installed engine template.
catalog="$PWD/Build/Mac/Resources/Assets.xcassets"
mkdir -p "$catalog/AppIcon.appiconset" "$PWD/Intermediate"
icons=$(mktemp -d "$PWD/Intermediate/Icons.XXXXXX")
iconutil -c iconset ../src-tauri/icons/icon.icns -o "$icons/Fshing.iconset"
cp "$icons/Fshing.iconset/"*.png "$catalog/AppIcon.appiconset/"
cp "$engine/Build/Mac/Resources/Assets.xcassets/Contents.json" "$catalog/"
cp "$engine/Build/Mac/Resources/Assets.xcassets/AppIcon.appiconset/Contents.json" "$catalog/AppIcon.appiconset/"
# On Mac, the signed stage includes UE/Content. Archiving the build target
# directly can copy the binary-only application from Binaries instead.
"$engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/Fshing.uproject" \
  -noP4 -platform=Mac -clientconfig=Development -build -cook -stage -pak -iostore \
  -stagingdirectory="$PWD/StagedBuilds" -unattended -utf8output
bundle="$PWD/StagedBuilds/Mac/Fshing.app"
test -s "$bundle/Contents/UE/Fshing/Content/Paks/Fshing-Mac.ucas"
codesign --verify --deep --strict "$bundle"
