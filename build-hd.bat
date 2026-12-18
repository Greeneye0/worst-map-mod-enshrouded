@echo off
rem Builds the stand-alone HD Map add-on (the map mod's source with UMM_HD_ONLY): bin-hd\loader\hd-map.dll + mod.json.
rem The pictures (hdworld.pak, hdzones.bin) are not built here: they come from the add-on's own zip.
rem Install: copy bin-hd\loader\* to <game>\greeneye\hd-map\ while the game is closed, beside the pictures.
setlocal

rem The shared hooking headers (greeneye.h, jumppatch.h): a copy ships in src\. Point
rem GREENEYE_COMMON at another folder to build against that one instead.
if not defined GREENEYE_COMMON set "GREENEYE_COMMON=%~dp0src"
if not exist "%GREENEYE_COMMON%\greeneye.h" (
    echo greeneye.h not found in %GREENEYE_COMMON%
    exit /b 1
)

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
    echo Failed to initialize VS2022 x64 build environment
    exit /b 1
)

cd /d "%~dp0"
if not exist bin-hd\loader mkdir bin-hd\loader
if not exist build-hd mkdir build-hd

echo Compiling hd-map.dll...
rem The version in the log: mod.json's
for /f "tokens=2 delims=:, " %%v in ('findstr /c:"\"version\"" hd\mod.json') do set "UMM_VER=%%~v"
cl /nologo /std:c++20 /O2 /Zi /EHsc /Gy /Zc:inline /MT /LD /W4 /utf-8 /DUMM_VERSION=\"%UMM_VER%\" /DUMM_BASE_PHOTOS /DUMM_HD_ONLY %UMM_EXTRA% /I "%GREENEYE_COMMON%" ^
    src\main.cpp src\map_key_panel.cpp src\scan.cpp src\lang.cpp src\layout_table.cpp ^
    /Fo:build-hd\ ^
    /Fe:bin-hd\loader\hd-map.dll ^
    /Fd:build-hd\ ^
    /link /INCREMENTAL:NO /DEBUG /OPT:REF /OPT:ICF /PDB:bin-hd\hd-map.pdb /MAP:bin-hd\hd-map.map /IMPLIB:build-hd\hd-map.lib user32.lib psapi.lib
if errorlevel 1 exit /b 1
copy /y hd\mod.json bin-hd\loader\mod.json >nul
if errorlevel 1 exit /b 1
echo Built bin-hd\loader\hd-map.dll (stand-alone HD Map add-on)
endlocal
