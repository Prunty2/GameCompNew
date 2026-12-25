#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
exec "$engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
  "$PWD/Fshing.uproject" -game -windowed -ResX=1440 -ResY=810 -nosplash -nop4 "$@"
