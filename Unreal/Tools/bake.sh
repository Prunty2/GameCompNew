#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
editor="$engine/Binaries/Mac/UnrealEditor-Cmd"
blender -t 4 -b --factory-startup --python-exit-code 1 -P Art/export.py
"$editor" "$PWD/Fshing.uproject" -run=BakeFleet -unattended -nullrhi -nop4 -nosplash -stdout
"$editor" "$PWD/Fshing.uproject" -run=pythonscript -script="$PWD/Art/materials.py" -unattended -AllowCommandletRendering -nop4 -nosplash -stdout
test -s Content/Sound/Wordmark.uasset
