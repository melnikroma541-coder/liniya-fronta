#!/bin/bash
# compile the editor target and show only the errors
cd "$(dirname "$0")/.."; "/c/Users/melni/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" MOBAEditor Win64 Development -Project="$(cygpath -w "$PWD/MOBA.uproject")" -WaitMutex 2>&1 | grep -aE "rror|Result" | iconv -f cp866 -t utf-8 -c 2>/dev/null | cut -c1-260 | sort -u | head -${1:-30}
