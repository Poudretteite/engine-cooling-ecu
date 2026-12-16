@echo off
rem run.cmd test  - build and run the tests
rem run.cmd lint  - static analysis (cppcheck)
rem Runs in a throwaway container: no network, sources mounted read-only.
setlocal
if not defined IMAGE set "IMAGE=embedded-tools:latest"
set "CMD="
if "%~1"=="test" set "CMD=cmake -S . -B /tmp/build && cmake --build /tmp/build && ctest --test-dir /tmp/build --output-on-failure"
if "%~1"=="lint" set "CMD=mkdir /tmp/cpp && cppcheck --std=c11 --enable=warning,style,performance,portability --error-exitcode=1 --cppcheck-build-dir=/tmp/cpp --suppress=missingIncludeSystem -I core/include -I hal core hal"
if not defined CMD (echo Usage: run.cmd test ^| lint & exit /b 2)
docker run --rm --pull never --network none -v "%~dp0.:/w:ro" -w /w %IMAGE% sh -c "%CMD%"
