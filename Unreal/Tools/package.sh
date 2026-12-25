#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
exec "$engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/Fshing.uproject" \
  -noP4 -platform=Mac -clientconfig=Development -build -cook -stage -pak -iostore \
  -archive -archivedirectory="$PWD/StagedBuilds" -unattended -utf8output
