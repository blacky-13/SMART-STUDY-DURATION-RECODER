@echo off
echo Compiling FocusFlow Server...
g++ -Wall -Wextra -o output\server.exe server_simple.cpp -lws2_32
if %errorlevel% equ 0 (
    echo.
    echo Compilation successful!
    echo Starting server...
    echo.
    output\server.exe
) else (
    echo.
    echo Compilation failed!
    pause
)
