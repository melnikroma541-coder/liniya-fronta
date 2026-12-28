#!/bin/bash
# host and guest as two processes on this machine: nettest.sh [path to a packaged MOBA.exe]
export MSYS_NO_PATHCONV=1; cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD")
if [ -n "$1" ]; then R=("$1"); else R=("/c/Users/melni/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\MOBA.uproject" /Game/Maps/Lane); fi
C="-nosound -unattended -nosplash -MobaNet -stdout -FullStdOutLogOutput"
"${R[@]}" -game -nullrhi -MobaHost $C > Saved/net_host.log 2>&1 & H=$!
sleep ${WAIT:-20}
timeout 420 "${R[@]}" -game -RenderOffScreen -ResX=1600 -ResY=900 $C > Saved/net_guest.log 2>&1 & G=$!
wait $G; for i in $(seq 40); do kill -0 $H 2>/dev/null || break; sleep 1; done; kill $H 2>/dev/null
grep -a -o "NET .*\|.*Fatal.*\|.*NetworkFailure.*" Saved/net_host.log; echo ---; grep -a -o "NET .*\|.*Fatal.*\|.*NetworkFailure.*" Saved/net_guest.log
