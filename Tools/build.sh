#!/bin/bash
# compile the editor target
cd "$(dirname "$0")/.."; "/c/Users/melni/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" MOBAEditor Win64 Development -Project="$(cygpath -w "$PWD/MOBA.uproject")" -WaitMutex 2>&1 | grep "error\|Result\|warning C" 
