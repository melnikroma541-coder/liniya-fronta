#!/bin/bash
# compile the standalone game target (works even while the editor build of the game is running)
cd "$(dirname "$0")/.."; "/c/Users/melni/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" MOBA Win64 Development -Project="$(cygpath -w "$PWD/MOBA.uproject")" -WaitMutex > Saved/g.txt 2>&1
grep -a "error\|Result\|warning C" Saved/g.txt | sort -u | cut -c1-330 | head -40
