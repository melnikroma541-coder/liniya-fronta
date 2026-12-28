#!/bin/bash
# screenshots of a bot match: shots.sh [seconds] [seed] [-MobaHunter]
export MSYS_NO_PATHCONV=1; cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD")
"/c/Users/melni/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\MOBA.uproject" /Game/Maps/Lane -game -RenderOffScreen -ResX=1920 -ResY=1080 -nosound -unattended -nosplash -BENCHMARK -FPS=30 -MobaAuto -MobaShots -MobaLimit=${1:-60} -MobaSeed=${2:-2} $3 -stdout > Saved/shots.log 2>&1
grep -a -o "MOBA END.*\|Fatal.*" Saved/shots.log; ls -t Saved/Screenshots/WindowsEditor/moba_*.png | head -4
