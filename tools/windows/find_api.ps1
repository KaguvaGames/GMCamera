# Builds tools/handoff/find_api.c with Visual Studio and runs it against the built GMCamera.dll
param([string]$Root = (Resolve-Path "$PSScriptRoot\..\..").Path, [string]$Work = "$env:TEMP\gmcamera_find")
New-Item -ItemType Directory -Force $Work | Out-Null
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
Set-Content "$Work\b.cmd" -Encoding ascii -Value "@call `"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul`r`n@cd /d `"$Work`"`r`n@cl /nologo /W4 /Fe:find_api.exe `"$Root\tools\handoff\find_api.c`"`r`n@find_api.exe `"$Root\source\GMCamera_gml\extensions\GMCamera\GMCamera.dll`""
& cmd /c "$Work\b.cmd"
Remove-Item -Recurse -Force $Work
