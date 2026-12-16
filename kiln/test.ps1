param([string]$Kiln = "C:\Program Files (x86)\Steam\steamapps\common\Enshrouded\kiln")
. "$PSScriptRoot/build.ps1" -Kiln $Kiln
$test = "$root/build/kiln-test"
New-Item -ItemType Directory -Force $test | Out-Null
$source = Get-Content "$root/src/map_key_panel.cpp" -Raw
$source.Substring($source.IndexOf("struct MapKeys {"),$source.IndexOf("// (With a Windows key held")-$source.IndexOf("struct MapKeys {")) | Set-Content "$test/map_keys_test.inl"
Push-Location $test
try {
    @"
@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /I. /std:c++20 /EHsc /utf-8 ../../tests/test_kiln.cpp /Fe:check.exe
if errorlevel 1 exit /b 1
check.exe > bindings.txt
"@ | Set-Content test.bat -Encoding ascii
    .\test.bat
    if ($LASTEXITCODE) { throw "Native bridge test failed" }
    Copy-Item "$Kiln/host/Kiln.*.dll" -Destination .
    dotnet $compiler /nologo /nostdlib /nullable:enable @refs "/r:$runtime/System.Console.dll" /out:test.dll "$root/tests/test_kiln.cs" "$root/kiln/MapControls.cs"
    if ($LASTEXITCODE) { throw "Managed test compile failed" }
    '{"runtimeOptions":{"tfm":"net10.0","framework":{"name":"Microsoft.NETCore.App","version":"10.0.0"}}}' | Set-Content test.runtimeconfig.json -Encoding ascii
    & "$Kiln/dotnet/dotnet.exe" test.dll
    if ($LASTEXITCODE) { throw "Managed test failed" }
} finally { Pop-Location }
