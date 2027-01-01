@echo off
rem Builds The Worst Map Mod for the Greeneye Loader: bin\loader\unlock-map-markers.dll + mod.json
rem (install with deploy.py while the game is closed, or hot reload it with
rem EnshroudedMods\tools\hot-reload.ps1 unlock-map-markers while it runs).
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
if not exist bin\loader mkdir bin\loader
if not exist build mkdir build

echo Compiling unlock-map-markers.dll...
rem The version in the log: mod.json's
for /f "tokens=2 delims=:, " %%v in ('findstr /c:"\"version\"" mod.json') do set "UMM_VER=%%~v"
cl /nologo /std:c++20 /O2 /Zi /EHsc /Gy /Zc:inline /MT /LD /W4 /utf-8 /DUMM_VERSION=\"%UMM_VER%\" /DUMM_BASE_PHOTOS /I "%GREENEYE_COMMON%" ^
    src\main.cpp src\map_key_panel.cpp src\scan.cpp src\lang.cpp src\layout_table.cpp ^
    /Fo:build\ ^
    /Fe:bin\loader\unlock-map-markers.dll ^
    /Fd:build\ ^
    /link /INCREMENTAL:NO /DEBUG /OPT:REF /OPT:ICF /PDB:bin\unlock-map-markers.pdb /MAP:bin\unlock-map-markers.map /IMPLIB:build\unlock-map-markers.lib user32.lib psapi.lib
if errorlevel 1 exit /b 1
copy /y mod.json bin\loader\mod.json >nul
if errorlevel 1 exit /b 1
copy /y data\veins.bin bin\loader\veins.bin >nul
if errorlevel 1 exit /b 1
copy /y data\ground.bin bin\loader\ground.bin >nul
copy /y data\ping_surface.bin bin\loader\ping_surface.bin >nul
if errorlevel 1 exit /b 1
if errorlevel 1 exit /b 1
copy /y data\halls.bin bin\loader\halls.bin >nul
if errorlevel 1 exit /b 1
if not exist bin\loader\detail mkdir bin\loader\detail
copy /y data\detail\* bin\loader\detail\ >nul
if errorlevel 1 exit /b 1
rem The vaults' and spires' traps, doors and switches (tools\resources\make_traps.py)
copy /y data\traps.bin bin\loader\traps.bin >nul
if errorlevel 1 exit /b 1
rem The roads and surface water (tools\resources\make_resources.py, make_water.py)
copy /y data\roads.bin bin\loader\roads.bin >nul
if errorlevel 1 exit /b 1
copy /y data\water.bin bin\loader\water.bin >nul
if errorlevel 1 exit /b 1
rem The map desk (tools\resources\make_desk.py)
if not exist bin\loader\desk mkdir bin\loader\desk
copy /y data\desk\* bin\loader\desk\ >nul
if errorlevel 1 exit /b 1
if not exist bin\loader\desk\hi mkdir bin\loader\desk\hi
copy /y data\desk\hi\* bin\loader\desk\hi\ >nul
if errorlevel 1 exit /b 1
if not exist bin\loader\desk\mid mkdir bin\loader\desk\mid
copy /y data\desk\mid\* bin\loader\desk\mid\ >nul
if errorlevel 1 exit /b 1
rem the survivor sheets in each language (tools\resources\desk_langs.py)
if exist data\desk\lang (
    xcopy /e /i /y /q data\desk\lang bin\loader\desk\lang >nul
    if errorlevel 1 exit /b 1
)
rem the props the mod draws itself (tools\resources\desk_props.py)
if exist data\desk\props xcopy /e /i /y /q data\desk\props bin\loader\desk\props >nul
if errorlevel 1 exit /b 1
rem The Hollow Halls' floor textures for the HD dungeon maps (tools\resources\make_halls_hd.py textures)
if not exist bin\loader\hd mkdir bin\loader\hd
copy /y data\hd\* bin\loader\hd\ >nul
if errorlevel 1 exit /b 1

echo Compiling test_patches.exe...
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 ^
    tests\test_patches.cpp ^
    /Fo:build\test_patches.obj ^
    /Fe:bin\test_patches.exe
if errorlevel 1 exit /b 1

