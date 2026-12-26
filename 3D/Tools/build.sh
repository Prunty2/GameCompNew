#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
exec "$engine/Build/BatchFiles/Mac/Build.sh" FshingEditor Mac Development -Project="$PWD/Fshing.uproject" -WaitMutex -MaxParallelActions=5
