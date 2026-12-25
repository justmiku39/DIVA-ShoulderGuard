param([string]$Zig = 'zig')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    $null=New-Item -ItemType Directory -Force build
    $rev='c3fcafdc10146beb5919319d0683e44e3c30d537'
    $sha='CDCB160F734D81BD4D235DFEA79E3F5A661C8EF0AB74FA814272AA5449069034'
    $archive='build/minhook.zip'
    if(!(Test-Path $archive)){
        Invoke-WebRequest -UseBasicParsing -Uri "https://codeload.github.com/TsudaKageyu/minhook/zip/$rev" -OutFile $archive
    }
    if((Get-FileHash $archive).Hash -ne $sha){throw 'MinHook ZIP SHA-256 mismatch'}
    Expand-Archive -LiteralPath $archive -DestinationPath build -Force
    $mh="build/minhook-$rev"
    $flags=@('cc','-target','x86_64-windows-gnu','-Wall','-Wextra','-Werror')
    $vendor=@("-I$mh/include","$mh/src/hook.c","$mh/src/buffer.c","$mh/src/trampoline.c","$mh/src/hde/hde64.c",'-lkernel32','-lhid','-luser32','-lsetupapi')
    foreach($name in 'test','interaction','fixture'){
        $extra=if($name -eq 'fixture'){$vendor}else{@()}
        & $Zig @flags -Os -o "build/$name.exe" "$name.c" @extra
        if($LASTEXITCODE){throw "$name build failed"}
        & ".\build\$name.exe"
        if($LASTEXITCODE){throw "$name tests failed"}
    }
    & $Zig @flags -Os -shared -s -o build/ShoulderGuard.dll ShoulderGuard.c @vendor
    if($LASTEXITCODE){throw 'DLL build failed'}
    & $Zig @flags -Os -Wno-unused-function PadTest.c -o build/DIVA-PadTest.exe '-Wl,--subsystem,windows' -s -lsetupapi -lhid -lgdi32 -luser32
    if($LASTEXITCODE){throw 'Pad tester build failed'}
    $csc="$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
    Copy-Item config.example.toml,ShoulderGuard.example.ini build
    foreach($source in 'DIVA-Shoulders','Feel'){
        $app=if($source -eq 'Feel'){'DIVA-Feel'}else{$source}
        $arg=if($source -eq 'Feel'){'--check'}else{'--test'}
        & $csc /nologo /codepage:65001 /target:winexe /platform:x64 /warnaserror+ /optimize+ "/out:build\$app.exe" /reference:System.Windows.Forms.dll /reference:System.Drawing.dll "$source.cs"
        if($LASTEXITCODE){throw "$app build failed"}
        $test=Start-Process -FilePath (Resolve-Path "build\$app.exe") -ArgumentList $arg -WindowStyle Hidden -Wait -PassThru
        if ($test.ExitCode){throw "$app tests failed"}
        Write-Output "PASS $app"
    }
    Get-FileHash build\ShoulderGuard.dll
} finally {Pop-Location}
