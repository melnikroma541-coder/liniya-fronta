#!/bin/bash
# casts every skill of the newer heroes once, checks the effect, photographs it: Saved/Screenshots/WindowsEditor/kit_*.png
export MSYS_NO_PATHCONV=1; cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD")
"/c/Users/melni/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\MOBA.uproject" /Game/Maps/Lane -game -RenderOffScreen -ResX=1600 -ResY=900 -nosound -unattended -nosplash -BENCHMARK -FPS=30 -MobaAuto -MobaKit -MobaShots -MobaSeed=1 -stdout > Saved/kit.log 2>&1
grep -a -o "MOBA TICK kit.*\|MOBA TICK rule.*\|.*Fatal.*\|.*Assertion.*" Saved/kit.log
