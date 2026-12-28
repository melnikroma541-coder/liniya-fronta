#!/bin/bash
export MSYS_NO_PATHCONV=1
# bots play a whole match without graphics: autotest.sh [seed] [-MobaHunter]
cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD"); S=${1:-1}
"/c/Users/melni/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\MOBA.uproject" /Game/Maps/Lane -game -nullrhi -nosound -unattended -nosplash -BENCHMARK -FPS=30 -MobaAuto -MobaLimit=2400 -MobaSeed=$S $2 -stdout > Saved/auto_$S$2.log 2>&1
grep -a -o "MOBA [TE].*" Saved/auto_$S$2.log; grep -a "MOBA TICK paths\|Fatal\|Assert\|Failed to load\|Failed to find" Saved/auto_$S$2.log | sort | uniq -c | head -10
