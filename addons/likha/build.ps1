# SPDX-License-Identifier: MIT-0 OR 0BSD
param([string]$SDK,[string]$Headers)
$ErrorActionPreference="Stop"
g++.exe @args -std=c++20 -shared -O2 -static -s "-I$SDK" "-I$Headers" "$PSScriptRoot/bridge.cpp" "$env:WINDIR/System32/vulkan-1.dll" -o "$PSScriptRoot/likha-fsr.dll"
if($LASTEXITCODE){throw 'Build failed'}
