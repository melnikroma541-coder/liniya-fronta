#!/bin/bash
# photographs eight sights of the map: Saved/Screenshots/WindowsEditor/tour_*.png
export MSYS_NO_PATHCONV=1; cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD")
"/c/Users/melni/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\MOBA.uproject" /Game/Maps/Lane -game -RenderOffScreen -ResX=1920 -ResY=1080 -nosound -unattended -nosplash -BENCHMARK -FPS=30 -MobaAuto -MobaTour -MobaSeed=1 -stdout > Saved/tour.log 2>&1
grep -a -o "MOBA END.*\|Fatal.*" Saved/tour.log | cut -c1-120; ls Saved/Screenshots/WindowsEditor/tour_*.png | wc -l
