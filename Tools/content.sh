#!/bin/bash
cd "$(dirname "$0")/.."; W=$(cygpath -w "$PWD")
"/c/Users/melni/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$W\\MOBA.uproject" -run=pythonscript -script="$W\\Tools\\make_content.py" -unattended -nopause -nosplash -stdout -AllowCommandletRendering > Saved/content.log 2>&1
grep -o "MOBA_CONTENT.*\|LogPython: Error.*\|Traceback.*\|.*Failed to compile.*\|.*ShaderCompil.*rror.*" Saved/content.log | head -40