echo Running offline binary patch verification...
bin\test_patches.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_player_markers.cpp /Fo:build\test_player_markers.obj /Fe:bin\test_player_markers.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_camera_heading.cpp /Fo:build\test_camera_heading.obj /Fe:bin\test_camera_heading.exe
if errorlevel 1 exit /b 1
bin\test_camera_heading.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_filter_notice.cpp /Fo:build\test_filter_notice.obj /Fe:bin\test_filter_notice.exe
if errorlevel 1 exit /b 1
bin\test_filter_notice.exe
if errorlevel 1 exit /b 1
bin\test_player_markers.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_crash_guard.cpp /Fo:build\test_crash_guard.obj /Fe:bin\test_crash_guard.exe
if errorlevel 1 exit /b 1
bin\test_crash_guard.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_photo_button.cpp /Fo:build\test_photo_button.obj /Fe:bin\test_photo_button.exe
if errorlevel 1 exit /b 1
bin\test_photo_button.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_map_screen.cpp /Fo:build\test_map_screen.obj /Fe:bin\test_map_screen.exe
if errorlevel 1 exit /b 1
bin\test_map_screen.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_pin_shift.cpp /Fo:build\test_pin_shift.obj /Fe:bin\test_pin_shift.exe
if errorlevel 1 exit /b 1
bin\test_pin_shift.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_glow_state.cpp /Fo:build\test_glow_state.obj /Fe:bin\test_glow_state.exe
if errorlevel 1 exit /b 1
bin\test_glow_state.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_tombstone.cpp /Fo:build\test_tombstone.obj /Fe:bin\test_tombstone.exe
if errorlevel 1 exit /b 1
bin\test_tombstone.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_shroud_cleared.cpp /Fo:build\test_shroud_cleared.obj /Fe:bin\test_shroud_cleared.exe
if errorlevel 1 exit /b 1
bin\test_shroud_cleared.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_hd_pool.cpp /Fo:build\test_hd_pool.obj /Fe:bin\test_hd_pool.exe
if errorlevel 1 exit /b 1
bin\test_hd_pool.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_photo_frames.cpp /Fo:build\test_photo_frames.obj /Fe:bin\test_photo_frames.exe
if errorlevel 1 exit /b 1
bin\test_photo_frames.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_night_levels.cpp /Fo:build\test_night_levels.obj /Fe:bin\test_night_levels.exe
if errorlevel 1 exit /b 1
bin\test_night_levels.exe
if errorlevel 1 exit /b 1
rem The Weather word under the minimap (src\weather_clock.h)
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 tests\test_weather_clock.cpp /Fo:build\test_weather_clock.obj /Fe:bin\test_weather_clock.exe
if errorlevel 1 exit /b 1
bin\test_weather_clock.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_night_cast.cpp /Fo:build\test_night_cast.obj /Fe:bin\test_night_cast.exe
if errorlevel 1 exit /b 1
bin\test_night_cast.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_shroud_cloud.cpp /Fo:build\test_shroud_cloud.obj /Fe:bin\test_shroud_cloud.exe
if errorlevel 1 exit /b 1
bin\test_shroud_cloud.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_hd_extra.cpp /Fo:build\test_hd_extra.obj /Fe:bin\test_hd_extra.exe
if errorlevel 1 exit /b 1
bin\test_hd_extra.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_loot_chest.cpp /Fo:build\test_loot_chest.obj /Fe:bin\test_loot_chest.exe
if errorlevel 1 exit /b 1
bin\test_loot_chest.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_beacon_quest.cpp /Fo:build\test_beacon_quest.obj /Fe:bin\test_beacon_quest.exe
if errorlevel 1 exit /b 1
bin\test_beacon_quest.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_photo_zones.cpp /Fo:build\test_photo_zones.obj /Fe:bin\test_photo_zones.exe
if errorlevel 1 exit /b 1
bin\test_photo_zones.exe
if not "%errorlevel%"=="0" exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_map_qol.cpp /Fo:build\test_map_qol.obj /Fe:bin\test_map_qol.exe
if errorlevel 1 exit /b 1
bin\test_map_qol.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_pings.cpp /Fo:build\test_pings.obj /Fe:bin\test_pings.exe
if errorlevel 1 exit /b 1
bin\test_pings.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_pan_reload.cpp /Fo:build\test_pan_reload.obj /Fe:bin\test_pan_reload.exe
if errorlevel 1 exit /b 1
bin\test_pan_reload.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_chest_save_ids.cpp /Fo:build\test_chest_save_ids.obj /Fe:bin\test_chest_save_ids.exe
if errorlevel 1 exit /b 1
bin\test_chest_save_ids.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_summons.cpp /Fo:build\test_summons.obj /Fe:bin\test_summons.exe
if errorlevel 1 exit /b 1
bin\test_summons.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_bosses.cpp /Fo:build\test_bosses.obj /Fe:bin\test_bosses.exe
if errorlevel 1 exit /b 1
bin\test_bosses.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_tracking.cpp /Fo:build\test_tracking.obj /Fe:bin\test_tracking.exe
if errorlevel 1 exit /b 1
bin\test_tracking.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_find_copies.cpp /Fo:build\test_find_copies.obj /Fe:bin\test_find_copies.exe
if errorlevel 1 exit /b 1
bin\test_find_copies.exe
if errorlevel 1 exit /b 1

cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /utf-8 tests\test_level_dots.cpp /Fo:build\test_level_dots.obj /Fe:bin\test_level_dots.exe
if errorlevel 1 exit /b 1
bin\test_level_dots.exe
if errorlevel 1 exit /b 1

if defined ENSHROUDED_PATCHCHECK goto check_chest_data
if not exist "%USERPROFILE%\EnshroudedMods\tools\patchcheck\map_data.py" goto chest_check_done
:check_chest_data
python tests\test_hourglass_sites.py bin\loader\unlock-map-markers.dll
if errorlevel 1 exit /b 1
python scripts\check_chests.py bin\loader\unlock-map-markers.dll
if errorlevel 1 exit /b 1
:chest_check_done
echo Built bin\loader\unlock-map-markers.dll for Greeneye Loader API 2
