@echo off
rem run.cmd test  - build and run the tests
rem run.cmd lint  - static analysis (cppcheck)
rem run.cmd sim overheat  - run sil\scenarios\overheat.txt and show the timeline
rem run.cmd can overheat  - the same, but show the CAN frames
rem run.cmd wokwi         - collect the ESP32 files in build\wokwi, ready to upload
rem Runs in a throwaway container: no network, sources mounted read-only.
setlocal
if "%~1"=="wokwi" goto wokwi
if not defined IMAGE set "IMAGE=embedded-tools:latest"
set "CMD="
if "%~1"=="test" set "CMD=cmake -S . -B /tmp/build && cmake --build /tmp/build && ctest --test-dir /tmp/build --output-on-failure"
if "%~1"=="lint" set "CMD=mkdir /tmp/cpp && cppcheck --std=c11 --check-level=exhaustive --enable=warning,style,performance,portability --error-exitcode=1 --cppcheck-build-dir=/tmp/cpp --suppress=missingIncludeSystem --suppress=constParameter:sil/main.c -I core/include -I hal core hal sil firmware"
set "SIL=(cmake -S . -B /tmp/build && cmake --build /tmp/build --target sil) >/tmp/log 2>&1 || { cat /tmp/log; exit 2; }; /tmp/build/sil/sil sil/scenarios/%~2.txt"
if "%~1"=="sim" if not "%~2"=="" set "CMD=%SIL%"
if "%~1"=="can" if not "%~2"=="" set "CMD=%SIL% can"
if not defined CMD (echo Usage: run.cmd test ^| lint ^| sim SCENARIO ^| can SCENARIO ^| wokwi & exit /b 2)
docker run --rm --pull never --network none -v "%~dp0.:/w:ro" -w /w %IMAGE% sh -c "%CMD%"
exit /b %ERRORLEVEL%

:wokwi
rem Wokwi has no folders, so everything goes to one.
set "OUT=%~dp0build\wokwi"
if exist "%OUT%" rmdir /s /q "%OUT%"
mkdir "%OUT%" || exit /b 1
for %%d in (core\include core\src hal firmware) do copy /y "%~dp0%%d\*.?" "%OUT%" >nul || exit /b 1
copy /y "%~dp0firmware\diagram.json" "%OUT%" >nul || exit /b 1
echo Upload all files from %OUT%
