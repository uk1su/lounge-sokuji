param(
  [string]$OutDir = "C:\Users\koto\work\ITF\_build\course-diag"
)

$ErrorActionPreference = "Stop"

Import-Module 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Microsoft.VisualStudio.DevShell.dll'
Enter-VsDevShell -VsInstallPath 'C:\Program Files\Microsoft Visual Studio\2022\Community' -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$src = Join-Path $PSScriptRoot "course_diag.cpp"
$exe = Join-Path $OutDir "lounge-course-diag.exe"

& cl.exe /nologo /utf-8 /std:c++17 /await /O2 /MT /EHsc /DUNICODE /D_UNICODE `
  $src `
  /Fo:"$OutDir\course_diag.obj" `
  /Fe:"$exe" `
  /link /SUBSYSTEM:CONSOLE

if ($LASTEXITCODE -ne 0) {
  throw "Build failed with exit code $LASTEXITCODE"
}

$item = Get-Item -LiteralPath $exe
Write-Host ("Built: {0} ({1:N0} bytes)" -f $item.FullName, $item.Length)
