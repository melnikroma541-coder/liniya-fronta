#!/bin/bash
# standalone game for a friend: Build/Shipping/Windows, no Unreal needed. Close the game first.
export MSYS_NO_PATHCONV=1; cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD")
"/c/Users/melni/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun -project="$W\\MOBA.uproject" -platform=Win64 -clientconfig=${1:-Shipping} -build -cook -map=/Game/Maps/Lane -stage -pak -iostore -compressed -prereqs -package -archive -archivedirectory="$W\\Build\\${1:-Shipping}" -nop4 -utf8output -nodebuginfo > Saved/package.log 2>&1
grep -a "BUILD SUCCESSFUL\|BUILD FAILED\|Error:\|error C" Saved/package.log | sort -u | head -30; du -sh Build/${1:-Shipping}/Windows
