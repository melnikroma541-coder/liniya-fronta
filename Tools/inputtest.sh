#!/bin/bash
# opening of a match through real key and mouse events, with screenshots in Saved/Screenshots
export MSYS_NO_PATHCONV=1; cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD")
"/c/Users/melni/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\MOBA.uproject" /Game/Maps/Lane -game -RenderOffScreen -ResX=1600 -ResY=900 -nosound -unattended -nosplash -BENCHMARK -FPS=30 -MobaInput -stdout > Saved/input.log 2>&1
grep -a -o "INPUT .*\|.*Fatal.*" Saved/input.log
