@echo off
gcc main.c -o vn_engine.exe -Wall -Wextra
if %errorlevel% neq 0 (
    echo build failed.
    pause
    exit /b %errorlevel%
)
echo build succeeded: vn_engine.exe