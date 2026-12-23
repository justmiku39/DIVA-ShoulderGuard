param([string]$Zig = "zig")
$ErrorActionPreference = "Stop"
Push-Location $PSScriptRoot
try {
    $null = New-Item -ItemType Directory -Force build
    $flags = @("cc","-target","x86_64-windows-gnu","-Wall","-Wextra","-Werror")
    & $Zig @flags -O1 -o build/test.exe test.c
    if ($LASTEXITCODE) { throw "Test build failed" }
    & .\build\test.exe
    if ($LASTEXITCODE) { throw "Filter tests failed" }
    & $Zig @flags -Os -shared -s -o build/ShoulderGuard.dll ShoulderGuard.c -lkernel32
    if ($LASTEXITCODE) { throw "Plugin build failed" }
    $csc = "$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
    & $csc /nologo /codepage:65001 /target:winexe /optimize+ /warnaserror+ /out:build\DIVA-Shoulders.exe /reference:System.Windows.Forms.dll /reference:System.Drawing.dll DIVA-Shoulders.cs
    if ($LASTEXITCODE) { throw "Editor build failed" }
    Copy-Item config.example.toml build
    $test = Start-Process -FilePath (Resolve-Path build\DIVA-Shoulders.exe) -ArgumentList "--test" -WindowStyle Hidden -Wait -PassThru
    if ($test.ExitCode) { throw "Editor tests failed" }
    Write-Output "PASS: editor layout and backup tests"
    Get-FileHash build\ShoulderGuard.dll,build\DIVA-Shoulders.exe
} finally {
    Pop-Location
}
