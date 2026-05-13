@echo off
setlocal

net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Requesting Administrator permission to allow phone access...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

echo Allowing Smart Study Duration Recorder on port 3000 through Windows Firewall...
netsh advfirewall firewall delete rule name="Smart Study Duration Recorder Port 3000" >nul 2>&1
netsh advfirewall firewall delete rule name="FocusFlow Study Timer Port 3000" >nul 2>&1
netsh advfirewall firewall add rule name="Smart Study Duration Recorder Port 3000" dir=in action=allow protocol=TCP localport=3000 profile=any

echo.
echo Done. Now try either of these on your phone:
echo http://192.168.29.137:3000
echo http://DESKTOP-68R18O8:3000
echo.
pause
