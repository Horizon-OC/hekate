@echo off
setlocal

rem Deploy the built hekate payload and Nyx to the SD card on drive I:.
set "SD=I:"
set "ROOT=%~dp0"
set "HEKATE=%ROOT%output\hekate.bin"
set "NYX=%ROOT%output\nyx.bin"

if not exist "%HEKATE%" (
    echo [ERROR] Missing "%HEKATE%". Build hekate first.
    exit /b 1
)
if not exist "%NYX%" (
    echo [ERROR] Missing "%NYX%". Build hekate/Nyx first.
    exit /b 1
)
if not exist "%SD%\" (
    echo [ERROR] SD card drive "%SD%" is not available.
    exit /b 1
)

echo Removing old update payloads...
if exist "%SD%\bootloader\update.bin" del /f /q "%SD%\bootloader\update.bin"
if exist "%SD%\atmosphere\reboot_payload.bin" del /f /q "%SD%\atmosphere\reboot_payload.bin"

echo Copying hekate.bin to %SD%\payload.bin...
copy /y "%HEKATE%" "%SD%\payload.bin" >nul
if errorlevel 1 (
    echo [ERROR] Failed to copy hekate.bin.
    exit /b 1
)

if not exist "%SD%\bootloader\sys" mkdir "%SD%\bootloader\sys"
echo Copying nyx.bin to %SD%\bootloader\sys\nyx.bin...
copy /y "%NYX%" "%SD%\bootloader\sys\nyx.bin" >nul
if errorlevel 1 (
    echo [ERROR] Failed to copy nyx.bin.
    exit /b 1
)

set "BTPATCH=%ROOT%thirdparty\bcm4356\BCM4356A3.hcd"
if exist "%BTPATCH%" (
    echo Copying the Bluetooth firmware patch to %SD%\bootloader\sys...
    copy /y "%BTPATCH%" "%SD%\bootloader\sys\BCM4356A3.hcd" >nul
)

set "NVDECFW=%ROOT%thirdparty\tegra210_nvdec\nvdec.bin"
if exist "%NVDECFW%" (
    echo Copying the video decoder firmware to %SD%\bootloader\sys...
    copy /y "%NVDECFW%" "%SD%\bootloader\sys\nvdec.bin" >nul
)

echo.
echo Deploy complete.
echo   %SD%\payload.bin
echo   %SD%\bootloader\sys\nyx.bin

endlocal
exit /b 0
