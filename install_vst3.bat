@echo off
setlocal

:: Auto-elevate to Administrator if needed for C:\Program Files\Common Files\VST3
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Requesting Administrator permission to install DETECTOR.vst3...
    powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

set "SRC=%~dp0build\Detector_artefacts\Release\VST3\DETECTOR.vst3"
set "DST=%CommonProgramFiles%\VST3\DETECTOR.vst3"

if not exist "%SRC%" (
    echo [ERROR] Build not found at: "%SRC%"
    echo Please build Release first.
    pause
    exit /b 1
)

echo Installing DETECTOR.vst3 to "%DST%"...
if exist "%DST%" rmdir /s /q "%DST%"
xcopy /E /I /Y "%SRC%" "%DST%" >nul

if %errorlevel% equ 0 (
    echo [SUCCESS] DETECTOR.vst3 installed to "%DST%"!
    echo Open FL Studio / your DAW and run "Find installed plugins" to use DETECTOR.
) else (
    echo [ERROR] Failed to copy DETECTOR.vst3.
)

pause
