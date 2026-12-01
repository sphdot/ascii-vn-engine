@echo off
gcc ascii-vn-engine.c -o ascii-vn-engine.exe -Wall -Wextra
if %errorlevel% neq 0 (
    echo build failed.
    pause
    exit /b %errorlevel%
)
echo build succeeded: ascii-vn-engine.exe
