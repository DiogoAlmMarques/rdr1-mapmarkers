# Builds MapMarkers.red and HorseLoot.red into the "out" folder.
# Needs Visual Studio 2022 Build Tools (C++) and the RedHook SDK: https://github.com/K3rhos/RedHookSDK
# Usage:  powershell -ExecutionPolicy Bypass -File build.ps1 -Sdk path\to\RedHookSDK
param([string]$Sdk = "$PSScriptRoot\sdk")
$ErrorActionPreference = 'Stop'
if (-not (Test-Path "$Sdk\pch.h")) { throw "RedHook SDK not found at $Sdk" }
$Sdk = (Resolve-Path $Sdk).Path
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio C++ Build Tools not found' }
$out = "$PSScriptRoot\out"; New-Item -ItemType Directory -Force $out | Out-Null
$flags = '/nologo /std:c++latest /EHsc /O2 /MT /LD /W3 /wd4244 /wd4305'
$cmd = "$out\build.cmd"
@"
@call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul
@cd /d "$out"
cl $flags /I "$Sdk" /I "$Sdk\Resources\Includes" "$PSScriptRoot\src\MapMarkers.cpp" /Fe:MapMarkers.red /link /LIBPATH:"$Sdk\Resources\Libraries" RedHook.lib user32.lib kernel32.lib || exit /b 1
cl $flags /I "$Sdk" /I "$Sdk\Resources\Includes" "$PSScriptRoot\src\HorseLoot.cpp" /Fe:HorseLoot.red /link /LIBPATH:"$Sdk\Resources\Libraries" RedHook.lib user32.lib kernel32.lib || exit /b 1
"@ | Set-Content $cmd -Encoding Default
cmd /c "`"$cmd`""
if ($LASTEXITCODE) { throw 'Build failed' }
Copy-Item "$PSScriptRoot\config\*.ini" $out
Get-ChildItem $out -Include *.red, *.ini -Recurse | Select-Object Name, Length
